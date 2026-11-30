#include "./rotate_by.h"

#include <common/core/assert.h>
#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/rotate_by_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (RotateByActionDef*)action_def;

    auto act = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::RotateBy))) action::RotateBy();
    temporal_action::loadTemporalHeader(ctx, &act->header, &def->header);

    ActionValueSetterOp::build(&act->value_setter, ctx->world, def->value_setter, def->data_key_path, def->value);

    return (Action*)act;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    return sizeof(action_data::RotateBy);
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {

    temporal_action::toStart(owner, action, data);

    auto act = (action     ::RotateBy*)action;
    auto ad  = (action_data::RotateBy*)data;

    auto tar_rot = glm::normalize(ad->header.target->rotation());
    ad->from[0] = tar_rot.x;
    ad->from[1] = tar_rot.y;
    ad->from[2] = tar_rot.z;
    ad->from[3] = tar_rot.w;

    ActionValueSetterOp::set(ad->by, &act->value_setter, owner);

    auto to_rot = glm::normalize(tar_rot * glm::quat{ ad->by[3], ad->by[0], ad->by[1], ad->by[2] });
    ad->to[0] = to_rot.x;
    ad->to[1] = to_rot.y;
    ad->to[2] = to_rot.z;
    ad->to[3] = to_rot.w;
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    temporal_action::toEnd(owner, action, data);
    
    auto ad = (action_data::RotateBy*)data;

    auto tar_rot = glm::normalize(ad->header.target->rotation());
    ad->to[0] = tar_rot.x;
    ad->to[1] = tar_rot.y;
    ad->to[2] = tar_rot.z;
    ad->to[3] = tar_rot.w;

    auto inv_rot =
            glm::normalize(
                tar_rot * glm::inverse(glm::quat{ ad->by[3], ad->by[0], ad->by[1], ad->by[2] })
            );
    ad->from[0] = inv_rot.x;
    ad->from[1] = inv_rot.y;
    ad->from[2] = inv_rot.z;
    ad->from[3] = inv_rot.w;
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {

    auto progress = temporal_action::beginUpdate(action, data, delta_time);

    // apply
    auto ad = (action_data::RotateBy*)data;

    ad->header.target->rotation(
            glm::slerp(
                glm::quat{ ad->from[3], ad->from[0], ad->from[1], ad->from[2], },
                glm::quat{ ad->to  [3], ad->to  [0], ad->to  [1], ad->to  [2], },
                progress
            )
    );

    return temporal_action::endUpdate(action, data);
}


void FunGateRegister__RotateByAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("RotateBy"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate