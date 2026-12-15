#include "./cooldown_manager_shared.h"

#include <common/op/ecs_fixed_hash_map.h>
#include <fun_tree/code_set_registry.h>

#include "./cooldown_manager_def.h"
#include "./cooldown.h"



bool CooldownManagerShared::load (ecs::StackAllocator* world_alloc, CooldownManagerDef* def) {

    ecs::FixedHashMapOp::create(&cooldown_map_, world_alloc, def->cooldown_map_kv_pairs.len);


    for (uint32_t ci=0; ci<def->cooldown_map_kv_pairs.len; ++ci) {
        auto& pair = def->cooldown_map_kv_pairs[ci];
        auto cd_def = pair.value.get();

        auto cooldown = ecs::StackAllocatorOp::push<Cooldown>(world_alloc);
        cooldown->duration = cd_def->duration;

        cooldown->on_update =
                (OnCooldownUpdateFunc)fun_tree::CodeSetRegistry::getCode(cd_def->on_update.path_hash, cd_def->on_update.index);
        cooldown->on_expire =
                (OnCooldownExpireFunc)fun_tree::CodeSetRegistry::getCode(cd_def->on_expire.path_hash, cd_def->on_expire.index);

        // set cooldown
        cooldown_map_.insert(hashString64(pair.key.ptr.get()), cooldown);
    }

    return true;
}