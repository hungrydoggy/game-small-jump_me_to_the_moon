#include "./gain_fx.h"

#include <string.h>

#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>

#include "../def/gain_fx_def.h"
#include "../mix_fx_callback_manager.h"



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


static MixFx* __onLoad (MixFxLoadContext* ctx, MixFxDefHeader* fx_def) {
    auto def = (GainFxDef*)fx_def;

    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);
    auto fx = ecs::StackAllocatorOp::push<mix_fx::Gain>(world_alloc);
    fx->value = (def->value >= 0.0f) ? def->value : 0.0f;

    return (MixFx*)fx;
}


static void __onProcess (
        MixFx const* fx_base,
        MixFxState*  state,
        float*       interleaved_buf,
        uint32_t     frames,
        uint32_t     sample_rate
) {
    auto fx  = (mix_fx::Gain const*)fx_base;
    float g  = fx->value;

    if (g == 1.0f)
        return;

    uint32_t const sample_count = frames * 2;
    if (g == 0.0f) {
        memset(interleaved_buf, 0, sample_count * sizeof(float));
        return;
    }

    for (uint32_t i = 0; i < sample_count; ++i)
        interleaved_buf[i] *= g;
}


} // namespace fun_groovebox



namespace fun_gate {
void FunGateRegister__GainMixFx () {
    fun_groovebox::MixFxCallbackManager::registerFuncs(
            hashString64("Gain"),
            fun_groovebox::__onLoad,
            nullptr,
            nullptr,
            nullptr,
            fun_groovebox::__onProcess
    );
}
} // namespace fun_gate