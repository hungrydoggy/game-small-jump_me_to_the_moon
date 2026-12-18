#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct Gain {
    MixFx header{ fun_gate::hashString64("Gain") };
    float value = 1.f;
};
} // namespace mix_fx


} // namespace fun_groovebox