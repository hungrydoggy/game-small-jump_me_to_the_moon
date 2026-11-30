#include "./script.h"

#include <common/core/assert.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <fun_tree/code_set_registry.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (ScriptActionDef*)action_def;

    auto action = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::Script))) action::Script();
    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);

    action->on_script = (OnScriptFunc)fun_tree::CodeSetRegistry::getCode(def->on_script.path_hash, def->on_script.index);

    if (def->on_make_user_data.isValid()) {
        action->on_make_user_data =
                (OnMakeUserDataFunc)fun_tree::CodeSetRegistry::getCode(
                    def->on_make_user_data.path_hash, def->on_make_user_data.index
                );
    }

    return (Action*)action;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::Script);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::Script*)action;
    auto ad  = (action_data::Script*)data;

    if (ad->user_data == nullptr && act->on_make_user_data != nullptr)
        ad->user_data = act->on_make_user_data(owner, 0.f);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::Script*)action;
    auto ad  = (action_data::Script*)data;

    if (ad->user_data == nullptr && act->on_make_user_data != nullptr)
        ad->user_data = act->on_make_user_data(owner, 1.f);
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    auto act = (action     ::Script*)action;
    auto ad  = (action_data::Script*)data;

    return act->on_script(owner, delta_time, ad->user_data);
}


void FunGateRegister__ScriptAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("Script"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate