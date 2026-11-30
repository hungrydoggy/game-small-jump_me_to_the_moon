#pragma once

#include <mutex>
#include <unordered_map>

#include <common/core/getset.h>
#include <common/core/log.h>
#include <common/ecs/array.h>
#include <common/ecs/pool.h>
#include <common/common_types.h>
#include <common/gpu_types.h>
#include <common/ecs_handles.h>

#ifndef NDEBUG
    #include <common/render/physics_debug_draw_options.h>
#endif  // #ifndef NDEBUG

#include "./core/func_map.h"
#include "./object.h"



namespace fun_gate {


using std::shared_ptr;
using std::unordered_map;

struct KeyEvent;
struct PointerEvent;
struct SceneDef;

class Camera;


class Scene : public Object {
public: // get/set
    GETTER(EcsWorldHandle, world)
    GETTER_NOCONST(ecs::RawPool*, hierarchy_component_pool)
    GETTER_NOCONST(ecs::RawPool*, transform_component_pool)
    GETTER_NOCONST(ecs::RawPool*, transform_matrix_component_pool)
    GETTER_NOCONST(ecs::RawPool*, color_component_pool)
    GETTER_NOCONST(ecs::RawPool*, view_component_pool)
    GETTER_CONST(ecs::StackArray<Object*>&, entity_object_mapper)
    GETTER(PhysicsWorldHandle, physics_world)
    GETTER(float, physics_scale)
    GETTER(PhysicsAllowedDOFsFlags, default_allowed_dofs)
    GETTER(Camera*, main_camera)
    GETTER_SETTER(bool, should_update_render_data)


public: // methods
    Scene ();
    virtual ~Scene ();

    bool load (SceneDef* scene_def);

    // return true when event is consumed
    bool onKeyInput (KeyEvent const* e) const;
    bool onPointerInput (PointerEvent const* e) const;

    void update (float delta_time, GpuPresentDataHandle present_data);

    void addOnUpdateFunc (EntityID entity, void* obj, EcsOnUpdateObjFunc on_update_func);

    Object* addNewObject ();

    inline Object* getObject (EntityID entity) const {

        auto entity_idx = entity - entity_;
        if (entity_idx >= entity_object_mapper_.count)
            return nullptr;

        return entity_object_mapper_[entity_idx];
    }

    inline Object* getObject_fast (EntityID entity) const {

        auto entity_idx = entity - entity_;
        return entity_object_mapper_[entity_idx];
    }

    inline Camera* getCamera (int idx) const { return cameras_[idx]; }

    virtual void onShutdownFast ();

    void onCameraLoad (Camera* camera);

    void enqueueBodyFrameEvents (Object** objects, uint32_t object_count);

    void pushAfterPhysicsJob (Job const& job);

    inline void pushActiveDirtyObject (Object* obj) {
        obj->is_active_dirty_ = true;
        active_dirty_objects_.push(obj);
    }

    void setTraitActive_force (EntityID entity, bool v, TraitTypeHash trait_type_hash);


private: // vars
    EcsWorldHandle world_;

    ecs::RawPool* hierarchy_component_pool_;
    ecs::RawPool* transform_component_pool_;
    ecs::RawPool* transform_matrix_component_pool_;
    ecs::RawPool* color_component_pool_;
    ecs::RawPool* view_component_pool_;

    GpuTaskRunnerHandle gpu_task_runner_;

    ecs::StackArray<Object*> entity_object_mapper_;
    ecs::StackArray<Object*> active_dirty_objects_;

    ecs::StackArray<Job> after_physics_job_queue_;
    std::mutex mtx_after_physics_job_queue_;

    PhysicsWorldHandle physics_world_;
    float physics_scale_;
    PhysicsAllowedDOFsFlags default_allowed_dofs_;
    uint8_t max_physics_steps_;

    ecs::Array<PhysicsBodyHandle> bodies_of_descendants_;
    ecs::FixedHashMap<uint64_t, bool          > body_frame_event_queue_check_map_;
    ecs::StackArray  <Object*                 > body_frame_event_queue_;
    ecs::StackArray  <PhysicsBodyTransformData> body_transform_data_arr_;
    uint16_t max_body_owner_depth_;

    vector<Camera*> cameras_;
    Camera* main_camera_;

    float accumulator_for_fixed_update_;

#ifndef NDEBUG
    bool physics_debug_draw_enabled_;
    PhysicsDebugDrawOptions physics_debug_draw_options_;
#endif  // #ifndef NDEBUG

    bool should_update_render_data_;
    bool is_on_physics_scope_;


private: // methods
    void _updatePhysics (float delta_time, uint8_t fixed_step_count);
    void _updateObjectActive ();
};


} // namespace fun_gate