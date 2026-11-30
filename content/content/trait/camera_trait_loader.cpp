#include <common/core/assert.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/trait/camera_def.h>

#include "../core/trait_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./camera.h"



namespace fun_gate {


struct ObjectDef;
struct ObjectLoadContext;

extern EngineAPI g_engine_api;


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    auto camera =
            new
                (g_engine_api.World_pushStackAllocator(obj->scene()->world(), sizeof(Camera)))
                Camera();
    camera->owner(obj);

    auto def = (CameraDef*)trait_def;
    switch (def->projection_type) {
        case ProjectionType::ORTHOGONAL:
            camera->setOrthogonal(def->screen_rect, def->near_distance, def->far_distance);
            break;
        case ProjectionType::PERSPECTIVE:
            camera->setPerspective(def->aspect_ratio, def->fov, def->near_distance, def->far_distance);
            break;
    }

    obj->scene()->onCameraLoad(camera);

    return camera;
}


void FunGateRegister__CameraTrait () {
    TraitCallbackManager::registerOnLoad("Camera", __onLoad, 1, OnTraitUpdateType::NONE);
}


} // namespace fun_gate