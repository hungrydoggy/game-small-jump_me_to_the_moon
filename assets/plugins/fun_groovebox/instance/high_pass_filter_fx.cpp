#include "./high_pass_filter_fx.h"

#include <common/core/math.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>

#include "../def/high_pass_filter_fx_def.h"
#include "../mix_fx_callback_manager.h"



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


namespace {
    constexpr float kTwoPi = 6.28318530717958647692f;
}


static MixFx* __onLoad (MixFxLoadContext* ctx, MixFxDefHeader* fx_def) {
    auto def = (HighPassFilterFxDef*)fx_def;

    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);
    auto fx = ecs::StackAllocatorOp::push<mix_fx::HighPassFilter>(world_alloc);
    fx->cutoff_hz = def->value;
    fx->q         = math::max(def->q, 0.1f);

    return (MixFx*)fx;
}


static uint32_t __onComputeStateBytes (MixFx const* fx, uint32_t sample_rate) {
    return sizeof(mix_fx_state::HighPassFilter);
}


static void __onResetState (MixFx const* fx, MixFxState* state) {
    auto st = (mix_fx_state::HighPassFilter*)state;
    st->z1_l = 0.f;
    st->z2_l = 0.f;
    st->z1_r = 0.f;
    st->z2_r = 0.f;
}


static void __onInitState (MixFx const* fx_base, MixFxState* state, uint32_t sample_rate) {
    auto fx = (mix_fx::HighPassFilter const*)fx_base;
    auto st = (mix_fx_state::HighPassFilter*)state;

    float const sr       = (sample_rate > 0)? (float)sample_rate : 48000.f;
    float const max_freq = sr * 0.45f;
    float cutoff = math::clamp(fx->cutoff_hz, 10.f, max_freq);

    float const w0     = kTwoPi * cutoff / sr;
    float const cos_w0 = math::cos(w0);
    float const sin_w0 = math::sin(w0);
    float const alpha  = sin_w0 / (2.f * fx->q);
    float const inv_a0 = 1.f / (1.f + alpha);

    st->b0 =  ( 1.f + cos_w0) * 0.5f * inv_a0;
    st->b1 = -( 1.f + cos_w0)        * inv_a0;
    st->b2 =  ( 1.f + cos_w0) * 0.5f * inv_a0;
    st->a1 =  (-2.f * cos_w0)        * inv_a0;
    st->a2 =  ( 1.f - alpha )        * inv_a0;

    __onResetState(fx_base, state);
}


static void __onProcess (
        MixFx const* fx_base,
        MixFxState*  state,
        float*       interleaved_buf,
        uint32_t     frames,
        uint32_t     sample_rate
) {
    auto st = (mix_fx_state::HighPassFilter*)state;

    float const b0 = st->b0,  b1 = st->b1,  b2 = st->b2;
    float const a1 = st->a1,  a2 = st->a2;
    float z1_l = st->z1_l,  z2_l = st->z2_l;
    float z1_r = st->z1_r,  z2_r = st->z2_r;

    for (uint32_t fi=0; fi<frames; ++fi) {
        float const xl = interleaved_buf[fi * 2 + 0];
        float const yl = b0 * xl + z1_l;
        z1_l = b1 * xl - a1 * yl + z2_l;
        z2_l = b2 * xl - a2 * yl;
        interleaved_buf[fi * 2 + 0] = yl;

        float const xr = interleaved_buf[fi * 2 + 1];
        float const yr = b0 * xr + z1_r;
        z1_r = b1 * xr - a1 * yr + z2_r;
        z2_r = b2 * xr - a2 * yr;
        interleaved_buf[fi * 2 + 1] = yr;
    }

    st->z1_l = (math::abs(z1_l) < 1e-20f) ? 0.f : z1_l;
    st->z2_l = (math::abs(z2_l) < 1e-20f) ? 0.f : z2_l;
    st->z1_r = (math::abs(z1_r) < 1e-20f) ? 0.f : z1_r;
    st->z2_r = (math::abs(z2_r) < 1e-20f) ? 0.f : z2_r;
}


} // namespace fun_groovebox



namespace fun_gate {
void FunGateRegister__HighPassFilterMixFx () {
    fun_groovebox::MixFxCallbackManager::registerFuncs(
            hashString64("HighPassFilter"),
            fun_groovebox::__onLoad,
            fun_groovebox::__onComputeStateBytes,
            fun_groovebox::__onInitState,
            fun_groovebox::__onResetState,
            fun_groovebox::__onProcess
    );
}
} // namespace fun_gate