#pragma

#include <common/common_types.h>

#include "./action_value_setter.h"
#include "./temporal_header.h"



namespace fun_gate {


namespace action {
struct AlphaTo {
    TemporalHeader header { {hashString64("AlphaTo")} };

    ActionValueSetter<float, 1> value_setter;
};
} // namespace action


namespace action_data {
struct AlphaTo {
    TemporalHeader header;

    float from;
    float to;
};
} // namespace action_data


} // namespace fun_gate
