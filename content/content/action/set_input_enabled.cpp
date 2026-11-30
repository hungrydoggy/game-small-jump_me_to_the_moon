#include "./set_input_enabled.h"

#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/set_input_enabled_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../project.h"
#include "./action_state_op.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;
extern Project g_project;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (SetInputEnabledActionDef*)action_def;

    auto action = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::SetInputEnabled))) action::SetInputEnabled();

    ActionValueSetterOp::build(&action->value_setter, ctx->world, def->value_setter, def->data_key_path, &def->value);

    return (Action*)action;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::SetInputEnabled);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::SetInputEnabled*)action;
    auto ad  = (action_data::SetInputEnabled*)data;

    ActionValueSetterOp::set(&ad->value, &act->value_setter, owner);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    auto ad = (action_data::SetInputEnabled*)data;
    g_project.is_user_input_enabled(ad->value);
    return delta_time;
}


void FunGateRegister__SetInputEnabledAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("SetInputEnabled"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate