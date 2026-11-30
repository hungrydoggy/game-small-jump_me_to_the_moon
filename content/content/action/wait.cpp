#include "./wait.h"

#include <common/core/assert.h>
#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/wait_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (WaitActionDef*)action_def;

    auto act = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::Wait))) action::Wait();
    act->duration = def->duration;

    return (Action*)act;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::Wait);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::Wait*)action;
    auto ad  = (action_data::Wait*)data;
    ad->elapsed_time = 0.f;
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::Wait*)action;
    auto ad  = (action_data::Wait*)data;
    ad->elapsed_time = act->duration;
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    auto act = (action     ::Wait*)action;
    auto ad  = (action_data::Wait*)data;
    ad->elapsed_time += delta_time;

    // check end
    if (ad->elapsed_time > act->duration) {
        auto overflow = ad->elapsed_time - act->duration;
        ad->elapsed_time = act->duration;
        return overflow;
    }else if (ad->elapsed_time < 0.f) {
        auto underflow = ad->elapsed_time;
        ad->elapsed_time = 0.f;
        return underflow;
    }

    return 0.f;
}


void FunGateRegister__WaitAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("Wait"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate