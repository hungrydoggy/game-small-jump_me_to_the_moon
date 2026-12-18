#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct Pan {
    MixFx header{ fun_gate::hashString64("Pan") };
    float left_gain  = 0.7071f; // constant-power precomputed at load
    float right_gain = 0.7071f;
};
} // namespace mix_fx


} // namespace fun_groovebox