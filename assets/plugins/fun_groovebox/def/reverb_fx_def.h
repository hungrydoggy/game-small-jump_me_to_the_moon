#pragma once

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct ReverbFxDef {
    MixFxDefHeader header{ fun_gate::hashString64("Reverb") };
    float room = 0.5f;  // 0.0 ~ 1.0 (decay / room size)
    float damp = 0.5f;  // 0.0 ~ 1.0 (high-frequency damping)
    float wet  = 0.3f;  // 1.0 for send bus
    float dry  = 1.0f;  // 0.0 for send bus
};


} // namespace fun_groovebox