#pragma

#include <common/ecs/array.h>
#include <common/ecs/string.h>
#include <common/common_types.h>



namespace fun_gate {


namespace action {
struct Wait {
    ActionTypeHash type_hash = hashString64("Wait");

    float duration;
};
} // namespace action


namespace action_data {
struct Wait {
    float elapsed_time;
};
} // namespace action_data


} // namespace fun_gate