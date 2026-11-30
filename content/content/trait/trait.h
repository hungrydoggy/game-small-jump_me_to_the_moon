#pragma once

#include <common/core/getset.h>
#include <common/common_types.h>



namespace fun_gate {


class Object;


class Trait {
public: // get/set
    GETTER_SETTER(Object*, owner)


public: // methods
    Trait ()
    :owner_(nullptr)
    {
    }

    virtual TraitTypeHash type_hash () const = 0;


private: // vars
    Object* owner_;
};


} // namespace fun_gate
