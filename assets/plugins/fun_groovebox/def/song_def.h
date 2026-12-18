#pragma once

#include "../mix_fx_def_header.h"
#include "./mix_bus_def.h"
#include "./track_def.h"



namespace fun_groovebox {


struct GrooveSongDef {
    fun_gate::StringHash64                               ft_content_hash = 0;  // computed in post_node_load

    fun_gate::RelString                                  name;
    fun_gate::RelString                                  soundfont;            // asset-relative .sf2 path
    float                                                bpm             = 120.0f;
    float                                                beats_per_cycle = 4.0f;

    fun_gate::RelArray<MixBusDef>                        buses;
    fun_gate::RelArray<GrooveTrackDef>                   tracks;
    fun_gate::RelArray<fun_gate::RelPtr<MixFxDefHeader>> mix;                  // master insert FX chain
};


} // namespace fun_groovebox