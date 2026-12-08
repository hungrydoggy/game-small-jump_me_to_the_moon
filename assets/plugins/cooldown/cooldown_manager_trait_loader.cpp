#include <common/core/assert.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <content/core/trait_callback_manager.h>
#include <content/object.h>
#include <content/scene.h>
#include <def/object/object_def.h>

#include "./cooldown_manager_def.h"
#include "./cooldown_manager.h"



namespace fun_gate {

    struct ObjectDef;
    struct ObjectLoadContext;

    extern EngineAPI g_engine_api;

} // namespace fun_gate


namespace {
    struct OnCooldownUpdateUserData {
        CooldownManager* manager;
        float delta_time;
    };
}

static bool __onCooldownUpdate (uint32_t idx, StringHash64 key, Cooldown* value, OnCooldownUpdateUserData* ud) {
    if (value->elapsed_time >= value->duration)
        return true;

    value->elapsed_time += ud->delta_time;
    if (value->elapsed_time < value->duration) {
        if (value->on_update) {
            value->on_update(ud->manager, value, ud->delta_time);
            return true;
        }
    }else {
        if (value->on_expire) {
            value->on_expire(ud->manager, value);
            return true;
        }
    }

    return true;
}


static void __onUpdate (CooldownManager* cooldown_manager, float delta_time) {
    OnCooldownUpdateUserData ud { cooldown_manager, delta_time };
    cooldown_manager->forEach(__onCooldownUpdate, &ud);
}


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    auto def = (CooldownManagerDef*)trait_def;
    auto world = obj->scene()->world();

    auto cooldown_manager =
            new
                (g_engine_api.World_pushStackAllocator(world, sizeof(CooldownManager)))
                CooldownManager(world, def->cooldown_map_kv_pairs.len);
    cooldown_manager->owner(obj);

    for (uint32_t ci=0; ci<def->cooldown_map_kv_pairs.len; ++ci) {
        auto& pair = def->cooldown_map_kv_pairs[ci];
        auto cd_def = pair.value.get();

        auto cooldown =
                new
                    (g_engine_api.World_pushStackAllocator(world, sizeof(Cooldown)))
                    Cooldown{};

        cooldown->time_scale = cd_def->time_scale;
        cooldown->duration   = cd_def->duration;
        cooldown->elapsed_time = (isnan(cd_def->elapsed_time))? cooldown->duration: cd_def->elapsed_time;

        cooldown->on_update =
                (OnCooldownUpdateFunc)fun_tree::CodeSetRegistry::getCode(cd_def->on_update.path_hash, cd_def->on_update.index);
        cooldown->on_expire =
                (OnCooldownExpireFunc)fun_tree::CodeSetRegistry::getCode(cd_def->on_expire.path_hash, cd_def->on_expire.index);

        // set cooldown
        cooldown_manager->setCooldown(hashString64(pair.key.ptr.get()), cooldown);
    }

    
    g_engine_api.World_addOnUpdateFunc(world, obj->entity(), cooldown_manager, (EcsOnUpdateObjFunc)__onUpdate);

    return cooldown_manager;
}



namespace fun_gate {

void FunGateRegister__CooldownManagerTrait () {
    TraitCallbackManager::registerOnLoad("CooldownManager", __onLoad, 1, OnTraitUpdateType::SHARED);
}

}  // namespace fun_gate