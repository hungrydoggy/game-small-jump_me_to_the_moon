#include "./song_shared.h"

#include <string.h>
#include <vector>

#include <common/core/log.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>
#include <common/op/ecs_array.h>

#include "../def/song_def.h"
#include "../gm_sound_map.h"
#include "../mix_fx_callback_manager.h"

#ifndef NO_GRAPHICS
#include "../tsf/tsf.h"
#endif



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


namespace {

static bool __loadFxChain (
        ecs::Array<MixFx*>*                     out_chain,
        EcsWorldHandle                          world,
        ecs::StackAllocator*                    alloc,
        RelArray<RelPtr<MixFxDefHeader>> const& def_chain
) {
    out_chain->ptr = nullptr;
    out_chain->len = 0;

    if (def_chain.len == 0)
        return true;

    ecs::ArrayOp::createArray(out_chain, alloc, def_chain.len);
    MixFxLoadContext fx_ctx{ world };

    for (uint32_t fi=0; fi<def_chain.len; ++fi) {
        auto fx_def = def_chain[fi].get();
        auto fx = MixFxCallbackManager::dispatchOnLoad(&fx_ctx, fx_def);
        if (fx == nullptr) {
            LOG_ERROR("GrooveSongShared: failed to load MixFx at index %u", fi);
            return false;
        }
        (*out_chain)[fi] = fx;
    }

    return true;
}


static int32_t __findBusIdx (ecs::Array<MixBusShared> const& buses, char const* bus_name) {
    if (bus_name == nullptr || bus_name[0] == '\0')
        return -1;

    StringHash64 const h = hashString64(bus_name);
    if (h == hashString64("master"))
        return -1;

    for (uint32_t bi=0; bi<buses.len; ++bi) {
        if (buses[bi].name_hash == h)
            return (int32_t)bi;
    }

    LOG_WARN("GrooveSongShared: unknown MixBus '%s' (fallback to master)", bus_name);
    return -1;
}

} // anonymous namespace


GrooveSongShared::~GrooveSongShared () {
#ifndef NO_GRAPHICS
    if (base_sf_ != nullptr) {
        tsf_close(base_sf_);
        base_sf_ = nullptr;
    }
#endif
}


