#include <common/core/log.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>
#include <content/core/shared_store.h>
#include <content/core/trait_callback_manager.h>
#include <def/object/object_def.h>
#include <content/object.h>
#include <content/object_load_context.h>
#include <content/scene.h>

#include "./device_camera_def.h"
#include "./device_camera.h"



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_device_camera {


namespace {

static inline uint64_t __combineHash64 (uint64_t a, uint64_t b) {
    return a ^ (b + 0x9e3779b97f4a7c15ull + (a << 6) + (a >> 2));
}

} // anonymous namespace


static void __onUpdate (DeviceCamera* dev_cam, float dt) {
    auto shared = dev_cam->shared();
    shared->update();

    if (shared->is_open() && shared->has_dyn_tex()) {
        if (dev_cam->is_view_bound() == false || dev_cam->bound_tex_generation() != shared->tex_generation())
            dev_cam->bindViewTexture(shared->dyn_tex_handle(), shared->tex_generation());

    }else if (dev_cam->is_view_bound()) {
        dev_cam->unbindViewTexture();
    }
}


static Trait* __onLoad (
        ObjectLoadContext* ctx,
        Object*            obj,
        ObjectDef*         obj_def,
        TraitDefHeader*    trait_def
) {
    auto def   = (DeviceCameraDef*)trait_def;
    auto scene = obj->scene();
    if (scene == nullptr) {
        LOG_ERROR("DeviceCamera::__onLoad scene is null --- %s", obj->makeObjPath().c_str());
        return nullptr;
    }


    auto world        = scene->world();
    auto world_alloc  = g_engine_api.World_getStackAllocator(world);


    // load shared
    StringHash64 const dc_key = __combineHash64(hashString64("DeviceCameraShared"), def->header.ft_content_hash);
    auto dc_shared =
            scene->shared_tracker()->getOrCreate<DeviceCameraShared>(
                world_alloc,
                dc_key,
                [scene, def](ecs::StackAllocator* alloc) -> DeviceCameraShared* {
                    auto dc = ecs::StackAllocatorOp::push<DeviceCameraShared>(alloc);
                    if (dc->load(scene, def) == false) {
                        dc->~DeviceCameraShared();
                        return nullptr;
                    }
                    return dc;
                }
            );
    if (dc_shared == nullptr)
        return nullptr;


    // load trait
    auto trait = ecs::StackAllocatorOp::push<DeviceCamera>(world_alloc);
    trait->owner(obj);
    if (trait->load(dc_shared, def) == false)
        return nullptr;


    // register onUpdate
    g_engine_api.World_addOnUpdateFunc(world, obj->entity(), trait, (EcsOnUpdateObjFunc)__onUpdate);

    return trait;
}


} // namespace fun_device_camera



namespace fun_gate {
void FunGateRegister__DeviceCameraTrait () {
    TraitCallbackManager::registerOnLoad("DeviceCamera", fun_device_camera::__onLoad, 1, OnTraitUpdateType::SHARED);
}
} // namespace fun_gate