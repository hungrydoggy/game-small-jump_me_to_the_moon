#include "./cooldown_manager.h"

#include <common/op/ecs_fixed_hash_map.h>
#include <common/engine_api.h>
#include <content/object.h>
#include <content/scene.h>



using namespace fun_gate;

extern EngineAPI   fun_gate::g_engine_api;


CooldownManager::CooldownManager (EcsWorldHandle world, uint32_t size) {
    ecs::FixedHashMapOp::create(&cooldown_map_, g_engine_api.World_getStackAllocator(world), size);
}


TraitTypeHash CooldownManager::type_hash () const {
    return hashString64("CooldownManager");
}


bool CooldownManager::startCooldown (StringHash64 name_hash) {
    auto cooldown = findCooldown(name_hash);
    if (cooldown == nullptr)
        return false;

    cooldown->start();
    return true;
}


bool CooldownManager::stopCooldown (StringHash64 name_hash) {
    auto cooldown = findCooldown(name_hash);
    if (cooldown == nullptr)
        return false;

    cooldown->stop();
    return true;
}