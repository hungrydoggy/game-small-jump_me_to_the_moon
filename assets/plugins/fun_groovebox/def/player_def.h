#pragma once

#include <common/audio_types.h>
#include <def/common/trait_def_header.h>

#include "./song_def.h"



namespace fun_groovebox {


struct GroovePlayerDef {
    fun_gate::TraitDefHeader        header{ fun_gate::hashString64("GroovePlayer") };

    fun_gate::RelPtr<GrooveSongDef> song;
    fun_gate::AudioBus              bus           = fun_gate::AudioBus::BGM;
    float                           volume        = 1.0f;
    bool                            loop          = true;
    bool                            play_on_start = false;
};


} // namespace fun_groovebox