#pragma once

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct PanFxDef {
    MixFxDefHeader header{ fun_gate::hashString64("Pan") };
    float value = 0.f;  // -1.0 (L) ~ +1.0 (R)
};


} // namespace fun_groovebox