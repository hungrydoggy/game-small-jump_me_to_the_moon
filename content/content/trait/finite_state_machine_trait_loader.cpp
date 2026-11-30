#include <common/core/assert.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/fsm/finite_state_machine_def.h>

#include "../core/trait_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./finite_state_machine.h"



namespace fun_gate {


struct ObjectDef;
struct ObjectLoadContext;

extern EngineAPI g_engine_api;


static void __onUpdate (FiniteStateMachine* fsm, float delta_time) {
    fsm->onUpdate(delta_time);
}


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {

    auto world = obj->scene()->world();
    auto world_alloc = g_engine_api.World_getStackAllocator(world);
    auto world_marker = ecs::StackAllocatorOp::getMarker(world_alloc);

    auto fsm =
            new
                (g_engine_api.World_pushStackAllocator(world, sizeof(FiniteStateMachine)))
                FiniteStateMachine();
    fsm->owner(obj);

    auto is_loaded = fsm->load((FiniteStateMachineDef*)trait_def);
    if (is_loaded == false) {
        ecs::StackAllocatorOp::popToMarker(world_alloc, world_marker);
        return nullptr;
    }

    g_engine_api.World_addOnUpdateFunc(world, obj->entity(), fsm, (EcsOnUpdateObjFunc)__onUpdate);

    return fsm;
}


static bool __onTraitReceiveMessage (Trait* trait, StringHash64 name, fun_tree::ParamBuffer* param_buffer) {
    auto fsm = (FiniteStateMachine*)trait;
    return fsm->onReceiveMessage(name, param_buffer);
}


static bool __onPostLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    auto fsm = obj->fsm();
    auto cur_state = fsm->cur_state();
    if (cur_state != nullptr)
        cur_state->onEnter(fsm, nullptr);

    return true;
}


void FunGateRegister__FiniteStateMachineTrait () {
    TraitCallbackManager::registerOnLoad("FiniteStateMachine", __onLoad, 1, OnTraitUpdateType::SHARED);
    TraitCallbackManager::registerOnPostLoad(hashString64("FiniteStateMachine"), __onPostLoad);
    TraitCallbackManager::registerOnTraitReceiveMessage(hashString64("FiniteStateMachine"), __onTraitReceiveMessage);
}


} // namespace fun_gate