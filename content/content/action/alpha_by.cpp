#include "./alpha_by.h"

#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/alpha_by_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (AlphaByActionDef*)action_def;

    auto act = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::AlphaBy))) action::AlphaBy();
    temporal_action::loadTemporalHeader(ctx, &act->header, &def->header);

    ActionValueSetterOp::build(&act->value_setter, ctx->world, def->value_setter, def->data_key_path, &def->value);

    return (Action*)act;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::AlphaBy);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {

    temporal_action::toStart(owner, action, data);

    auto act = (action     ::AlphaBy*)action;
    auto ad  = (action_data::AlphaBy*)data;

    auto& tar_col = ad->header.target->color();
    ad->from = tar_col.a();

    ActionValueSetterOp::set(&ad->by, &act->value_setter, owner);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    temporal_action::toEnd(owner, action, data);

    auto ad = (action_data::AlphaBy*)data;

    auto& tar_col = ad->header.target->color();
    ad->from = tar_col.a() - ad->by;
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {

    auto progress = temporal_action::beginUpdate(action, data, delta_time);

    // apply
    auto ad = (action_data::AlphaBy*)data;

    auto col = ad->header.target->color();
    col.alpha(ad->by * progress + ad->from);
    ad->header.target->color(col);

    return temporal_action::endUpdate(action, data);
}


void FunGateRegister__AlphaByAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("AlphaBy"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate