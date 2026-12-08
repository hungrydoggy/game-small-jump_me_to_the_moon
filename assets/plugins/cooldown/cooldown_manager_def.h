#pragma once

#include <common/ecs/fixed_hash_map.h>
#include <common/common_types.h>
#include <def/common/key_value_pair.h>
#include <def/common/trait_def_header.h>
#include <def/core/rel_array.h>
#include <def/core/rel_string.h>

#include "./cooldown_def.h"



using namespace fun_gate;


struct CooldownManagerDef {
    TraitDefHeader header { hashString64("CooldownManager") };

    RelArray<KeyValuePair<RelString, RelPtr<CooldownDef>>> cooldown_map_kv_pairs;
};