#pragma once

#include <stdint.h>

#include <common/common_types.h>
#include <common/core/getset.h>
#include <common/ecs/array.h>
#include <common/ecs_handles.h>

#include "../mix_fx.h"
#include "../note_pattern_compiler.h"
#include "./soundfont_shared.h"



struct tsf;


namespace fun_groovebox {


struct GrooveSongDef;


struct MixSendShared {
    uint32_t bus_idx = 0;
    float    amount  = 0.f;
};


struct MixBusShared {
    fun_gate::StringHash64       name_hash = 0;
    fun_gate::ecs::Array<MixFx*> fx_chain;
};


struct GrooveTrackShared {
    fun_gate::StringHash64 name_hash      =  0;
    int32_t                preset_index   =  0;
    int32_t                target_bus_idx = -1; // -1 : master,  >= 0 : buses_[idx]
    float                  volume         =  1.f;
    double                 total_cycles   =  1.0;
    bool                   is_drum        =  false;

    fun_gate::ecs::Array<MixSendShared   > sends;
    fun_gate::ecs::Array<GrooveTrackEvent> events;
    fun_gate::ecs::Array<MixFx*          > fx_chain;
};


class GrooveSongShared {
public: // get/set
    GETTER(float                                         , bpm            )
    GETTER(float                                         , beats_per_cycle)
    GETTER(fun_gate::ecs::Array<MixBusShared     > const&, buses          )
    GETTER(fun_gate::ecs::Array<GrooveTrackShared> const&, tracks         )
    GETTER(fun_gate::ecs::Array<MixFx*           > const&, master_fx_chain)
    
    inline tsf* base_sf () const {
        return (soundfont_)? soundfont_->handle() : nullptr;
    }


public: // methods
    GrooveSongShared  () = default;
    ~GrooveSongShared () = default;

    bool load (fun_gate::EcsWorldHandle world, SoundFontShared const* soundfont, GrooveSongDef* def);


private: // vars
    SoundFontShared const* soundfont_ = nullptr;
    float bpm_                        = 120.f;
    float beats_per_cycle_            = 4.f;

    fun_gate::ecs::Array<MixBusShared     > buses_;
    fun_gate::ecs::Array<GrooveTrackShared> tracks_;
    fun_gate::ecs::Array<MixFx*           > master_fx_chain_;
};


} // namespace fun_groovebox