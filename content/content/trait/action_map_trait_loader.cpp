#include <common/component/action_state.h>
#include <common/core/assert.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/object/object_def.h>
#include <def/trait/action_map_def.h>

#include "../action/action_state_op.h"
#include "../core/action_callback_manager.h"
#include "../core/trait_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./action_map.h"



namespace fun_gate {


struct ObjectDef;
struct ObjectLoadContext;

extern EngineAPI g_engine_api;
extern ComponentID g_action_state_component_id;


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    auto def = (ActionMapDef*)trait_def;
    auto world = obj->scene()->world();

    auto action_map =
            new
                (g_engine_api.World_pushStackAllocator(world, sizeof(ActionMap)))
                ActionMap(world, def->action_map_kv_pairs.len);
    action_map->owner(obj);

    ActionLoadContext action_ctx{ world };
    uint32_t max_action_data_bytes = 0;
    for (uint32_t pi=0; pi<def->action_map_kv_pairs.len; ++pi) {
        auto& pair = def->action_map_kv_pairs[pi];
        auto action_def = pair.value.get();
        auto action = ActionCallbackManager::dispatchOnLoad(&action_ctx, action_def);
        if (action == nullptr) {
            LOG_ERROR("cannot load Action --- %s,  %s", obj->makeObjPath().c_str(), pair.key.ptr.get());
            return nullptr;
        }

        // set action
        action_map->setAction(hashString64(pair.key.ptr.get()), action);

        // compute data bytes
        max_action_data_bytes =
                math::max(max_action_data_bytes, ActionCallbackManager::dispatchOnComputeActionDataBytes(world, action_def));
    }


    // Add component
    ActionStateComponent action_state{};

    action_state.data = (ActionData*)g_engine_api.World_pushStackAllocator(world, max_action_data_bytes);
    memset(action_state.data, 0, max_action_data_bytes);

    ActionStateComponentOp::setAction(obj, &action_state, action_map->findAction(hashString64("%onInit")));

    g_engine_api.World_addComponent(
            world,
            obj->entity(),
            g_action_state_component_id,
            &action_state,
            (obj_def)? obj_def->is_active : true
    );

    return action_map;
}


static void __onPoolUpdate (EcsWorldHandle world, float delta_time) {
    auto pool = g_engine_api.World_getComponentPool(world, g_action_state_component_id);
    auto scene = (Scene*)g_engine_api.World_get_user_data(world);

    for (uint32_t ci=0; ci<pool->active_count; ++ci) {
        auto action_state = (ActionStateComponent*)&pool->dense_array[pool->component_size_ * ci];
        if (action_state->action != nullptr) {
            ActionCallbackManager::dispatchOnActionUpdateFunc(
                    scene->getObject(pool->dense_to_entity[ci]),
                    action_state->action,
                    action_state->data,
                    delta_time
            );
        }
    }
}


static void __onAddComponentPools (EcsWorldHandle world, TraitDefHeader* trait_def) {
    if (g_engine_api.World_hasComponentPool(world, g_action_state_component_id) == true)
        return;


    auto max_entities = g_engine_api.World_get_max_entities(world);
    auto world_alloc = g_engine_api.World_getStackAllocator(world);
    ecs::RawPool pool;
    g_engine_api.Pool_createRawPool(
            &pool,
            world_alloc,
            sizeof(ActionStateComponent),
            max_entities,
            max_entities
    );
    g_engine_api.World_addComponentPool(world, g_action_state_component_id, &pool, true);

    auto scene = (Scene*)g_engine_api.World_get_user_data(world);

    g_engine_api.World_addOnUpdateFunc(world, scene->entity(), world, (EcsOnUpdateObjFunc)__onPoolUpdate);
}


void FunGateRegister__ActionMapTrait () {
    TraitCallbackManager::registerOnLoad             (             "ActionMap" , __onLoad, 1, OnTraitUpdateType::SHARED);
    TraitCallbackManager::registerOnAddComponentPools(hashString64("ActionMap"), __onAddComponentPools);
}


} // namespace fun_gate