#include <common/core/assert.h>
#include <common/ecs/stack_allocator.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <content/core/shared_store.h>
#include <content/core/trait_callback_manager.h>
#include <content/object.h>
#include <content/scene.h>
#include <def/object/object_def.h>

#include "./cooldown_manager_def.h"
#include "./cooldown_manager_shared.h"
#include "./cooldown_manager.h"
#include "./cooldown.h"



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

static bool __onCooldownUpdate (uint32_t idx, uint32_t ei, StringHash64 key, Cooldown* value, OnCooldownUpdateUserData* ud) {
    auto data = ud->manager->getCooldownData(idx);

    if (data->elapsed_time >= value->duration)
        return true;

    data->elapsed_time += ud->delta_time * data->time_scale;
    if (data->elapsed_time < value->duration) {
        if (value->on_update) {
            value->on_update(ud->manager, value, data, ud->delta_time);
            return true;
        }
    }else {
        if (value->on_expire) {
            value->on_expire(ud->manager, value, data);
            return true;
        }
    }

    return true;
}


static void __onUpdate (CooldownManager* cooldown_manager, float delta_time) {
    OnCooldownUpdateUserData ud { cooldown_manager, delta_time };
    cooldown_manager->shared()->forEach(__onCooldownUpdate, &ud);
}


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    auto def = (CooldownManagerDef*)trait_def;
    auto scene = obj->scene();
    auto world = scene->world();
    auto world_alloc = g_engine_api.World_getStackAllocator(world);
    auto world_marker = ecs::StackAllocatorOp::getMarker(world_alloc);

    auto shared =
            scene->shared_tracker()->getOrCreate<CooldownManagerShared>(
                    world_alloc,
                    def->header.ft_content_hash,
                    [world_alloc, def](ecs::StackAllocator* alloc) -> CooldownManagerShared* {
                        auto sh = ecs::StackAllocatorOp::push<CooldownManagerShared>(alloc);
                        if (sh->load(world_alloc, def) == false)
                            return nullptr;
                        return sh;
                    }
            );
    if (shared == nullptr) {
        ecs::StackAllocatorOp::popToMarker(world_alloc, world_marker);
        return nullptr;
    }

    auto cooldown_manager = ecs::StackAllocatorOp::push<CooldownManager>(world_alloc);
    cooldown_manager->owner(obj);
    if (cooldown_manager->load(world_alloc, shared, def) == false) {
        ecs::StackAllocatorOp::popToMarker(world_alloc, world_marker);
        return nullptr;
    }


    g_engine_api.World_addOnUpdateFunc(world, obj->entity(), cooldown_manager, (EcsOnUpdateObjFunc)__onUpdate);

    return cooldown_manager;
}



namespace fun_gate {

void FunGateRegister__CooldownManagerTrait () {
    TraitCallbackManager::registerOnLoad("CooldownManager", __onLoad, 1, OnTraitUpdateType::SHARED);
}

}  // namespace fun_gate