#pragma

#include <common/common_types.h>

#include "./action_value_setter.h"
#include "./temporal_header.h"



namespace fun_gate {


namespace action {
struct ColorBy {
    TemporalHeader header { {hashString64("ColorBy")} };

    ActionValueSetter<float, 4> value_setter;
};
} // namespace action


namespace action_data {
struct ColorBy {
    TemporalHeader header;

    float from[4];
    float by[4];
};
} // namespace action_data


} // namespace fun_gate
