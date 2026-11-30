#pragma once

#include <glm/glm.hpp>

#include <common/core/getset.h>
#include <common/common_types.h>

#include "../trait/trait.h"



namespace fun_gate {


class PhysicsBodyTrait : public Trait {
public: // get/set
    GETTER_SETTER(PhysicsBodyHandle, handle)

    bool is_active () const;
    void is_active (bool v);


public: // methods
    PhysicsBodyTrait (TraitTypeHash type_hash)
    :type_hash_(type_hash)
    {
    }

    TraitTypeHash type_hash () const override { return type_hash_; }

    glm::vec3 getLinearVelocity () const;

    inline void setLinearVelocity (glm::vec3 const& vel) {
        return setLinearVelocity(vel.x, vel.y, vel.z);
    }
    void setLinearVelocity (float vx, float vy, float vz);

    inline void addForce (glm::vec3 const& force) {
        return addForce(force.x, force.y, force.z);
    }
    void addForce (float x, float y, float z);

    inline void addTorque (glm::vec3 const& torque) {
        return addTorque(torque.x, torque.y, torque.z);
    }
    void addTorque (float x, float y, float z);


private: // vars
    TraitTypeHash type_hash_;

    PhysicsBodyHandle handle_;
};


} // namespace fun_gate
