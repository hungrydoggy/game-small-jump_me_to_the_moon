#pragma once

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct GainFxDef {
    MixFxDefHeader header{ fun_gate::hashString64("Gain") };
    float value = 1.f;
};


} // namespace fun_groovebox