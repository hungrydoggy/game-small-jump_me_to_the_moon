#include "./set_active.h"

#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/set_active_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "./action_state_op.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (SetActiveActionDef*)action_def;

    auto action = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::SetActive))) action::SetActive();

    ActionValueSetterOp::build(&action->value_setter, ctx->world, def->value_setter, def->data_key_path, &def->value);

    // make target_path_hash_arr
    ActionStateComponentOp::loadTargetPathHashArr(action->target_path_hash_arr, ctx, def->target_path.ptr.get(), def->target_path.len);


    return (Action*)action;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::SetActive);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::SetActive*)action;
    auto ad  = (action_data::SetActive*)data;

    ad->target = owner->findByPathHashArray(act->target_path_hash_arr.ptr, act->target_path_hash_arr.len);

    ActionValueSetterOp::set(&ad->value, &act->value_setter, owner);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    auto ad = (action_data::SetActive*)data;
    ad->target->is_active_self(ad->value);
    return delta_time;
}


void FunGateRegister__SetActiveAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("SetActive"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate