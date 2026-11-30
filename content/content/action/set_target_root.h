#pragma

#include <common/ecs/string.h>
#include <common/common_types.h>

#include <def/action/set_active_def.h>



namespace fun_gate {


namespace action {
struct SetTargetRoot {
    ActionTypeHash type_hash = hashString64("SetTargetRoot");

    Action* child;
};
} // namespace action


} // namespace fun_gate