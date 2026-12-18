#pragma once

#include <stdint.h>

#include <common/ecs_handles.h>

#include "./groovebox_common.h"



namespace fun_groovebox {


struct MixFx;
struct MixFxDefHeader;
struct MixFxLoadContext;
struct MixFxState;

using OnMixFxLoadFunc              = MixFx*   (*) (MixFxLoadContext* ctx, MixFxDefHeader* fx_def);
using OnComputeMixFxStateBytesFunc = uint32_t (*) (MixFx const* fx, uint32_t sample_rate);
using OnMixFxInitStateFunc         = void     (*) (MixFx const* fx, MixFxState* state, uint32_t sample_rate);
using OnMixFxResetStateFunc        = void     (*) (MixFx const* fx, MixFxState* state);
using OnMixFxProcessFunc           = void     (*) (MixFx const* fx, MixFxState* state, float* interleaved_buf, uint32_t frames, uint32_t sample_rate);


struct MixFxLoadContext {
    fun_gate::EcsWorldHandle world = nullptr;
};



namespace MixFxCallbackManager {


void registerFuncs (
        MixFxTypeHash                type_hash,
        OnMixFxLoadFunc              on_load,
        OnComputeMixFxStateBytesFunc on_compute_state_bytes,
        OnMixFxInitStateFunc         on_init_state,
        OnMixFxResetStateFunc        on_reset_state,
        OnMixFxProcessFunc           on_process
);

MixFx*   dispatchOnLoad              (MixFxLoadContext* ctx, MixFxDefHeader* fx_def);
uint32_t dispatchOnComputeStateBytes (MixFx const* fx, uint32_t sample_rate);
void     dispatchOnInitState         (MixFx const* fx, MixFxState* state, uint32_t sample_rate);
void     dispatchOnResetState        (MixFx const* fx, MixFxState* state);
void     dispatchOnProcess           (MixFx const* fx, MixFxState* state, float* interleaved_buf, uint32_t frames, uint32_t sample_rate);

void clear ();


} // namespace MixFxCallbackManager
} // namespace fun_groovebox