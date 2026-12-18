#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct Pan {
    MixFx header{ fun_gate::hashString64("Pan") };
    float value     = 0.f;  // -1.0 (L) ~ +1.0 (R)
    float gain_l    = 0.f;  // precomputed cos(x * pi/2)
    float gain_r    = 1.f;  // precomputed sin(x * pi/2)
    bool  is_center = true;
    bool  is_left   = true; // value <= 0.0f
};
} // namespace mix_fx


} // namespace fun_groovebox