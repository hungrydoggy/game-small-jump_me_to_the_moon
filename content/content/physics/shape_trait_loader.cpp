#include <common/core/assert.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/common/trait_def_header.h>

#include "../core/trait_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./shape.h"



namespace fun_gate {


struct ObjectDef;
struct ObjectLoadContext;
struct PhysicsShapeDefHeader;

extern EngineAPI g_engine_api;


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {

    auto shape_trait =
            new
                (g_engine_api.World_pushStackAllocator(obj->scene()->world(), sizeof(PhysicsShapeTrait)))
                PhysicsShapeTrait(trait_def->type_hash);
    shape_trait->owner(obj);

    //NOTE: shape will be loaded and set on body trait loader

    return shape_trait;
}


void FunGateRegister__PhysicsShapeTrait () {
    TraitCallbackManager::registerOnLoad("PhysicsShape", __onLoad, kTraitInfinityMaxInstances, OnTraitUpdateType::NONE);
}


} // namespace fun_gate