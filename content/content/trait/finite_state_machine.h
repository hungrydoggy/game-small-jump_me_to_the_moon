#pragma once

#include <common/core/getset.h>
#include <common/core/rectangle.h>
#include <common/ecs/array.h>
#include <common/ecs/fixed_hash_map.h>
#include <fun_tree/core/code_call_info.h>

#include "../op/param_buffer.h"
#include "./trait.h"



namespace fun_gate {


struct FiniteStateMachineDef;
struct FSMStateDef;

class FiniteStateMachine;


class FSMState {
public: // methods
    bool load (FiniteStateMachine* fsm, FSMStateDef* def);

    inline void onEnter (FiniteStateMachine* fsm, FSMState* from) const {
        if (on_enter_func_ != nullptr)
            on_enter_func_(fsm, (FSMState*)this, from);
    }

    inline void onUpdate (FiniteStateMachine* fsm, float delta_time) const {
        if (on_update_func_ != nullptr)
            on_update_func_(fsm, (FSMState*)this, delta_time);
    }

    inline void onLocalUpdate (FiniteStateMachine* fsm, float delta_time) const {
        if (on_local_update_func_ != nullptr)
            on_local_update_func_(fsm, (FSMState*)this, delta_time);
    }

    inline void onExit (FiniteStateMachine* fsm, FSMState* to) const {
        if (on_exit_func_ != nullptr)
            on_exit_func_(fsm, (FSMState*)this, to);
    }

    // return true if consumed
    inline bool onReceiveMessage (FiniteStateMachine* fsm, StringHash64 name, fun_tree::ParamBuffer* param_buffer) const {

        auto call_inf = message_receiver_map_.find(name);
        if (call_inf == nullptr)
            return false;

        return call_inf->invokeWithParamBuffer<void>(nullptr, param_buffer);
    }


private: // vars
    FiniteStateMachine* fsm_;

    OnFSMStateEnterFunc  on_enter_func_;
    OnFSMStateUpdateFunc on_update_func_;
    OnFSMStateUpdateFunc on_local_update_func_;
    OnFSMStateExitFunc   on_exit_func_;

    ecs::FixedHashMap<StringHash64, fun_tree::CodeCallInfo> message_receiver_map_;
    ecs::FixedHashMap<StringHash64, fun_tree::CodeCallInfo> local_message_receiver_map_;
};


class FiniteStateMachine : public Trait {
public: // get/set
    GETTER_CONST(FSMState*, cur_state)


public: // methods
    FiniteStateMachine ();

    virtual TraitTypeHash type_hash () const override;

    bool load (FiniteStateMachineDef* def);

    inline void setCurState (char const* name) {
        return setCurState(hashString64(name));
    }
    void setCurState (StringHash64 name_hash);

    void onUpdate (float delta_time);

    // return true if consumed
    inline bool onReceiveMessage (StringHash64 name, fun_tree::ParamBuffer* param_buffer) const {
        if (cur_state_ == nullptr)
            return false;

        return cur_state_->onReceiveMessage((FiniteStateMachine*)this, name, param_buffer);
    }


private: // vars
    ecs::Array<FSMState> states_;
    ecs::FixedHashMap<StringHash64, FSMState*> namehash_state_map_;
    FSMState* cur_state_;
};


} // namespace fun_gate