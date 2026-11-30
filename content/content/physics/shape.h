#pragma once

#include <common/core/getset.h>
#include <common/common_types.h>

#include "../trait/trait.h"



namespace fun_gate {


class PhysicsShapeTrait : public Trait {
public: // get/set
    GETTER_SETTER(PhysicsShapeHandle, shape)


public: // methods
    PhysicsShapeTrait (TraitTypeHash type_hash)
    :type_hash_(type_hash)
    {
    }

    TraitTypeHash type_hash () const override { return type_hash_; }


private: // vars
    TraitTypeHash type_hash_;

    PhysicsShapeHandle shape_;
};


} // namespace fun_gate
