#include "./pan_fx.h"

#include <common/core/math.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>

#include "../def/pan_fx_def.h"
#include "../mix_fx_callback_manager.h"



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


namespace {
    constexpr float kHalfPi = 1.57079632679489661923f;
}


static MixFx* __onLoad (MixFxLoadContext* ctx, MixFxDefHeader* fx_def) {
    auto def = (PanFxDef*)fx_def;

    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);
    auto fx = ecs::StackAllocatorOp::push<mix_fx::Pan>(world_alloc);

    float p = def->value;
    if (p < -1.f) p = -1.f;
    if (p >  1.f) p =  1.f;

    fx->value = p;
    if (math::abs(p) < 1e-6f) {
        fx->is_center = true;
        fx->is_left   = true;
        fx->gain_l    = 0.f;
        fx->gain_r    = 1.f;
    } else {
        fx->is_center = false;
        fx->is_left   = (p <= 0.f);
        float x       = fx->is_left ? (p + 1.f) : p;
        fx->gain_l    = math::cos(x * kHalfPi);
        fx->gain_r    = math::sin(x * kHalfPi);
    }

    return (MixFx*)fx;
}


static void __onProcess (
        MixFx const* fx_base,
        MixFxState*  state,
        float*       interleaved_buf,
        uint32_t     frames,
        uint32_t     sample_rate
) {
    auto fx = (mix_fx::Pan const*)fx_base;
    if (fx->is_center)
        return;

    float const gl = fx->gain_l;
    float const gr = fx->gain_r;

    if (fx->is_left) {
        for (uint32_t fi=0; fi<frames; ++fi) {
            float const l = interleaved_buf[fi * 2 + 0];
            float const r = interleaved_buf[fi * 2 + 1];
            interleaved_buf[fi * 2 + 0] = l + r * gl;
            interleaved_buf[fi * 2 + 1] = r * gr;
        }
    } else {
        for (uint32_t fi=0; fi<frames; ++fi) {
            float const l = interleaved_buf[fi * 2 + 0];
            float const r = interleaved_buf[fi * 2 + 1];
            interleaved_buf[fi * 2 + 0] = l * gl;
            interleaved_buf[fi * 2 + 1] = r + l * gr;
        }
    }
}


} // namespace fun_groovebox



namespace fun_gate {
void FunGateRegister__PanMixFx () {
    fun_groovebox::MixFxCallbackManager::registerFuncs(
            hashString64("Pan"),
            fun_groovebox::__onLoad,
            nullptr,
            nullptr,
            nullptr,
            fun_groovebox::__onProcess
    );
}
} // namespace fun_gate