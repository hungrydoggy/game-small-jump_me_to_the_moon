#include "./action_state_op.h"

#include <common/component/action_state.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_string.h>
#include <common/engine_api.h>

#include "../core/action_callback_manager.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


namespace ActionStateComponentOp {


void setAction (Object* owner, ActionStateComponent* cmp, Action* action) {
    cmp->action = action;
    if (cmp->action == nullptr)
        return;


    ActionCallbackManager::dispatchOnActionToStartFunc(owner, cmp->action, cmp->data);
}


void loadTargetPathHashArr (ecs::Array<StringHash64>& target_path_hash_arr, ActionLoadContext* ctx, char const* target_path, uint32_t target_path_len) {
    // make target_path_hash_arr
    auto world_alloc = g_engine_api.World_getStackAllocator(ctx->world);
    if (target_path_len == 0) {
        // case: target_path is null
        ecs::ArrayOp::createArray(&target_path_hash_arr, world_alloc, ctx->target_path_hash_arr.len + 1);
        for (uint32_t pi=0; pi<target_path_hash_arr.len; ++pi)
            target_path_hash_arr[pi] = ctx->target_path_hash_arr[pi];
        target_path_hash_arr[target_path_hash_arr.len - 1] = hashString64(".");

    }else {
        // case: target_path is not null

        // make tokens
        auto frame_alloc = g_engine_api.get_FrameAllocator();
        ecs::ScopedMarker frame_scoped(frame_alloc);
        ecs::String replaced_path;
        ecs::StringOp::setReplacement(&replaced_path, frame_alloc, target_path, target_path_len, "\\", 1, "/", 1);

        ecs::GrowableArray<ecs::String> tokens;
        ecs::StringOp::split(&tokens, 8, frame_alloc, replaced_path.ptr, replaced_path.len, "/", 1);

        // set
        ecs::ArrayOp::createArray(&target_path_hash_arr, world_alloc, ctx->target_path_hash_arr.len + tokens.count);
        for (uint32_t pi=0; pi<ctx->target_path_hash_arr.len; ++pi)
            target_path_hash_arr[pi] = ctx->target_path_hash_arr[pi];

        for (uint32_t ti=0; ti<tokens.count; ++ti)
            target_path_hash_arr[ctx->target_path_hash_arr.len + ti] = hashString64(tokens[ti].ptr);
    }
}


}  // namespace ActionStateComponentOp
} // namespace fun_gate