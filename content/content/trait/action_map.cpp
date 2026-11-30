#include "./action_map.h"

#include <common/op/ecs_fixed_hash_map.h>
#include <common/engine_api.h>

#include "../action/action_state_op.h"
#include "../object.h"
#include "../scene.h"



namespace fun_gate {


constexpr TraitTypeHash kActionMapTypeHash = hashString64("ActionMap");

extern EngineAPI g_engine_api;
extern ComponentID g_action_state_component_id;


ActionMap::ActionMap (EcsWorldHandle world, uint32_t size) {
    ecs::FixedHashMapOp::create(&action_map_, g_engine_api.World_getStackAllocator(world), size);
}


TraitTypeHash ActionMap::type_hash () const {
    return kActionMapTypeHash;
}

static inline ActionStateComponent* __getActionStateComponent (Object* owner) {
    auto pool = g_engine_api.World_getComponentPool(owner->scene()->world(), g_action_state_component_id);
    return (ActionStateComponent*)g_engine_api.Pool_get(pool, owner->entity());
}

bool ActionMap::activateAction (StringHash64 name_hash) {
    auto action = findAction(name_hash);
    if (action == nullptr)
        return false;

    ActionStateComponentOp::setAction(owner(), __getActionStateComponent(owner()), action);
    return true;
}

void ActionMap::inactivateAction () {
    ActionStateComponentOp::setAction(owner(), __getActionStateComponent(owner()), nullptr);
}

} // namespace fun_gate