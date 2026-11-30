#pragma

#include <common/ecs/array.h>
#include <common/ecs/string.h>
#include <common/common_types.h>

#include <def/action/script_def.h>



namespace fun_gate {


namespace action {
struct Script {
    ActionTypeHash type_hash = hashString64("Script");

    OnScriptFunc       on_script;
    OnMakeUserDataFunc on_make_user_data;
};
} // namespace action


namespace action_data {
struct Script {
    void* user_data = nullptr;
};
} // namespace action_data


} // namespace fun_gate