bool GrooveSongShared::load (EcsWorldHandle world, GrooveSongDef* def) {
    if (def == nullptr)
        return false;

    auto world_alloc = g_engine_api.World_getStackAllocator(world);

    bpm_             = (def->bpm             > 0.f) ? def->bpm             : 120.f;
    beats_per_cycle_ = (def->beats_per_cycle > 0.f) ? def->beats_per_cycle : 4.f;


    // load SoundFont (.sf2).
#ifndef NO_GRAPHICS
    char const* sf_rel = def->soundfont.ptr.get();
    if (sf_rel == nullptr || sf_rel[0] == '\0') {
        LOG_ERROR("GrooveSongShared::load missing soundfont path");
        return false;
    }

    {
        ecs::ScopedMarker frame_mark(g_engine_api.get_FrameAllocator());

        bool const is_abs = (sf_rel[0] == '/') || (sf_rel[0] != '\0' && sf_rel[1] == ':');
        bool const has_assets = (strncmp(sf_rel, "assets/", 7) == 0 || strncmp(sf_rel, "assets\\", 7) == 0);

        char* full_path = nullptr;
        if (is_abs) {
            size_t len = strlen(sf_rel);
            full_path  = (char*)g_engine_api.FrameAllocator_push(len + 1);
            memcpy(full_path, sf_rel, len + 1);
        } else {
            char const* prj_root = g_engine_api.get_project_root_path();
            char const* mid      = has_assets ? "/" : "/assets/";
            size_t len_root = strlen(prj_root);
            size_t len_mid  = strlen(mid);
            size_t len_rel  = strlen(sf_rel);

            full_path = (char*)g_engine_api.FrameAllocator_push(len_root + len_mid + len_rel + 1);
            memcpy(full_path,                      prj_root, len_root);
            memcpy(full_path + len_root,           mid     , len_mid );
            memcpy(full_path + len_root + len_mid, sf_rel  , len_rel + 1);
        }

        base_sf_ = tsf_load_filename(full_path);
        if (base_sf_ == nullptr) {
            LOG_ERROR("GrooveSongShared::load failed tsf_load_filename --- %s", full_path);
            return false;
        }
    }
#endif


    // load MixBus list & each bus's FX chain.
    buses_.ptr = nullptr;
    buses_.len = 0;
    if (def->buses.len > 0) {
        ecs::ArrayOp::createArray(&buses_, world_alloc, def->buses.len);
        for (uint32_t bi = 0; bi < def->buses.len; ++bi) {
            auto const& bus_def = def->buses[bi];
            auto&       bus     = buses_[bi];
            char const* bname   = bus_def.name.ptr.get();
            bus.name_hash = (bname != nullptr) ? hashString64(bname) : 0;

            if (__loadFxChain(&bus.fx_chain, world, world_alloc, bus_def.mix) == false)
                return false;
        }
    }


    // load master FX chain.
    if (__loadFxChain(&master_fx_chain_, world, world_alloc, def->mix) == false)
        return false;


    // compile each track (preset, bus/send index, note DSL, insert FX).
    tracks_.ptr = nullptr;
    tracks_.len = 0;
    if (def->tracks.len > 0) {
        ecs::ArrayOp::createArray(&tracks_, world_alloc, def->tracks.len);

        for (uint32_t ti = 0; ti < def->tracks.len; ++ti) {
            auto const& trk_def = def->tracks[ti];
            auto&       trk     = tracks_[ti];

            char const* tname = trk_def.name.ptr.get();
            trk.name_hash      = (tname != nullptr) ? hashString64(tname) : 0;
            trk.volume         = math::max(trk_def.volume, 0.f);
            trk.target_bus_idx = __findBusIdx(buses_, trk_def.bus.ptr.get());

            // resolve sound preset.
            GmPresetInfo preset_info = GmSoundMap::resolve(trk_def.sound.ptr.get());
            trk.is_drum      = preset_info.is_drum;
            trk.preset_index = 0;
#ifndef NO_GRAPHICS
            if (preset_info.valid) {
                int32_t idx = tsf_get_presetindex(base_sf_, preset_info.bank, preset_info.preset);
                if (idx >= 0) {
                    trk.preset_index = idx;
                } else {
                    LOG_WARN("GrooveSongShared: preset not found in sf2 (sound:%s, bank:%d, preset:%d)",
                             trk_def.sound.ptr.get(), preset_info.bank, preset_info.preset);
                }
            } else {
                LOG_WARN("GrooveSongShared: unknown sound '%s' (fallback to preset 0)",
                         trk_def.sound.ptr.get() ? trk_def.sound.ptr.get() : "");
            }
#endif

            // map send bus indices.
            trk.sends.ptr = nullptr;
            trk.sends.len = 0;
            if (trk_def.sends.len > 0) {
                std::vector<MixSendShared> valid_sends;
                valid_sends.reserve(trk_def.sends.len);

                for (uint32_t si = 0; si < trk_def.sends.len; ++si) {
                    auto const& sdef = trk_def.sends[si];
                    int32_t bidx = __findBusIdx(buses_, sdef.bus.ptr.get());
                    if (bidx >= 0 && sdef.amount > 0.f)
                        valid_sends.push_back(MixSendShared{ (uint32_t)bidx, sdef.amount });
                }

                if (!valid_sends.empty()) {
                    ecs::ArrayOp::createArray(&trk.sends, world_alloc, (uint32_t)valid_sends.size());
                    memcpy(trk.sends.ptr, valid_sends.data(), valid_sends.size() * sizeof(MixSendShared));
                }
            }


            // compile note DSL.
            if (NotePatternCompiler::compile(
                    &trk.events,
                    &trk.total_cycles,
                    world_alloc,
                    trk_def.notes,
                    trk.is_drum,
                    trk_def.swing) == false)
            {
                LOG_ERROR("GrooveSongShared: failed to compile notes for track '%s'", tname ? tname : "?");
                return false;
            }


            // load track insert FX chain.
            if (__loadFxChain(&trk.fx_chain, world, world_alloc, trk_def.mix) == false)
                return false;
        }
    }

    return true;
}


} // namespace fun_groovebox