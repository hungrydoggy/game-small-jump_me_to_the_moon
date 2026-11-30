#include "./empty.h"

#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/empty_def.h>

#include "../core/action_callback_manager.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (EmptyActionDef*)action_def;

    auto action = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::Empty))) action::Empty();
    return (Action*)action;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return 0;
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    return delta_time;
}


void FunGateRegister__EmptyAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("Empty"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate