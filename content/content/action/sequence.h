#pragma

#include <common/ecs/array.h>
#include <common/common_types.h>

#include "./action_value_setter.h"



namespace fun_gate {


namespace action {
struct Sequence {
    ActionTypeHash type_hash = hashString64("Sequence");

    ActionValueSetter<uint16_t, 1> repeat_count_setter;

    ecs::Array<Action*> children;

    uint32_t seq_data_bytes = 0;
    ecs::Array<uint32_t> child_data_offsets;
};
} // namespace action


namespace action_data {
struct Sequence {
    uint16_t repeat_count = 1;
    int16_t cur_rpt_idx = 0;
    int16_t cur_chl_idx = 0;
    
};
} // namespace action_data


} // namespace fun_gate