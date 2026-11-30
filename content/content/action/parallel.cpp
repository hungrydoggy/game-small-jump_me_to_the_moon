#include "./parallel.h"

#include <common/op/ecs_array.h>
#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/parallel_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./action_value_setter_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (ParallelActionDef*)action_def;

    auto action = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::Parallel))) action::Parallel();
    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);

    ActionValueSetterOp::build(
            &action->repeat_count_setter,
            ctx->world,
            def->repeat_count_value_setter,
            def->repeat_count_data_key_path,
            &def->repeat_count_value
    );

    ecs::ArrayOp::createArray(&action->children, world_alloc, def->children.len);
    for (uint32_t ci=0; ci<action->children.len; ++ci) {
        auto chl_def = def->children[ci].get();
        action->children[ci] = ActionCallbackManager::dispatchOnLoad(ctx, chl_def);
        if (action->children[ci] == nullptr)
            return nullptr;
    }

    ecs::ArrayOp::createArray(&action->child_data_offsets, world_alloc, def->children.len);
    uint32_t data_bytes = sizeof(action_data::Parallel);
    for (uint32_t ci=0; ci<def->children.len; ++ci) {
        action->child_data_offsets[ci] = data_bytes;
        data_bytes += ActionCallbackManager::dispatchOnComputeActionDataBytes(ctx->world, def->children[ci].get());
    }
    action->prl_data_bytes = data_bytes;

    return (Action*)action;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    auto def = (ParallelActionDef*)action_def;

    uint32_t data_bytes = sizeof(action_data::Parallel);
    for (uint32_t ci=0; ci<def->children.len; ++ci) {
        auto chl_def = def->children[ci].get();
        data_bytes += ActionCallbackManager::dispatchOnComputeActionDataBytes(world, chl_def);
    }

    return data_bytes;
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::Parallel*)action;
    auto ad  = (action_data::Parallel*)data;

    ActionValueSetterOp::set(&ad->repeat_count, &act->repeat_count_setter, owner);

    ad->cur_rpt_idx = 0;

    for (uint32_t ci=0; ci<act->children.len; ++ci) {
        auto chl_action = act->children[ci];
        auto chl_data   = (ActionData*)((uint8_t*)ad + act->child_data_offsets[ci]);
        ActionCallbackManager::dispatchOnActionToStartFunc(owner, chl_action, chl_data);
    }
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::Parallel*)action;
    auto ad  = (action_data::Parallel*)data;

    ad->cur_rpt_idx = ad->repeat_count - 1;

    for (uint32_t ci=0; ci<act->children.len; ++ci) {
        auto chl_action = act->children[ci];
        auto chl_data   = (ActionData*)((uint8_t*)ad + act->child_data_offsets[ci]);
        ActionCallbackManager::dispatchOnActionToEndFunc(owner, chl_action, chl_data);
    }

}


static float __updateSingleLoop (Object* owner, action::Parallel* act, action_data::Parallel* ad, float delta_time) {

    float min_chl_delta_time = delta_time;
    for (uint32_t ci=0; ci<act->children.len; ++ci) {

        auto chl_action = act->children[ci];
        auto chl_data   = (ActionData*)((uint8_t*)ad + act->child_data_offsets[ci]);

        auto left_dt = ActionCallbackManager::dispatchOnActionUpdateFunc(owner, chl_action, chl_data, delta_time);
        if (delta_time > 0.f)
            min_chl_delta_time = math::min(min_chl_delta_time, left_dt);
        else
            min_chl_delta_time = math::max(min_chl_delta_time, left_dt);
    }

    return min_chl_delta_time;
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    auto act = (action     ::Parallel*)action;
    auto ad  = (action_data::Parallel*)data;
    
    if (ad->repeat_count != kActionInfinityRepeat && (ad->cur_rpt_idx >= ad->repeat_count || ad->cur_rpt_idx < 0))
        return delta_time;

    while (delta_time != 0.f) {
        delta_time = __updateSingleLoop(owner, act, ad, delta_time);
        if (delta_time == 0.f)
            return 0.f;

        if (delta_time > 0.f) {
            ad->cur_rpt_idx += 1;

            auto no_more_repeat = ad->repeat_count != kActionInfinityRepeat && ad->cur_rpt_idx >= ad->repeat_count;
            if (no_more_repeat == true)
                return delta_time;

            if (ad->repeat_count == kActionInfinityRepeat)
                ad->cur_rpt_idx -= 1;

            auto tmp_rpt_idx = ad->cur_rpt_idx;
            __OnActionToStartFunc(owner, action, data);
            ad->cur_rpt_idx = tmp_rpt_idx;

        }else {  // delta_time < 0.f
            ad->cur_rpt_idx -= 1;

            auto no_more_repeat = ad->repeat_count != kActionInfinityRepeat && ad->cur_rpt_idx < 0;
            if (no_more_repeat == true)
                return delta_time;

            if (ad->repeat_count == kActionInfinityRepeat)
                ad->cur_rpt_idx += 1;

            auto tmp_rpt_idx = ad->cur_rpt_idx;
            __OnActionToEndFunc(owner, action, data);
            ad->cur_rpt_idx = tmp_rpt_idx;
        }

    }


    return 0.f;
}


void FunGateRegister__ParallelAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("Parallel"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate