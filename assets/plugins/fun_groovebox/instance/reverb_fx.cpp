#include "./reverb_fx.h"

#include <string.h>

#include <common/core/math.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>

#include "../def/reverb_fx_def.h"
#include "../mix_fx_callback_manager.h"



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


namespace {
    constexpr uint32_t kCombBase   [8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    constexpr uint32_t kAllpassBase[4] = {  556,  441,  341,  225 };
    constexpr uint32_t kStereoSpread   = 23;

    constexpr float kFixedInputGain = 0.015f;
    constexpr float kScaleWet       = 3.f;
    constexpr float kAllpassGain    = 0.5f;


    static inline float __clamp01 (float v) {
        if (v < 0.f) return 0.f;
        if (v > 1.f) return 1.f;
        return v;
    }


    static inline uint32_t __scaleDelay (uint32_t base_44k, uint32_t sample_rate) {
        uint32_t const sr = (sample_rate > 0) ? sample_rate : 48000;
        uint32_t const n  = (uint32_t)((double)base_44k * (double)sr / 44100.0 + 0.5);
        return (n > 0)? n : 1;
    }


    static inline float* __delayBase (mix_fx_state::Reverb* st) {
        return reinterpret_cast<float*>(st + 1);
    }
} // anonymous namespace


static MixFx* __onLoad (MixFxLoadContext* ctx, MixFxDefHeader* fx_def) {
    auto def = (ReverbFxDef*)fx_def;

    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);
    auto fx = ecs::StackAllocatorOp::push<mix_fx::Reverb>(world_alloc);
    fx->room = __clamp01(def->room);
    fx->damp = __clamp01(def->damp);
    fx->wet  = math::max(def->wet, 0.f);
    fx->dry  = math::max(def->dry, 0.f);

    return (MixFx*)fx;
}


static uint32_t __onComputeStateBytes (MixFx const* fx, uint32_t sample_rate) {
    uint32_t total_floats = 0;

    for (uint32_t ci=0; ci<mix_fx_state::Reverb::kNumCombs; ++ci) {
        total_floats += __scaleDelay(kCombBase[ci], sample_rate);
        total_floats += __scaleDelay(kCombBase[ci] + kStereoSpread, sample_rate);
    }
    for (uint32_t ai=0; ai<mix_fx_state::Reverb::kNumAllpasses; ++ai) {
        total_floats += __scaleDelay(kAllpassBase[ai], sample_rate);
        total_floats += __scaleDelay(kAllpassBase[ai] + kStereoSpread, sample_rate);
    }

    return (uint32_t)(sizeof(mix_fx_state::Reverb) + (size_t)total_floats * sizeof(float));
}


static void __onResetState (MixFx const* fx, MixFxState* state) {
    auto st = (mix_fx_state::Reverb*)state;

    memset(st->comb_idx_l , 0, sizeof(st->comb_idx_l ));
    memset(st->comb_idx_r , 0, sizeof(st->comb_idx_r ));
    memset(st->comb_filt_l, 0, sizeof(st->comb_filt_l));
    memset(st->comb_filt_r, 0, sizeof(st->comb_filt_r));
    memset(st->ap_idx_l   , 0, sizeof(st->ap_idx_l   ));
    memset(st->ap_idx_r   , 0, sizeof(st->ap_idx_r   ));

    if (st->total_delay_floats > 0)
        memset(__delayBase(st), 0, (size_t)st->total_delay_floats * sizeof(float));
}


static void __onInitState (MixFx const* fx_base, MixFxState* state, uint32_t sample_rate) {
    auto fx = (mix_fx::Reverb const*)fx_base;
    auto st = (mix_fx_state::Reverb*)state;

    st->feedback = 0.70f + fx->room * 0.28f; // 0.70 ~ 0.98
    st->damp1    = fx->damp * 0.4f;
    st->damp2    = 1.f - st->damp1;
    st->wet_gain = fx->wet * kScaleWet;
    st->dry_gain = fx->dry;

    uint32_t offset = 0;
    for (uint32_t ci=0; ci<mix_fx_state::Reverb::kNumCombs; ++ci) {
        st->comb_off_l[ci] = offset;
        st->comb_len_l[ci] = __scaleDelay(kCombBase[ci], sample_rate);
        offset += st->comb_len_l[ci];

        st->comb_off_r[ci] = offset;
        st->comb_len_r[ci] = __scaleDelay(kCombBase[ci] + kStereoSpread, sample_rate);
        offset += st->comb_len_r[ci];
    }

    for (uint32_t ai=0; ai<mix_fx_state::Reverb::kNumAllpasses; ++ai) {
        st->ap_off_l[ai] = offset;
        st->ap_len_l[ai] = __scaleDelay(kAllpassBase[ai], sample_rate);
        offset += st->ap_len_l[ai];

        st->ap_off_r[ai] = offset;
        st->ap_len_r[ai] = __scaleDelay(kAllpassBase[ai] + kStereoSpread, sample_rate);
        offset += st->ap_len_r[ai];
    }

    st->total_delay_floats = offset;

    __onResetState(fx_base, state);
}


