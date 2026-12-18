#include <common/core/log.h>
#include <common/ecs/stack_allocator.h>
#include <common/common_types.h>
#include <common/engine_api.h>

#include <content/core/shared_store.h>
#include <content/core/trait_callback_manager.h>
#include <content/object.h>
#include <content/scene.h>

#include "../def/player_def.h"
#include "../def/song_def.h"
#include "./player.h"
#include "./song_shared.h"
#include "./soundfont_shared.h"



using namespace fun_gate;


namespace fun_gate {
    struct ObjectDef;

    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


namespace {


static inline uint64_t __combineHash64 (uint64_t a, uint64_t b) {
    return a ^ (b + 0x9e3779b97f4a7c15ull + (a << 6) + (a >> 2));
}

} // anonymous namespace


static void __onUpdate (GroovePlayer* player, float delta_time) {
    player->runtime()->update();
}


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    auto def = (GroovePlayerDef*)trait_def;

    auto scene        = obj->scene();
    auto world        = scene->world();
    auto world_alloc  = g_engine_api.World_getStackAllocator(world);

    GrooveSongShared* song_shared = nullptr;
    GrooveSongDef*    song_def    = def->song.get();

    if (song_def != nullptr) {
        // SoundFontShared (shared by .sf2 asset path hash)
        char const* sf_path = song_def->soundfont.ptr.get();
        if (sf_path == nullptr || sf_path[0] == '\0') {
            LOG_ERROR("GroovePlayer: missing soundfont path in GrooveSong");
            return nullptr;
        }

        StringHash64 const sf_key = __combineHash64(hashString64("SoundFontShared"), hashString64(sf_path));
        auto sf_shared =
                scene->shared_tracker()->getOrCreate<SoundFontShared>(
                    world_alloc,
                    sf_key,
                    [sf_path](ecs::StackAllocator* alloc) -> SoundFontShared* {
                        auto sf = ecs::StackAllocatorOp::push<SoundFontShared>(alloc);
                        if (sf->load(sf_path) == false) {
                            sf->~SoundFontShared();
                            return nullptr;
                        }
                        return sf;
                    }
                );
        if (sf_shared == nullptr)
            return nullptr;


        // GrooveSongShared (shared by song content hash)
        StringHash64 const song_key =
                (song_def->ft_content_hash != 0)?
                    __combineHash64(hashString64("GrooveSongShared"), song_def->ft_content_hash):
                    0;

        song_shared =
                scene->shared_tracker()->getOrCreate<GrooveSongShared>(
                    world_alloc,
                    song_key,
                    [world, sf_shared, song_def](ecs::StackAllocator* alloc) -> GrooveSongShared* {
                        auto sh = ecs::StackAllocatorOp::push<GrooveSongShared>(alloc);
                        if (sh->load(world, sf_shared, song_def) == false)
                            return nullptr;
                        return sh;
                    }
                );
        if (song_shared == nullptr)
            return nullptr;
    }


    // GroovePlayerRuntime (unshared key=0 -> destructor auto-called on Scene release before SoundFontShared)
    auto runtime =
            scene->shared_tracker()->getOrCreate<GroovePlayerRuntime>(
                world_alloc,
                0,
                [song_shared, def](ecs::StackAllocator* alloc) -> GroovePlayerRuntime* {
                    auto rt = ecs::StackAllocatorOp::push<GroovePlayerRuntime>(alloc);
                    if (rt->init(song_shared, def->bus, def->volume, def->loop, def->play_on_start) == false) {
                        rt->~GroovePlayerRuntime();
                        return nullptr;
                    }
                    return rt;
                }
            );
    if (runtime == nullptr)
        return nullptr;


    // GroovePlayer Trait facade
    auto trait = ecs::StackAllocatorOp::push<GroovePlayer>(world_alloc);
    trait->owner(obj);
    trait->runtime(runtime);


    // register onUpdate
    g_engine_api.World_addOnUpdateFunc(world, obj->entity(), trait, (EcsOnUpdateObjFunc)__onUpdate);

    return trait;
}


} // namespace fun_groovebox



namespace fun_gate {
void FunGateRegister__GroovePlayerTrait () {
    TraitCallbackManager::registerOnLoad("GroovePlayer", fun_groovebox::__onLoad, 1, OnTraitUpdateType::SHARED);
}
} // namespace fun_gate