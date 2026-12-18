#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct LowPassFilter {
    MixFx header{ fun_gate::hashString64("LowPassFilter") };
    float cutoff_hz = 20000.f;
    float q         = 0.70710678f;
};
} // namespace mix_fx


namespace mix_fx_state {
struct LowPassFilter {
    float b0, b1, b2, a1, a2;
    float z1_l, z2_l;
    float z1_r, z2_r;
};
} // namespace mix_fx_state


} // namespace fun_groovebox