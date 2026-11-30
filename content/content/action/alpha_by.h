#pragma

#include <common/common_types.h>

#include "./action_value_setter.h"
#include "./temporal_header.h"



namespace fun_gate {


namespace action {
struct AlphaBy {
    TemporalHeader header { {hashString64("AlphaBy")} };

    ActionValueSetter<float, 1> value_setter;
};
} // namespace action


namespace action_data {
struct AlphaBy {
    TemporalHeader header;

    float from;
    float by;
};
} // namespace action_data


} // namespace fun_gate
