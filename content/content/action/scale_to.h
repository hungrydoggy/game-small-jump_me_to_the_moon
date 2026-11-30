#pragma once

#include <common/ecs/string.h>
#include <common/common_types.h>

#include "./action_value_setter.h"
#include "./temporal_header.h"



namespace fun_gate {


namespace action {
struct ScaleTo {
    TemporalHeader header { {hashString64("ScaleTo")} };

    ActionValueSetter<float, 3> value_setter;
};
} // namespace action


namespace action_data {
struct ScaleTo {
    TemporalHeader header;

    float from[3];
    float to  [3]{ 1.f, 1.f, 1.f };
};
} // namespace action_data


} // namespace fun_gate
