#pragma once

#include <def/op/rel_array.h>
#include <def/op/rel_string.h>

#include "../mix_fx_def_header.h"
#include "./mix_send_def.h"



namespace fun_groovebox {


struct GrooveTrackDef {
    fun_gate::RelString                                  name;
    fun_gate::RelString                                  sound;          // e.g. 'gm_marimba', 'gm_drums'
    fun_gate::RelString                                  bus;            // empty or 'master' -> master bus
    float                                                swing  = 0.0f;  // 0.0 = off, > 0 = swing amount
    float                                                volume = 1.0f;
    fun_gate::RelArray<MixSendDef>                       sends;
    fun_gate::RelArray<fun_gate::RelString>              notes;          // 1 element = 1 cycle
    fun_gate::RelArray<fun_gate::RelPtr<MixFxDefHeader>> mix;
};


} // namespace fun_groovebox