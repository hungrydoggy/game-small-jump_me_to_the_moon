#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/getset.h>
#include <common/core/rectangle.h>
#include <common/ecs/fixed_hash_map.h>

#include "./trait.h"



namespace fun_gate {


struct ActionMapDef;
struct ActionStateComponent;


class ActionMap : public Trait {
public: // methods
    ActionMap (EcsWorldHandle world, uint32_t size);

    virtual TraitTypeHash type_hash () const override;

    inline Action* findAction (StringHash64 name_hash) const {
        auto act_pp = action_map_.find(name_hash);
        if (act_pp == nullptr)
            return nullptr;

        return *act_pp;
    }

    inline void setAction (StringHash64 name_hash, Action* action) {
        action_map_.insert(name_hash, action);
    }

    inline uint32_t count () const { return action_map_.count; }

    template <class Func, class UserDataType=void>
    void forEach (Func&& func, UserDataType* user_data=nullptr) const {
        action_map_.forEach(func, user_data);
    }

    bool activateAction (StringHash64 name_hash);
    void inactivateAction ();


private: // vars
    ecs::FixedHashMap<StringHash64, Action*> action_map_;
};


} // namespace fun_gate