#include "./rotate_to.h"

#include <common/core/assert.h>
#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/rotate_to_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (RotateToActionDef*)action_def;

    auto act = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::RotateTo))) action::RotateTo();
    temporal_action::loadTemporalHeader(ctx, &act->header, &def->header);

    ActionValueSetterOp::build(&act->value_setter, ctx->world, def->value_setter, def->data_key_path, def->value);

    return (Action*)act;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::RotateTo);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {

    temporal_action::toStart(owner, action, data);

    auto act = (action     ::RotateTo*)action;
    auto ad  = (action_data::RotateTo*)data;

    auto tar_rot = glm::normalize(ad->header.target->rotation());
    ad->from[0] = tar_rot.x;
    ad->from[1] = tar_rot.y;
    ad->from[2] = tar_rot.z;
    ad->from[3] = tar_rot.w;

    ActionValueSetterOp::set(ad->to, &act->value_setter, owner);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    temporal_action::toEnd(owner, action, data);
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {

    auto progress = temporal_action::beginUpdate(action, data, delta_time);

    // apply
    auto ad = (action_data::RotateTo*)data;

    ad->header.target->rotation(
            glm::slerp(
                glm::quat{ ad->from[3], ad->from[0], ad->from[1], ad->from[2], },
                glm::quat{ ad->to  [3], ad->to  [0], ad->to  [1], ad->to  [2], },
                progress
            )
    );

    return temporal_action::endUpdate(action, data);
}


void FunGateRegister__RotateToAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("RotateTo"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate