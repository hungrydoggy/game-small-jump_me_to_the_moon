#pragma once

#include <common/ecs/pool.h>
#include <common/ecs/array.h>



namespace fun_gate {


struct ActionLoadContext;
struct ActionStateComponent;


namespace ActionStateComponentOp {

    void setAction (Object* owner, ActionStateComponent* cmp, Action* action);

    void update (ecs::Pool<ActionStateComponent>* pool);

    void loadTargetPathHashArr (
            ecs::Array<StringHash64>& target_path_hash_arr,
            ActionLoadContext* ctx,
            char const* target_path,
            uint32_t target_path_len
    );

}  // namespace ActionStateComponentOp


} // namespace fun_gate