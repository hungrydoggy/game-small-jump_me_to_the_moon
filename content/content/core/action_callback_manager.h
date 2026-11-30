#pragma once

#include <common/core/log.h>
#include <common/common_types.h>

#include "./action_load_context.h"



namespace fun_gate {

struct ActionDefHeader;
struct ActionLoadContext;

using OnActionLoadFunc = Action* (*) (ActionLoadContext* ctx, ActionDefHeader* action_def);
using OnComputeActionDataBytesFunc = uint32_t (*) (EcsWorldHandle world, ActionDefHeader* action_def);
using OnActionToStartFunc = void (*) (Object* owner, Action* action, ActionData* data);
using OnActionToEndFunc = void (*) (Object* owner, Action* action, ActionData* data);
using OnActionUpdateFunc = float (*) (Object* owner, Action* action, ActionData* data, float delta_time);


namespace ActionCallbackManager {


void registerFuncs (
        ActionTypeHash type_hash,
        OnActionLoadFunc on_load,
        OnComputeActionDataBytesFunc on_compute_action_data_bytes,
        OnActionToStartFunc on_action_to_start,
        OnActionToEndFunc on_action_to_end,
        OnActionUpdateFunc on_action_update
);

Action* dispatchOnLoad (ActionLoadContext* ctx, ActionDefHeader* action_def);

uint32_t dispatchOnComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def);

void dispatchOnActionToStartFunc (Object* owner, Action* action, ActionData* data);

void dispatchOnActionToEndFunc (Object* owner, Action* action, ActionData* data);

float dispatchOnActionUpdateFunc (Object* owner, Action* action, ActionData* data, float delta_time);

void clear ();


} // namespace ActionCallbackManager
} // namespace fun_gate