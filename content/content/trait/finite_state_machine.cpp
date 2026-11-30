#include "./finite_state_machine.h"

#include <common/ecs/stack_allocator.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/engine_api.h>
#include <def/fsm/finite_state_machine_def.h>

#include "../object.h"
#include "../scene.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


bool FSMState::load (FiniteStateMachine* fsm, FSMStateDef* def) {

    fsm_ = fsm;

    on_enter_func_        = def->on_enter_func;
    on_update_func_       = def->on_update_func;
    on_local_update_func_ = def->on_local_update_func;
    on_exit_func_         = def->on_exit_func;

    auto world_alloc = g_engine_api.World_getStackAllocator(fsm_->owner()->scene()->world());

    ecs::FixedHashMapOp::create(&message_receiver_map_, world_alloc, def->msg_map_kv_pairs.len);
    for (uint32_t pi=0; pi<def->msg_map_kv_pairs.len; ++pi) {
        auto& pair = def->msg_map_kv_pairs[pi];
        auto& value = pair.value;
        message_receiver_map_.insert(hashString64(pair.key.ptr.get()), { value.path_hash, value.index });
    }

    ecs::FixedHashMapOp::create(&local_message_receiver_map_, world_alloc, def->local_msg_map_kv_pairs.len);
    for (uint32_t pi=0; pi<def->local_msg_map_kv_pairs.len; ++pi) {
        auto& pair = def->local_msg_map_kv_pairs[pi];
        auto& value = pair.value;
        local_message_receiver_map_.insert(hashString64(pair.key.ptr.get()), { value.path_hash, value.index });
    }

    return true;
}


FiniteStateMachine::FiniteStateMachine ()
:cur_state_(nullptr)
{
}


TraitTypeHash FiniteStateMachine::type_hash () const {
    return hashString64("FiniteStateMachine");
}


bool FiniteStateMachine::load (FiniteStateMachineDef* def) {

    if (owner() == nullptr) {
        LOG_ERROR("FiniteStateMachine.owner is nullptr");
        return false;
    }

    auto world_alloc = g_engine_api.World_getStackAllocator(owner()->scene()->world());

    ecs::ArrayOp::createArray(&states_, world_alloc, def->states.len);
    for (uint32_t si=0; si<def->states.len; ++si)
        states_[si].load(this, &def->states[si]);

    ecs::FixedHashMapOp::create(&namehash_state_map_, world_alloc, states_.len);
    for (uint32_t si=0; si<states_.len; ++si)
        namehash_state_map_.insert(hashString64(def->states[si].name.ptr.get()), &states_[si]);

    auto start_state_p = namehash_state_map_.find(hashString64(def->start_state_name.ptr.get()));
    if (start_state_p != nullptr) {
        cur_state_ = *start_state_p;
    }else {
        LOG_WARN("cannot find start state '%s'. defaulting to states_[0].", def->start_state_name.ptr.get());
        if (states_.len > 0)
            cur_state_ = &states_[0];
    }

    return true;
}

void FiniteStateMachine::setCurState (StringHash64 name_hash) {

    auto state_p = namehash_state_map_.find(name_hash);
    if (state_p == nullptr) {
        LOG_WARN("cannot find state --- %" PRIu64, name_hash);
        return;
    }

    auto old_state = cur_state_;
    auto new_state = *state_p;

    old_state->onExit(this, new_state);
    cur_state_ = new_state;
    cur_state_->onEnter(this, old_state);

}


void FiniteStateMachine::onUpdate (float delta_time) {

    if (cur_state_ == nullptr)
        return;

    cur_state_->onUpdate(this, delta_time);
}


} // namespace fun_gate