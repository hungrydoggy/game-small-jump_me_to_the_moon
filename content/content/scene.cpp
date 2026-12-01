#include "./scene.h"

#include <algorithm>

#include <common/core/log.h>
#include <common/core/scope_guard.h>
#include <common/core/transform_util.h>
#include <common/component/color.h>
#include <common/component/hierarchy.h>
#include <common/component/transform.h>
#include <common/component/transform_matrix.h>
#include <common/component/view.h>
#include <common/event/pointer_event.h>
#include <common/op/ecs_array.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/op/ecs_growable_array.h>
#include <common/engine_api.h>
#include <cstdint>
#include <def/object/scene_def.h>
#include <def/view/view_def_header.h>
#include <var/var_convert.h>

#include "./core/trait_callback_manager.h"
#include "./physics/body.h"
#include "./trait/camera.h"
#include "./object_load_context.h"



namespace fun_gate {


using std::make_shared;

extern EngineAPI g_engine_api;
extern ComponentID g_hierarchy_component_id;
extern ComponentID g_transform_component_id;
extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;


Scene::Scene ()
:world_(nullptr)
,hierarchy_component_pool_(nullptr)
,color_component_pool_(nullptr)
,view_component_pool_(nullptr)
,gpu_task_runner_(nullptr)
,physics_world_(nullptr)
,main_camera_(nullptr)
,accumulator_for_fixed_update_(0.f)
,should_update_render_data_(true)
{
    scene_ = this;


#ifndef NDEBUG
    physics_debug_draw_enabled_ = true;
    physics_debug_draw_options_.draw_shapes          = true;
    physics_debug_draw_options_.draw_bounding_boxes  = false;
    physics_debug_draw_options_.draw_velocity        = false;
    physics_debug_draw_options_.draw_constraints     = true;
    physics_debug_draw_options_.color_by_sleep_state = true; // true: SleepColor, false: MotionTypeColor
#endif  // #ifndef NDEBUG
}


Scene::~Scene () {

    if (physics_world_ != nullptr) {
        g_engine_api.PhysicsWorld_destroyWorld(physics_world_);
        physics_world_ = nullptr;
    }

#ifndef NO_GRAPHICS
    if (gpu_task_runner_ != nullptr) {
        g_engine_api.GpuTaskRunner_destroyGpuTaskRunner(gpu_task_runner_);
        gpu_task_runner_ = nullptr;
    }
#endif  // #ifndef NO_GRAPHICS

    if (world_ != nullptr) {
        g_engine_api.World_releaseWorld(world_);
        world_ = nullptr;
    }
}


static void __fillVertDefsAndSort (
        ObjectLoadContext* ctx,
        SceneDef* scene_def
) {
    if (scene_def->runner.get() == nullptr)
        return;

    unordered_map<StringHash64, GpuTaskDef*> tasknamehash_graphictd_map;
    GpuTaskDef* default_td = nullptr;
    for (uint32_t ti=0; ti<scene_def->runner->task_items.len; ++ti) {
        auto& titm = scene_def->runner->task_items[ti];
        if (titm.task.graphics_config.get() != nullptr) {
            if (default_td == nullptr)
                default_td = &titm.task;

            tasknamehash_graphictd_map[hashString64(titm.name.ptr.get())] = &titm.task;
        }
    }
    if (default_td == nullptr)
        return;

    for (auto& vdinf : ctx->view_def_infos) {
        auto td = default_td;
        if (tasknamehash_graphictd_map.contains(vdinf.obj_def->graphics_task_name_hash))
            td = tasknamehash_graphictd_map.at(vdinf.obj_def->graphics_task_name_hash);

        vdinf.vertex_def = &td->graphics_config->vert_def;
    }

    std::sort(
            ctx->view_def_infos.begin(),
            ctx->view_def_infos.end(),
            [](ViewDefLoadInfo const& a, ViewDefLoadInfo const& b) {
                return a.vertex_def->vertex_bytes > b.vertex_def->vertex_bytes;
            }
    );
}


namespace {
struct BeforeBuildGpuTaskMemoryData_ {
    ObjectLoadContext* ctx;
};
}

static bool __computeVertIndxBytesOfViewDefs (GpuTaskMemoryBuildContext* ctx, void* user_data) {
    auto data = (BeforeBuildGpuTaskMemoryData_*)user_data;
    
    for (auto& vdinf : data->ctx->view_def_infos) {
        auto view_def   = vdinf.view_def;
        auto vertex_def = vdinf.vertex_def;


        // align total_vertex_bytes by bytes of vertex
        if (ctx->total_vertex_bytes > 0) {
            auto align = vertex_def->vertex_bytes;
            ctx->total_vertex_bytes = ((ctx->total_vertex_bytes - 1) / align + 1) * align;
        }


        // check already computed
        auto mesh_path_hash = hashString64(view_def->mesh_path.ptr.get());
        if (ctx->computed_mesh_path_hash_set.contains(mesh_path_hash))
            continue;


        // load mesh
        auto mesh = g_engine_api.Mesh_loadMesh(ctx->world, view_def->mesh_path.ptr.get());
        if (mesh == nullptr) {
            LOG_ERROR(
                "cannot load mesh --- path:%s",
                view_def->mesh_path.ptr.get()
            );
            return false;
        }
        ctx->computed_mesh_path_hash_set.insert(mesh_path_hash);


        // compute
        if (g_engine_api.Mesh_get_vertex_bytes(mesh) <= 0)
            continue;

        size_t vertex_count = g_engine_api.Mesh_get_vertex_count(mesh);
        ctx->total_vertex_bytes += vertex_def->vertex_bytes * vertex_count;
        ctx->total_index_bytes  += g_engine_api.Mesh_get_index_count(mesh) * sizeof(uint32_t);
    }

    return true;
}


static ecs::RawPool* __addSingleComponentPool (
        EcsWorldHandle world, uint32_t max_entities, ComponentID component_id, size_t component_size, bool activation_managed
) {
    
    auto stack_alloc = g_engine_api.World_getStackAllocator(world);
    ecs::RawPool pool;
    g_engine_api.Pool_createRawPool(
            &pool,
            stack_alloc,
            component_size,
            max_entities,
            max_entities
    );
    g_engine_api.World_addComponentPool(world, component_id, &pool, activation_managed);

    return g_engine_api.World_getComponentPool(world, component_id);
}


static void __addComponentPoolsByTraits(EcsWorldHandle world, ObjectDef const& def) {

    if (def.action_map.get() != nullptr)
        TraitCallbackManager::dispatchOnAddComponentPools(world, (TraitDefHeader*)def.action_map.get());

    for (uint32_t ti=0; ti<def.traits.len; ++ti) {
        auto trait_def = def.traits[ti].get();
        TraitCallbackManager::dispatchOnAddComponentPools(world, trait_def);
    }


    for (uint32_t ci=0; ci<def.children.len; ++ci) {
        auto& chl_def = def.children[ci];
        __addComponentPoolsByTraits(world, chl_def);
    }
}


static void __addAllComponentPools (
        ecs::RawPool*& hierarchy_pool,
        ecs::RawPool*& transform_pool,
        ecs::RawPool*& transform_matrix_pool,
        ecs::RawPool*& color_pool,
        ecs::RawPool*& view_pool,
        EcsWorldHandle world,
        ecs::StackAllocator* world_alloc,
        uint32_t max_entities,
        SceneDef* scene_def
) {

    /// add component pools
    hierarchy_pool =
            __addSingleComponentPool(world, max_entities, g_hierarchy_component_id, sizeof(HierarchyComponent), true);
    transform_pool =
            __addSingleComponentPool(world, max_entities, g_transform_component_id, sizeof(TransformComponent), true);
    transform_matrix_pool =
            __addSingleComponentPool(world, max_entities, g_transform_matrix_component_id, sizeof(TransformMatrixComponent), false);
    color_pool =
            __addSingleComponentPool(world, max_entities, g_color_component_id, sizeof(ColorComponent), true);
    view_pool =
            __addSingleComponentPool(world, max_entities, g_view_component_id, sizeof(ViewComponent), false);

    g_engine_api.HierarchyComponent_registerLinkedPool(hierarchy_pool, world_alloc, transform_pool       , true );
    g_engine_api.HierarchyComponent_registerLinkedPool(hierarchy_pool, world_alloc, transform_matrix_pool, false);
    g_engine_api.HierarchyComponent_registerLinkedPool(hierarchy_pool, world_alloc, color_pool           , true );


    // add component pools by traits    
    if (scene_def->action_map.get() != nullptr)
        TraitCallbackManager::dispatchOnAddComponentPools(world, (TraitDefHeader*)scene_def->action_map.get());

    for (uint32_t ci=0; ci<scene_def->children.len; ++ci) {
        auto& obj_def = scene_def->children[ci];
        __addComponentPoolsByTraits(world, obj_def);
    }
}


static uint32_t __countDescendants (ObjectDef* def) {
    uint32_t result = def->children.len;
    for (uint32_t ci=0; ci<def->children.len; ++ci)
        result += __countDescendants(&def->children[ci]);

    return result;
}


static uint32_t __countDescendantsHasBody (ObjectDef* def) {
    uint32_t result = 0;

    if (def->body.offset != 0)
        result += 1;

    for (uint32_t ci=0; ci<def->children.len; ++ci)
        result += __countDescendantsHasBody(&def->children[ci]);

    return result;
}


static uint32_t __countDescendantsShapeCount (ObjectDef* def) {
    uint32_t result = def->shapes.len;

    for (uint32_t ci=0; ci<def->children.len; ++ci)
        result += __countDescendantsShapeCount(&def->children[ci]);

    return result;
}


static void __countByTraitUpdateType (
        uint32_t& on_update_entity_size, std::set<uint64_t>& on_update_func_set, TraitDefHeader* trait
) {

    auto on_trait_update_type = TraitCallbackManager::getOnTraitUpdateType(trait->type_hash);
    switch (on_trait_update_type) {
        case OnTraitUpdateType::NONE:
            break;
        case OnTraitUpdateType::SHARED:
            on_update_entity_size += 1;
            on_update_func_set.insert(trait->type_hash);
            break;
        case OnTraitUpdateType::SEPARATED:
            on_update_entity_size += 1;
            on_update_func_set.insert((uint64_t)trait);
            break;
        case OnTraitUpdateType::SPECIFIC: {
            auto func_id = TraitCallbackManager::dispatchOnGetSpecificUpdateFuncId(trait);
            if (func_id != nullptr) {
                on_update_entity_size += 1;
                on_update_func_set.insert((uint64_t)func_id);
            }
            break;
        }
        default:
            LOG_ERROR("unhandled OnTraitUpdateType --- %u", on_trait_update_type);
            break;
    }
}


static uint32_t __countDescendantsHasOnUpdate (
        std::set<uint64_t>& on_update_func_set, ObjectDef* def
) {
    uint32_t result = 0;


    // obj
    if (def->on_update_func != nullptr) {
        result += 1;
        on_update_func_set.insert((uint64_t)def->on_update_func);
    }



    /// traits
    // gather traits
    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_alloc_scoped(frame_alloc);
    ecs::GrowableArray<TraitDefHeader*> all_traits;
    ecs::GrowableArrayOp::createGrowableArray(&all_traits, frame_alloc, 64);

    // from special traits
    if (def->fsm.get() != nullptr)
        *ecs::GrowableArrayOp::push(&all_traits) = (TraitDefHeader*)def->fsm.get();

    if (def->action_map.get() != nullptr)
        *ecs::GrowableArrayOp::push(&all_traits) = (TraitDefHeader*)def->action_map.get();

    if (def->body.get() != nullptr)
        *ecs::GrowableArrayOp::push(&all_traits) = (TraitDefHeader*)def->body.get();

    for (uint32_t si=0; si<def->shapes.len; ++si)
        *ecs::GrowableArrayOp::push(&all_traits) = (TraitDefHeader*)def->shapes[si].get();

    if (def->view.get() != nullptr)
        *ecs::GrowableArrayOp::push(&all_traits) = (TraitDefHeader*)def->view.get();

    // from traits
    for (uint32_t ti=0; ti<def->traits.len; ++ti)
        *ecs::GrowableArrayOp::push(&all_traits) = (TraitDefHeader*)def->traits[ti].get();


    for (uint32_t ti=0; ti<all_traits.count; ++ti) {
        auto trait = all_traits[ti];
        if (trait == nullptr)
            continue;

        __countByTraitUpdateType(result, on_update_func_set, trait);
    }



    // children
    for (uint32_t ci=0; ci<def->children.len; ++ci)
        result += __countDescendantsHasOnUpdate(on_update_func_set, &def->children[ci]);


    return result;
}


static uint32_t __countDescendantsHasOnFillRenderData (
        std::set<uint64_t>& func_set, ObjectDef* def
) {
    uint32_t result = 0;

    if (def->view.get() != nullptr) {
        result += 1;
        func_set.insert(
                (def->view->on_fill_render_data != nullptr)?
                    (uint64_t)def->view->on_fill_render_data: (uint64_t)def->view->view_type_hash
        );
    }

    for (uint32_t ci=0; ci<def->children.len; ++ci)
        result += __countDescendantsHasOnFillRenderData(func_set, &def->children[ci]);

    return result;
}


static void __computeAllComputedValues (
        uint32_t& max_entities,
        uint32_t& max_bodies,
        uint32_t& max_shapes,
        uint32_t& on_update_func_size,
        uint32_t& on_update_entity_size,
        uint32_t& on_fill_render_data_func_size,
        uint32_t& on_fill_render_data_entity_size,
        SceneDef* def
) {

    // max_entities
    max_entities = 1;
    max_entities += def->children.len;
    for (uint32_t ci=0; ci<def->children.len; ++ci)
        max_entities += __countDescendants(&def->children[ci]);


    // max_bodies
    max_bodies = 0;
    for (uint32_t ci=0; ci<def->children.len; ++ci)
        max_bodies += __countDescendantsHasBody(&def->children[ci]);


    // max_shapes
    max_shapes = 0;
    for (uint32_t ci=0; ci<def->children.len; ++ci)
        max_shapes += __countDescendantsShapeCount(&def->children[ci]);


    // on_update
    on_update_func_size   = 0;
    on_update_entity_size = 0;
    if (def->on_update_func != nullptr) {
        on_update_func_size   = 1;
        on_update_entity_size = 1;
    }

    std::set<uint64_t> on_update_func_set;
    if (def->fsm.get() != nullptr)
        __countByTraitUpdateType(on_update_entity_size, on_update_func_set, (TraitDefHeader*)def->fsm.get());
    if (def->action_map.get() != nullptr)
        __countByTraitUpdateType(on_update_entity_size, on_update_func_set, (TraitDefHeader*)def->action_map.get());

    for (uint32_t ci=0; ci<def->children.len; ++ci)
        on_update_entity_size += __countDescendantsHasOnUpdate(on_update_func_set, &def->children[ci]);

    on_update_func_size += on_update_func_set.size();


    // on_fill_render_data
    on_fill_render_data_func_size   = 0;
    on_fill_render_data_entity_size = 0;

    std::set<uint64_t> on_fill_render_data_func_set;
    for (uint32_t ci=0; ci<def->children.len; ++ci)
        on_fill_render_data_entity_size += __countDescendantsHasOnFillRenderData(on_fill_render_data_func_set, &def->children[ci]);

    on_fill_render_data_func_size += on_fill_render_data_func_set.size();
}


static void __addComponentsOfSelf (EcsWorldHandle world, EntityID entity, SceneDef* scene_def) {

    HierarchyComponent hierarchy{};
    g_engine_api.World_addComponent(
            world,
            entity,
            g_hierarchy_component_id,
            &hierarchy,
            true
    );

    TransformComponent transform{
        { scene_def->position[0], scene_def->position[1], scene_def->position[2] },
        { scene_def->rotation[3], scene_def->rotation[0], scene_def->rotation[1], scene_def->rotation[2] },
        { scene_def->scale[0], scene_def->scale[1], scene_def->scale[2] },
    };
    g_engine_api.World_addComponent(
            world,
            entity,
            g_transform_component_id,
            &transform,
            true
    );

    glm::mat4 trns_mat(1.f);
    trns_mat  = glm::translate(trns_mat, transform.position);
    trns_mat *= glm::mat4_cast(glm::normalize(transform.rotation));
    trns_mat  = glm::scale(trns_mat, transform.scale);
    TransformMatrixComponent transform_matrix{ trns_mat };
    g_engine_api.World_addComponent(
            world,
            entity,
            g_transform_matrix_component_id,
            &transform_matrix,
            true
    );

    ColorComponent color{
        { scene_def->color[0], scene_def->color[1], scene_def->color[2], scene_def->color[3] },
    };
    g_engine_api.World_addComponent(
            world,
            entity,
            g_color_component_id,
            &color,
            true
    );
}


bool Scene::load (SceneDef* scene_def) {
    if (world_ != nullptr) {
        LOG_ERROR("scene is already loaded.");
        return false;
    }


    uint32_t max_entities;
    uint32_t max_bodies;
    uint32_t max_shapes;
    uint32_t on_update_func_size;
    uint32_t on_update_entity_size;
    uint32_t on_fill_render_data_func_size;
    uint32_t on_fill_render_data_entity_size;
    __computeAllComputedValues(
            max_entities,
            max_bodies,
            max_shapes,
            on_update_func_size,
            on_update_entity_size,
            on_fill_render_data_func_size,
            on_fill_render_data_entity_size,
            scene_def
    );


    // create world
    world_ = g_engine_api.World_createWorld(
            scene_def->stack_allocator_size_mb * 1024 * 1024,
            max_entities,
            max_shapes,
            scene_def->max_resources,
            on_update_func_size,
            on_update_entity_size,
            on_fill_render_data_func_size,
            on_fill_render_data_entity_size,
            scene_def->max_before_build_gpu_task_memory_funcs,
            scene_def->max_before_build_gpu_task_funcs,
            this
    );
    auto world_alloc = g_engine_api.World_getStackAllocator(world_);

    ScopeGuard scene_var_world_scoped(
            [](void* ud) {
                SceneVarAllocator::cur_world = (EcsWorldHandle)ud;
            },
            SceneVarAllocator::cur_world
    );
    SceneVarAllocator::cur_world = world_;


    __addAllComponentPools(
            hierarchy_component_pool_,
            transform_component_pool_,
            transform_matrix_component_pool_,
            color_component_pool_,
            view_component_pool_,
            world_,
            world_alloc,
            max_entities,
            scene_def
    );


    entity_ = g_engine_api.World_createEntity(world_);
    __addComponentsOfSelf(world_, entity_, scene_def);


    ecs::ArrayOp::createStackArray(&entity_object_mapper_, world_alloc, max_entities);
    entity_object_mapper_.push(this);

    ecs::ArrayOp::createStackArray(&active_dirty_objects_, world_alloc, max_entities);

    ecs::ArrayOp::createStackArray(&after_physics_job_queue_, world_alloc, scene_def->after_physics_job_queue_size);


    // physics world
    auto& physics_def = scene_def->physics;
    physics_scale_        = physics_def.physics_scale;
    default_allowed_dofs_ = physics_def.default_allowed_dofs;
    max_physics_steps_    = physics_def.max_steps;

    if (max_bodies > 0) {
        physics_world_ =
                g_engine_api.PhysicsWorld_createWorld(
                    world_alloc,
                    max_bodies,
                    max_bodies * 8,
                    max_bodies * 4,
                    physics_def.max_collision_events,
                    physics_def.max_collision_contact_points,
                    physics_def.min_velocity_for_restitution
                );

        g_engine_api.PhysicsWorld_setGravity(physics_world_, scene_def->physics.gravity);
    }


    // load lightweight attributes
    name_ = (scene_def->name.len > 0)? scene_def->name.ptr.get() : "Scene";
    on_pointer_pressed_func_  = scene_def->on_pointer_pressed_func;
    on_pointer_released_func_ = scene_def->on_pointer_released_func;
    on_pointer_move_func_     = scene_def->on_pointer_move_func;
    on_pointer_wheel_func_    = scene_def->on_pointer_wheel_func;
    is_tree_root_ = true;


    // load data_map
    for (uint32_t di=0; di<scene_def->data_map_kv_pairs.len; ++di) {
        auto& pair = scene_def->data_map_kv_pairs[di];
        data_map_.set(hashString64(pair.key.ptr.get()), var::convertVar<SceneVar>(pair.value));
    }


    // load func_map
    for (uint32_t fi=0; fi<scene_def->func_map_kv_pairs.len; ++fi) {
        auto& pair = scene_def->func_map_kv_pairs[fi];
        func_map_.setFunc(hashString64(pair.key.ptr.get()), CodeCallInfo(pair.value.path_hash, pair.value.index));
    }

    if (scene_def->on_update_func != nullptr)
        addOnUpdateFunc(entity_, this, (EcsOnUpdateObjFunc)scene_def->on_update_func);


    // load traits
    constexpr uint16_t kSpecialTraitCnt = 2;
    TraitDefHeader* special_traits[kSpecialTraitCnt]{
            (TraitDefHeader*)scene_def->fsm.get(), (TraitDefHeader*)scene_def->action_map.get()
    };
    ObjectLoadContext obj_load_ctx;
    ecs::FixedHashMapOp::create(&trait_map_, world_alloc, kSpecialTraitCnt);
    for (uint16_t ti=0; ti<kSpecialTraitCnt; ++ti) {
        auto trait_def = special_traits[ti];
        if (trait_def == nullptr)
            continue;

        auto trait = TraitCallbackManager::dispatchOnLoad(&obj_load_ctx, this, nullptr, trait_def);
        if (trait == nullptr) {
            LOG_ERROR("cannot load fsm --- %s", makeObjPath().c_str());
            return false;
        }

        switch (trait_def->type_hash) {
            case hashString64("FiniteStateMachine"):
                fsm_ = (FiniteStateMachine*)trait;
                break;
            default:
                break;
        }
        trait_map_.insert(trait_def->type_hash, trait);
    }


    // load children objects
    for (uint32_t ci=0; ci<scene_def->children.len; ++ci) {
        auto& chl_def = scene_def->children[ci];

        // add
        auto obj = addNewObject();

        // load
        auto loaded_ok = obj->load(&obj_load_ctx, this, &chl_def);
        if (loaded_ok == false) {
            g_engine_api.World_releaseWorld(world_);
            return false;
        }
    }


    // after children load for traits
    for (uint16_t ti=0; ti<kSpecialTraitCnt; ++ti) {
        auto trait_def = special_traits[ti];
        if (trait_def == nullptr)
            continue;

        auto is_ok = TraitCallbackManager::dispatchOnAfterChildrenObjsLoad(&obj_load_ctx, this, nullptr, trait_def);
        if (is_ok == false) {
            LOG_ERROR("failed on_after_children_load() of fsm --- %s", makeObjPath().c_str());
            return false;
        }
    }



    /// init descendants_has_body and body_frame_event_queue_
    // count descendants_has_body as capacity temporarily
    for (uint32_t ei=0; ei<entity_object_mapper_.count; ++ei) {
        auto obj = entity_object_mapper_[ei];
        if (obj->body() == nullptr || obj->body()->handle().isValid() == false)
            continue;

        auto o = obj;
        while (o != nullptr) {
            o->descendants_has_body_.capacity += 1;  // count Temporarily
            o = o->getParent();
        }
    }

    // alloc descendants_has_body and fill
    max_body_owner_depth_ = 0;
    uint32_t obj_count_whose_descendants_has_body = 0;
    for (uint32_t ei=0; ei<entity_object_mapper_.count; ++ei) {
        auto obj = entity_object_mapper_[ei];
        if (obj->descendants_has_body_.capacity > 0) {
            ecs::ArrayOp::createStackArray(&obj->descendants_has_body_, world_alloc, obj->descendants_has_body_.capacity);
            obj_count_whose_descendants_has_body += 1;
        }

        if (obj->body() == nullptr || obj->body()->handle().isValid() == false)
            continue;

        uint16_t depth = 0;
        auto o = obj;
        while (o != nullptr) {
            depth += 1;
            o->descendants_has_body_.push(obj);
            o = o->getParent();
        }
        max_body_owner_depth_ = math::max(max_body_owner_depth_, depth);
    }

    if (obj_count_whose_descendants_has_body > 0) {
        ecs::FixedHashMapOp::create   (&body_frame_event_queue_check_map_, world_alloc, obj_count_whose_descendants_has_body);
        ecs::ArrayOp::createStackArray(&body_frame_event_queue_          , world_alloc, obj_count_whose_descendants_has_body);
        ecs::ArrayOp::createStackArray(&body_transform_data_arr_         , world_alloc, obj_count_whose_descendants_has_body);
    }

    ecs::ArrayOp::createArray(&bodies_of_descendants_, world_alloc, descendants_has_body_.count);
    for (uint32_t i=0; i<descendants_has_body_.count; ++i)
        bodies_of_descendants_[i] = descendants_has_body_[i]->body_->handle();



    /// about runner & view
#ifndef NO_GRAPHICS
    if (scene_def->runner.get() == nullptr)
        return true;


    // register func: compute vertex & index bytes
    __fillVertDefsAndSort(&obj_load_ctx, scene_def);

    auto before_build_gpu_task_mem_data =
            BeforeBuildGpuTaskMemoryData_{
                &obj_load_ctx,
            };
    g_engine_api.World_addBeforeBuildGpuTaskMemoryFunc(
            world_,
            __computeVertIndxBytesOfViewDefs,
            &before_build_gpu_task_mem_data
    );


    // register func: build views
    g_engine_api.World_addBeforeBuildGpuTaskFunc(
            world_,
            [](GpuTaskRunnerHandle runner, void* user_data) {
                auto ctx = (ObjectLoadContext*)user_data;

                for (auto& vdinf : ctx->view_def_infos) {
                    auto built_ok = vdinf.add_view_component_func(runner, &vdinf);
                    if (built_ok == false)
                        return false;
                }

                return true;
            },
            &obj_load_ctx
    );


    // create gpu task runner
    gpu_task_runner_ =
            g_engine_api.GpuTaskRunner_createGpuTaskRunner(
                world_, scene_def->runner.get(), scene_def->max_desc_values
            );
#endif  // #ifndef NO_GRAPHICS



    /// call on_post_load
    for (uint32_t ci=0; ci<scene_def->children.len; ++ci) {
        auto chl_def = &scene_def->children[ci];
        auto chl = obj_load_ctx.def_obj_map.at(chl_def);
        chl->_load_onPostLoad(&obj_load_ctx, chl_def);
    }

    // on_post_load for traits
    for (uint16_t ti=0; ti<kSpecialTraitCnt; ++ti) {
        auto trait_def = special_traits[ti];
        if (trait_def == nullptr)
            continue;

        auto is_ok = TraitCallbackManager::dispatchOnPostLoad(&obj_load_ctx, this, nullptr, trait_def);
        if (is_ok == false) {
            LOG_ERROR("failed on_post_load() of trait[%u] --- %s", ti, makeObjPath().c_str());
            return false;
        }
    }

    if (scene_def->on_post_load_func != nullptr)
        scene_def->on_post_load_func(this);

    return true;
}


bool Scene::onKeyInput (KeyEvent const* e) const {
    return true;
}


static bool __pickAndProcessPointerInput (Scene* scene, float max_distance, PointerEvent const* e) {
    auto camera = scene->main_camera();

    float org[3], dir[3];
    {
        glm::vec3 ray_org, ray_dir;
        camera->makePickingRay(ray_org, ray_dir, {e->x, e->y});
        org[0] = ray_org.x * scene->physics_scale();
        org[1] = ray_org.y * scene->physics_scale();
        org[2] = ray_org.z * scene->physics_scale();
        dir[0] = ray_dir.x;
        dir[1] = ray_dir.y;
        dir[2] = ray_dir.z;
    }


    auto picked_entity =
            g_engine_api.PhysicsWorld_pickEntity(
                scene->physics_world(),
                org,
                dir,
                max_distance,
                0xffffffff,
                (PhysicsBodyUserOptionFlags)PhysicsBodyUserOption::PICKABLE
            );
    if (picked_entity == kInvalidEntity)
        return false;

    auto picked_obj = scene->getObject(picked_entity);
    if (picked_obj == nullptr)
        return false;

    switch (e->type) {
        case PointerEventType::PRESSED:
            if (picked_obj->on_pointer_pressed_func() != nullptr) {
                picked_obj->on_pointer_pressed_func()(picked_obj, (PointerEvent*)e);
                return true;
            }
            break;
        case PointerEventType::RELEASED:
            if (picked_obj->on_pointer_released_func() != nullptr) {
                picked_obj->on_pointer_released_func()(picked_obj, (PointerEvent*)e);
                return true;
            }
            break;
        case PointerEventType::MOVE:
            if (picked_obj->on_pointer_move_func() != nullptr) {
                picked_obj->on_pointer_move_func()(picked_obj, (PointerEvent*)e);
                return true;
            }
            break;
        case PointerEventType::WHEEL:
            if (picked_obj->on_pointer_wheel_func() != nullptr) {
                picked_obj->on_pointer_wheel_func()(picked_obj, (PointerEvent*)e);
                return true;
            }
            break;
    }

    return false;
}


bool Scene::onPointerInput (PointerEvent const* e) const {
    if (main_camera_ != nullptr && physics_world_ != nullptr) {
        float max_distance = main_camera_->far_distance();
        auto consumed = __pickAndProcessPointerInput((Scene*)this, max_distance, e);
        if (consumed == true)
            return true;
    }


    switch (e->type) {
        case PointerEventType::PRESSED:
            if (on_pointer_pressed_func_ != nullptr) {
                on_pointer_pressed_func_((Object*)this, (PointerEvent*)e);
                return true;
            }
            break;
        case PointerEventType::RELEASED:
            if (on_pointer_released_func_ != nullptr) {
                on_pointer_released_func_((Object*)this, (PointerEvent*)e);
                return true;
            }
            break;
        case PointerEventType::MOVE:
            if (on_pointer_move_func_ != nullptr) {
                on_pointer_move_func_((Object*)this, (PointerEvent*)e);
                return true;
            }
            break;
        case PointerEventType::WHEEL:
            if (on_pointer_wheel_func_ != nullptr) {
                on_pointer_wheel_func_((Object*)this, (PointerEvent*)e);
                return true;
            }
            break;
    }


    return false;
}


static void _processContactEvents (Scene* scene, PhysicsWorldHandle physics_world) {
    
    PhysicsCollisionEvent* collision_events;
    uint32_t collision_event_count;
    PhysicsContactPoint* contact_points;
    uint32_t contact_point_count;
    g_engine_api.PhysicsWorld_getContactEvents(
            &collision_events,
            &collision_event_count,
            &contact_points,
            &contact_point_count,
            physics_world
    );


    for (uint32_t ei=0; ei<collision_event_count; ++ei) {
        auto& e = collision_events[ei];
        auto self     = scene->getObject(e.self    );
        auto opposite = scene->getObject(e.opposite);
        self->onBodyContact(opposite, &e, contact_points);
    }


    g_engine_api.PhysicsWorld_clearContactEvents(physics_world);
}


void Scene::update (float delta_time, GpuPresentDataHandle present_data) {

    // init
    should_update_render_data_ = false;
    is_on_physics_scope_ = true;


    // on update functions
    g_engine_api.World_runOnUpdateFuncs(world_, delta_time);


    // compute for fixed_update
    accumulator_for_fixed_update_ += delta_time;
    auto spf = 1.f / (float)g_engine_api.App_get_fps();
    uint8_t fixed_step_count = 0;
    if (accumulator_for_fixed_update_ > spf) {
        fixed_step_count = (uint8_t)(accumulator_for_fixed_update_ / spf);
        accumulator_for_fixed_update_ -= fixed_step_count * spf;
    }
    fixed_step_count = math::min(fixed_step_count, max_physics_steps_);
    auto fixed_delta_time = fixed_step_count * spf;


    // physics simulation
    if (physics_world_) {
        if (fixed_step_count > 0)
            _updatePhysics(fixed_delta_time, fixed_step_count);

        body_frame_event_queue_check_map_.clear();
        body_frame_event_queue_ .popAll();
        body_transform_data_arr_.popAll();


        // process contact events
        _processContactEvents(this, physics_world_);

        _updateObjectActive();
    }


    // 4. 애니메이션 및 게임플레이 후처리
    // 물리가 끝난 후 파티클 스폰 등을 수행합니다.
    //AnimationOp::Run(deltaTime);


    // after physics jobs
    is_on_physics_scope_ = false;
    {
        std::scoped_lock afjq_lock(mtx_after_physics_job_queue_);
        for (uint32_t ai=0; ai<after_physics_job_queue_.count; ++ai) {
            auto& job = after_physics_job_queue_[ai];
            job.job_func(job.user_data);
        }
        after_physics_job_queue_.popAll();

        _updateObjectActive();
    }


    /// Transform Matrix 계산
    // sort hierarchy components
    if (hierarchy_component_pool_->is_dirty == true) {
        g_engine_api.HierarchyComponent_sortHierarchy(hierarchy_component_pool_);
        transform_component_pool_->is_dirty = true;
        color_component_pool_    ->is_dirty = true;
        should_update_render_data_ = true;
    }

    // compute transform matrix
    if (transform_component_pool_->is_dirty == true) {
        g_engine_api.TransformComponent_computeTrasnformMatrix(
                transform_matrix_component_pool_, hierarchy_component_pool_, transform_component_pool_, 0, 0
        );
        transform_component_pool_->is_dirty = false;
        should_update_render_data_ = true;
    }

    // compute color matrix
    if (color_component_pool_->is_dirty == true) {
        g_engine_api.ColorComponent_computeColor(hierarchy_component_pool_, color_component_pool_);
        color_component_pool_->is_dirty = false;
        should_update_render_data_ = true;
    }



    /// render
#ifndef NO_GRAPHICS
    if (gpu_task_runner_ == nullptr || present_data == nullptr)
        return;

    ecs::ScopedMarker frame_alloc_scoped(g_engine_api.get_FrameAllocator());

#ifndef NDEBUG
    if (physics_world_ != nullptr && physics_debug_draw_enabled_) {
        auto pos = glm::vec3(main_camera_->owner()->transform_matrix()[3]);
        float float_pos[3] {pos.x, pos.y, pos.z};
        g_engine_api.PhysicsWorld_collectDebugLines(
                physics_world_,
                physics_scale_,
                g_engine_api.get_FrameAllocator(),
                float_pos,
                &physics_debug_draw_options_
        );
    }
#endif  // #ifndef NDEBUG

    auto binder = g_engine_api.Gpu_createBinder(g_engine_api.get_FrameAllocator(), present_data);
    g_engine_api.GpuTaskRunner_run(gpu_task_runner_, binder);
#endif  // #ifndef NO_GRAPHICS
}


void Scene::addOnUpdateFunc (EntityID entity, void* obj, EcsOnUpdateObjFunc on_update_func) {
    g_engine_api.World_addOnUpdateFunc(world_, entity, obj, on_update_func);
}


Object* Scene::addNewObject () {
    if (entity_object_mapper_.isFull()) {
        LOG_ERROR("cannot add new object more.");
        return nullptr;
    }

    auto obj =
            new
                (g_engine_api.World_pushStackAllocator(world_, sizeof(Object)))
                Object();
    entity_object_mapper_.push(obj);
    return obj;
}


void Scene::onShutdownFast () {
    world_ = nullptr;
    gpu_task_runner_ = nullptr;
    physics_world_ = nullptr;
}


void Scene::onCameraLoad (Camera* camera) {
    cameras_.push_back(camera);

    if (main_camera_ == nullptr)
        main_camera_ = camera;
}


void Scene::enqueueBodyFrameEvents (Object** objects, uint32_t object_count) {
    ecs::ScopedMarker frame_scoped(g_engine_api.get_FrameAllocator());

    ecs::StackArray<Object*> obj_parent_stack;
    ecs::ArrayOp::createStackArray(&obj_parent_stack, g_engine_api.get_FrameAllocator(), max_body_owner_depth_);

    for (uint32_t oi=0; oi<object_count; ++oi) {
        auto obj = objects[oi];

        obj_parent_stack.popAll();
        {
            auto o = obj;
            while (o != nullptr) {
                obj_parent_stack.push(o);
                o = o->getParent();
            }
        }

        for (uint32_t opsi=0; opsi<obj_parent_stack.count; ++opsi) {
            auto opsi_obj = obj_parent_stack[(obj_parent_stack.count - 1) - opsi];

            auto already_pushed = body_frame_event_queue_check_map_.find((uint64_t)opsi_obj) != nullptr;
            if (already_pushed == true)
                continue;

            body_frame_event_queue_check_map_.insert((uint64_t)opsi_obj, true);
            body_frame_event_queue_.push(opsi_obj);
        }
    }
}


void Scene::pushAfterPhysicsJob (Job const& job) {
    if (is_on_physics_scope_ == false)
        return job.job_func(job.user_data);

    std::unique_lock<std::mutex> afjq_lock(mtx_after_physics_job_queue_, std::defer_lock);

    if (g_engine_api.get_thread_id() != 0)
        afjq_lock.lock();

    after_physics_job_queue_.push(job);
}


namespace {
    struct OnTraitSetActiveUserData_ {
        bool v;
    };
}


void Scene::setTraitActive_force (EntityID entity, bool v, TraitTypeHash trait_type_hash) {

    auto obj = getObject_fast(entity);
    if (obj->is_active() == false)
        return;

    auto trait_pp = obj->trait_map_.find(trait_type_hash);
    if (trait_pp == nullptr)
        return;

    TraitCallbackManager::dispatchOnTraitSetActive(*trait_pp, v);

}


void Scene::_updatePhysics (float delta_time, uint8_t fixed_step_count) {

    // push
    for (uint32_t bi=0; bi<body_frame_event_queue_.count; ++bi) {
        auto obj = body_frame_event_queue_[bi];
        if (obj->is_active() == false)
            continue;

        glm::mat4 mat;
        g_engine_api.TransformComponent_computeSingleTrasnformMatrix(
                &mat,
                transform_matrix_component_pool_,
                hierarchy_component_pool_,
                transform_component_pool_,
                obj->entity()
        );

        auto body_trait = obj->body();
        if (body_trait != nullptr && body_trait->handle().isValid() == true) {
            float pos[3], rot[4], scl[3];
            transform_util::decomposeTransformMatrix(pos, rot, scl, obj->transform_matrix());
            body_frame_event_queue_[body_transform_data_arr_.count] = obj;  // recycling
            body_transform_data_arr_.push({
                    body_trait->handle(),
                    { pos[0] * physics_scale_, pos[1] * physics_scale_, pos[2] * physics_scale_ },
                    { rot[0], rot[1], rot[2], rot[3] },
            });
        }
    }
    g_engine_api.PhysicsWorld_pushToWorld(physics_world_, body_transform_data_arr_.ptr, body_transform_data_arr_.count);


    // update
    g_engine_api.PhysicsWorld_updateWorld(physics_world_, delta_time, fixed_step_count);


    // pull
    g_engine_api.PhysicsWorld_pullFromWorld(
            physics_world_,
            1.f / physics_scale_,
            bodies_of_descendants_.ptr,
            bodies_of_descendants_.len,
            hierarchy_component_pool_,
            transform_component_pool_,
            transform_matrix_component_pool_
    );
}


inline static void __setObjActive (EcsWorldHandle world, Object* obj, bool v) {

    g_engine_api.World_setEntityActive(world, obj->entity(), v);

    OnTraitSetActiveUserData_ ud{ v };
    obj->trait_map().forEach(
            [](uint32_t idx, TraitTypeHash key, Trait* value, OnTraitSetActiveUserData_* ud) {
                TraitCallbackManager::dispatchOnTraitSetActive(value, ud->v);
                return true;
            },
            &ud
    );

    obj->is_active_dirty(false);
}


static void __inactivateObjectRecursively (EcsWorldHandle world, Object* obj) {

    __setObjActive(world, obj, false);

    for (auto chl=obj->getFirstChild(); chl; chl=chl->getNextSibling())
        __inactivateObjectRecursively(world, chl);
}


void Scene::_updateObjectActive () {

    if (active_dirty_objects_.count <= 0)
        return;

    for (uint32_t ai=0; ai<active_dirty_objects_.count; ++ai) {
        auto obj = active_dirty_objects_[ai];
        if (obj->is_active_dirty_ == false)
            continue;

        if (obj->is_active_self_ == false) {
            __inactivateObjectRecursively(world_, obj);
            continue;
        }

        __setObjActive(world_, obj, true);
    }

    active_dirty_objects_.popAll();
}


} // namespace scene