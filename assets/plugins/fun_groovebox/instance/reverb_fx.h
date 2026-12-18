#pragma once

#include "../mix_fx.h"



namespace fun_groovebox {


namespace mix_fx {
struct Reverb {
    MixFx header{ fun_gate::hashString64("Reverb") };
    float room = 0.5f;  // 0.0 ~ 1.0
    float damp = 0.5f;  // 0.0 ~ 1.0
    float wet  = 0.3f;  // send bus: 1.0
    float dry  = 1.0f;   // send bus: 0.0
};
} // namespace mix_fx


namespace mix_fx_state {
struct Reverb {
    static constexpr uint32_t kNumCombs     = 8;
    static constexpr uint32_t kNumAllpasses = 4;

    float    feedback;
    float    damp1;
    float    damp2;
    float    wet_gain;
    float    dry_gain;
    uint32_t total_delay_floats;

    uint32_t comb_off_l [kNumCombs];
    uint32_t comb_off_r [kNumCombs];
    uint32_t comb_len_l [kNumCombs];
    uint32_t comb_len_r [kNumCombs];
    uint32_t comb_idx_l [kNumCombs];
    uint32_t comb_idx_r [kNumCombs];
    float    comb_filt_l[kNumCombs];
    float    comb_filt_r[kNumCombs];

    uint32_t ap_off_l   [kNumAllpasses];
    uint32_t ap_off_r   [kNumAllpasses];
    uint32_t ap_len_l   [kNumAllpasses];
    uint32_t ap_len_r   [kNumAllpasses];
    uint32_t ap_idx_l   [kNumAllpasses];
    uint32_t ap_idx_r   [kNumAllpasses];

    // followed immediately in memory by: float delay_mem[total_delay_floats]
};
} // namespace mix_fx_state


} // namespace fun_groovebox