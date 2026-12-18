#pragma once

#include "./groovebox_common.h"



namespace fun_groovebox {


struct MixFx {
    MixFxTypeHash type_hash = 0;
};


struct MixFxState {
};


namespace mix_fx_state {
struct Biquad {
    float b0, b1, b2, a1, a2;  // coefficients based on sample_rate (computed once in on_init_state).
    float z1_l, z2_l;          // left channel delay registers.
    float z1_r, z2_r;          // right channel delay registers.
};
} // namespace mix_fx_state


} // namespace fun_groovebox