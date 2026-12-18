#pragma once

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct HighPassFilterFxDef {
    MixFxDefHeader header{ fun_gate::hashString64("HighPassFilter") };
    float value = 20.f;     // cutoff Hz
    float q     = 0.7071f;  // resonance (Butterworth default)
};


} // namespace fun_groovebox