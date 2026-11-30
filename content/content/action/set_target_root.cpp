#include "./set_target_root.h"

#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/set_target_root_def.h>

#include "../core/action_callback_manager.h"
#include "../object.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


static Action* __onLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    auto def = (SetTargetRootActionDef*)action_def;

    // make path_tokens
    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_scoped(frame_alloc);
    ecs::String replaced_path;
    ecs::StringOp::setReplacement(&replaced_path, frame_alloc, def->target_path.ptr.get(), def->target_path.len, "\\", 1, "/", 1);

    ecs::GrowableArray<ecs::String> path_tokens;
    ecs::StringOp::split(&path_tokens, 8, frame_alloc, replaced_path.ptr, replaced_path.len, "/", 1);


    // make action
    auto action = new (g_engine_api.World_pushStackAllocator(ctx->world, sizeof(action::SetTargetRoot))) action::SetTargetRoot();


    // make new ctx
    ActionLoadContext new_ctx{ ctx->world };
    if (def->is_relative == false) {
        ecs::ArrayOp::createArray(&new_ctx.target_path_hash_arr, frame_alloc, path_tokens.count);
        for (uint32_t ti=0; ti<path_tokens.count; ++ti)
            new_ctx.target_path_hash_arr[ti] = hashString64(path_tokens[ti].ptr);

    }else {
        ecs::ArrayOp::createArray(&new_ctx.target_path_hash_arr, frame_alloc, ctx->target_path_hash_arr.len + path_tokens.count);
        for (uint32_t pi=0; pi<ctx->target_path_hash_arr.len; ++pi)
            new_ctx.target_path_hash_arr[pi] = ctx->target_path_hash_arr[pi];
        for (uint32_t ti=0; ti<path_tokens.count; ++ti)
            new_ctx.target_path_hash_arr[ctx->target_path_hash_arr.len + ti] = hashString64(path_tokens[ti].ptr);
    }


    // load child
    action->child = ActionCallbackManager::dispatchOnLoad(&new_ctx, def->child.get());


    return (Action*)action;
}


static uint32_t __onComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    
    auto def = (SetTargetRootActionDef*)action_def;
    return ActionCallbackManager::dispatchOnComputeActionDataBytes(world, def->child.get());
}


static void __OnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action::SetTargetRoot*)action;
    return ActionCallbackManager::dispatchOnActionToStartFunc(owner, act->child, data);
}


static void __OnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    auto act = (action::SetTargetRoot*)action;
    return ActionCallbackManager::dispatchOnActionToEndFunc(owner, act->child, data);
}


static float __OnActionUpdate (Object* owner, Action* action, ActionData* data, float delta_time) {
    auto act = (action::SetTargetRoot*)action;
    return ActionCallbackManager::dispatchOnActionUpdateFunc(owner, act->child, data, delta_time);
}


void FunGateRegister__SetTargetRootAction () {
    ActionCallbackManager::registerFuncs(
        hashString64("SetTargetRoot"),
        __onLoad,
        __onComputeActionDataBytes,
        __OnActionToStartFunc,
        __OnActionToEndFunc,
        __OnActionUpdate
    );
}


} // namespace fun_gate