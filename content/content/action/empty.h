#pragma

#include <common/common_types.h>



namespace fun_gate {


namespace action {
struct Empty {
    ActionTypeHash type_hash = hashString64("Empty");
};
} // namespace action


} // namespace fun_gate