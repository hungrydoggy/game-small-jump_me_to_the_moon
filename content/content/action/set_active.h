#pragma

#include <common/ecs/array.h>
#include <common/common_types.h>

#include "./action_value_setter.h"



namespace fun_gate {


namespace action {
struct SetActive {
    ActionTypeHash type_hash = hashString64("SetActive");

    ecs::Array<StringHash64> target_path_hash_arr;

    ActionValueSetter<bool, 1> value_setter;
};
} // namespace action


namespace action_data {
struct SetActive {
    Object* target;
    bool value;
};
} // namespace action_data


} // namespace fun_gate