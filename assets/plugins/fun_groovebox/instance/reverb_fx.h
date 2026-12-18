#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct Reverb {
    MixFx header{ fun_gate::hashString64("Reverb") };
    float room = 0.5f;
    float damp = 0.5f;
    float wet  = 0.3f;
    float dry  = 1.0f;
};
} // namespace mix_fx


} // namespace fun_groovebox