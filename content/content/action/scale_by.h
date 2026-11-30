#pragma

#include <common/common_types.h>

#include "./action_value_setter.h"
#include "./temporal_header.h"



namespace fun_gate {


namespace action {
struct ScaleBy {
    TemporalHeader header { {hashString64("ScaleBy")} };

    ActionValueSetter<float, 3> value_setter;
};
} // namespace action


namespace action_data {
struct ScaleBy {
    TemporalHeader header;

    float from[3];
    float by[3];
};
} // namespace action_data


} // namespace fun_gate
