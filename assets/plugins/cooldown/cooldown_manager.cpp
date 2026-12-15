#include "./cooldown_manager.h"
#include "common/op/ecs_array.h"

#include <common/op/ecs_fixed_hash_map.h>
#include <common/engine_api.h>
#include <content/object.h>
#include <content/scene.h>

#include "./cooldown_manager_def.h"
#include "./cooldown_manager_shared.h"
#include "./cooldown.h"



using namespace fun_gate;

extern EngineAPI fun_gate::g_engine_api;


bool CooldownManager::startCooldown (StringHash64 name_hash) {
    uint32_t idx;
    auto cooldown = shared_->findCooldown(name_hash, &idx);
    if (cooldown == nullptr)
        return false;

    cooldown_data_list_[idx].elapsed_time = 0.f;
    return true;
}


bool CooldownManager::stopCooldown (StringHash64 name_hash) {
    uint32_t idx;
    auto cooldown = shared_->findCooldown(name_hash, &idx);
    if (cooldown == nullptr)
        return false;

    cooldown_data_list_[idx].elapsed_time = cooldown->duration;
    return true;
}


bool CooldownManager::load (ecs::StackAllocator* world_alloc, CooldownManagerShared const* shared, CooldownManagerDef* def) {
    shared_ = shared;

    ecs::ArrayOp::createArray(&cooldown_data_list_, world_alloc, def->cooldown_map_kv_pairs.len);

    struct UD {
        ecs::Array<CooldownData>& cooldown_data_list;
        CooldownManagerDef* def;
    }ud{cooldown_data_list_, def};
    shared->forEach(
            [](uint32_t idx, StringHash64 key, Cooldown* value, UD* ud)->bool {
                auto& pair = ud->def->cooldown_map_kv_pairs[idx];
                auto cd_def = pair.value.get();
                auto& cd_dat = ud->cooldown_data_list[idx];

                cd_dat.time_scale   = cd_def->time_scale;
                cd_dat.elapsed_time = (isnan(cd_def->elapsed_time))? cd_def->duration: cd_def->elapsed_time;
                return true;
            },
            &ud
    );

    return true;
}