static void __onProcess (
        MixFx const* fx_base,
        MixFxState*  state,
        float*       interleaved_buf,
        uint32_t     frames,
        uint32_t     sample_rate
) {
    auto st    = (mix_fx_state::Reverb*)state;
    float* mem = __delayBase(st);

    float const feedback = st->feedback;
    float const damp1    = st->damp1;
    float const damp2    = st->damp2;
    float const wet_gain = st->wet_gain;
    float const dry_gain = st->dry_gain;

    for (uint32_t fi=0; fi<frames; ++fi) {
        float const in_l  = interleaved_buf[fi * 2 + 0];
        float const in_r  = interleaved_buf[fi * 2 + 1];
        float const input = (in_l + in_r) * kFixedInputGain;

        float out_l = 0.f;
        float out_r = 0.f;

        // 8 parallel lowpass-feedback comb filters per channel
        for (uint32_t ci=0; ci<mix_fx_state::Reverb::kNumCombs; ++ci) {
            {
                float*   buf  = mem + st->comb_off_l[ci];
                uint32_t idx  = st->comb_idx_l[ci];
                float    y    = buf[idx];
                float    filt = y * damp2 + st->comb_filt_l[ci] * damp1;
                if (math::abs(filt) < 1e-20f)
                    filt = 0.f;
                st->comb_filt_l[ci] = filt;
                buf[idx] = input + filt * feedback;
                idx += 1;
                if (idx >= st->comb_len_l[ci])
                    idx = 0;
                st->comb_idx_l[ci] = idx;
                out_l += y;
            }
            {
                float*   buf  = mem + st->comb_off_r[ci];
                uint32_t idx  = st->comb_idx_r[ci];
                float    y    = buf[idx];
                float    filt = y * damp2 + st->comb_filt_r[ci] * damp1;
                if (math::abs(filt) < 1e-20f)
                    filt = 0.f;
                st->comb_filt_r[ci] = filt;
                buf[idx] = input + filt * feedback;
                idx += 1;
                if (idx >= st->comb_len_r[ci])
                    idx = 0;
                st->comb_idx_r[ci] = idx;
                out_r += y;
            }
        }

        // 4 series unity-gain Schroeder allpass filters per channel
        for (uint32_t ai=0; ai<mix_fx_state::Reverb::kNumAllpasses; ++ai) {
            {
                float*   buf    = mem + st->ap_off_l[ai];
                uint32_t idx    = st->ap_idx_l[ai];
                float    bufout = buf[idx];
                float    w      = out_l + kAllpassGain * bufout;
                if (math::abs(w) < 1e-20f)
                    w = 0.f;
                buf[idx] = w;
                out_l = bufout - kAllpassGain * w;
                idx += 1;
                if (idx >= st->ap_len_l[ai])
                    idx = 0;
                st->ap_idx_l[ai] = idx;
            }
            {
                float*   buf    = mem + st->ap_off_r[ai];
                uint32_t idx    = st->ap_idx_r[ai];
                float    bufout = buf[idx];
                float    w      = out_r + kAllpassGain * bufout;
                if (math::abs(w) < 1e-20f)
                    w = 0.f;
                buf[idx] = w;
                out_r = bufout - kAllpassGain * w;
                idx += 1;
                if (idx >= st->ap_len_r[ai])
                    idx = 0;
                st->ap_idx_r[ai] = idx;
            }
        }

        interleaved_buf[fi * 2 + 0] = in_l * dry_gain + out_l * wet_gain;
        interleaved_buf[fi * 2 + 1] = in_r * dry_gain + out_r * wet_gain;
    }
}


} // namespace fun_groovebox



namespace fun_gate {
void FunGateRegister__ReverbMixFx () {
    fun_groovebox::MixFxCallbackManager::registerFuncs(
            hashString64("Reverb"),
            fun_groovebox::__onLoad,
            fun_groovebox::__onComputeStateBytes,
            fun_groovebox::__onInitState,
            fun_groovebox::__onResetState,
            fun_groovebox::__onProcess
    );
}
} // namespace fun_gate