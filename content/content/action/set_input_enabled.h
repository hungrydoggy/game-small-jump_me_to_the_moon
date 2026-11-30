#pragma

#include <common/ecs/array.h>
#include <common/common_types.h>

#include "./action_value_setter.h"



namespace fun_gate {


namespace action {
struct SetInputEnabled {
    ActionTypeHash type_hash = hashString64("SetInputEnabled");

    ActionValueSetter<bool, 1> value_setter;
};
} // namespace action


namespace action_data {
struct SetInputEnabled {
    bool value;
};
} // namespace action_data


} // namespace fun_gate