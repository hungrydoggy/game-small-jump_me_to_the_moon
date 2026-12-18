#pragma once

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct LowPassFilterFxDef {
    MixFxDefHeader header{ fun_gate::hashString64("LowPassFilter") };
    float value = 20000.f;
    float q     = 0.7071f;
};


} // namespace fun_groovebox