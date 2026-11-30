#include "./color_to.h"

#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/color_to_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (ColorToActionDef*)action_def;

    auto act = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::ColorTo))) action::ColorTo();
    temporal_action::loadTemporalHeader(ctx, &act->header, &def->header);

    ActionValueSetterOp::build(&act->value_setter, ctx->world, def->value_setter, def->data_key_path, def->value);

    return (Action*)act;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::ColorTo);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {

    temporal_action::toStart(owner, action, data);

    auto act = (action     ::ColorTo*)action;
    auto ad  = (action_data::ColorTo*)data;

    auto& tar_col = ad->header.target->color();
    ad->from[0] = tar_col.r();
    ad->from[1] = tar_col.g();
    ad->from[2] = tar_col.b();
    ad->from[3] = tar_col.a();
    
    ActionValueSetterOp::set(ad->to, &act->value_setter, owner);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    temporal_action::toEnd(owner, action, data);
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {

    auto progress = temporal_action::beginUpdate(action, data, delta_time);

    // apply
    auto ad = (action_data::ColorTo*)data;

    ad->header.target->color(
            (ad->to[0] - ad->from[0]) * progress + ad->from[0],
            (ad->to[1] - ad->from[1]) * progress + ad->from[1],
            (ad->to[2] - ad->from[2]) * progress + ad->from[2],
            (ad->to[3] - ad->from[3]) * progress + ad->from[3]
    );

    return temporal_action::endUpdate(action, data);
}


void FunGateRegister__ColorToAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("ColorTo"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate