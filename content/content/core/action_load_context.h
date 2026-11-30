#pragma once

#include <common/ecs/array.h>
#include <common/common_types.h>


namespace fun_gate {


struct ActionLoadContext {
    EcsWorldHandle world;
    ecs::Array<StringHash64> target_path_hash_arr;
};


} // namespace fun_gate