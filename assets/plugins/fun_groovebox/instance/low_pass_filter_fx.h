#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct LowPassFilter {
    MixFx header{ fun_gate::hashString64("LowPassFilter") };
    float cutoff_hz = 20000.0f;
    float q         = 0.7071f;
};
} // namespace mix_fx


} // namespace fun_groovebox