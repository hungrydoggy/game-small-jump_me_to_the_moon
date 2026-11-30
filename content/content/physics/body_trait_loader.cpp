#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/assert.h>
#include <common/core/transform_util.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/op/ecs_growable_array.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/object/object_def.h>
#include <def/physics/body_def.h>

#include "../core/trait_callback_manager.h"
#include "../object.h"
#include "../scene.h"
#include "./body.h"
#include "./shape.h"



namespace fun_gate {


struct ObjectDef;
struct ObjectLoadContext;

extern EngineAPI g_engine_api;


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {

    {
        auto o = obj->getParent();
        while (o != nullptr) {
            if (o->body() != nullptr) {
                LOG_ERROR("If an ancestor has a body, its descendants cannot have a body. --- %s", obj->makeObjPath().c_str());
                return nullptr;
            }
            o = o->getParent();
        }
    }

    auto body_trait =
            new
                (g_engine_api.World_pushStackAllocator(obj->scene()->world(), sizeof(PhysicsBodyTrait)))
                PhysicsBodyTrait(trait_def->type_hash);
    body_trait->owner(obj);

    return body_trait;
}


static uint32_t __findDescendantsHasShapeDefs (
        ecs::GrowableArray<Object*>& objs_has_shape_def,
        ecs::GrowableArray<ObjectDef*>& obj_defs_has_shape_def,
        Object* obj,
        ObjectDef* obj_def,
        bool ignore_body
) {

    if (ignore_body == false && obj->body() != nullptr)
        return 0;

    if (obj->shapes().len > 0) {
        *ecs::GrowableArrayOp::push(&objs_has_shape_def    ) = obj;
        *ecs::GrowableArrayOp::push(&obj_defs_has_shape_def) = obj_def;
    }


    /// find in children
    // make children
    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_scoped(frame_alloc);
    ecs::GrowableArray<Object*> children;
    ecs::GrowableArrayOp::createGrowableArray(&children, frame_alloc, 16);
    for (auto child=obj->getFirstChild(); child; child=child->getNextSibling())
        *ecs::GrowableArrayOp::push(&children) = child;

    // find
    uint32_t shape_def_count = obj->shapes().len;
    for (size_t ci=0; ci<children.count; ++ci) {
        auto child = children[(children.count - 1) - ci];
        shape_def_count +=
                __findDescendantsHasShapeDefs(
                    objs_has_shape_def, obj_defs_has_shape_def, child, &obj_def->children[ci], false
                );
    }

    return shape_def_count;
}


static void __reviseShapeDef (PhysicsShapeDefHeader* def, glm::mat4 const& transform_mat) {

    // compute mat
    glm::mat4 mat(1.f);
    if (def->isTransformDefault() == false) {
        mat = glm::translate(mat, glm::vec3(def->position[0], def->position[1],def->position[2]));
        mat *= glm::mat4_cast(glm::normalize(glm::quat(def->rotation[3], def->rotation[0], def->rotation[1], def->rotation[2])));
        mat = glm::scale(mat, glm::vec3(def->scale[0], def->scale[1], def->scale[2]));
    }
    mat = transform_mat * mat;

    transform_util::decomposeTransformMatrix(def->position, def->rotation, def->scale, mat);
}


static bool __createShapes (
        ecs::Array<PhysicsShapeHandle>& out_shapes,
        ecs::Array<PhysicsShapeDefHeader*>& out_shape_defs,
        Object* root,
        ecs::GrowableArray<Object*> const& objs_has_shape_def,
        ecs::GrowableArray<ObjectDef*> const& obj_defs_has_shape_def
) {

    auto scene = root->scene();
    auto world = scene->world();

    auto inv_root_trns_mat = glm::inverse(root->transform_matrix());

    uint32_t out_shape_idx = 0;
    for (uint32_t oi=0; oi<objs_has_shape_def.count; ++oi) {
        auto obj     = objs_has_shape_def    [oi];
        auto obj_def = obj_defs_has_shape_def[oi];

        auto transform_mat = (obj == root) ? glm::mat4(1.f) : inv_root_trns_mat * obj->transform_matrix();

        auto& obj_shapes = obj->shapes();
        for (uint32_t si=0; si<obj_shapes.len; ++si) {

            auto shape_def = obj_def->shapes[si].get();
            __reviseShapeDef(shape_def, transform_mat);
            auto shape = g_engine_api.World_loadShapeWithPool(world, shape_def, scene->physics_scale());
            if (shape == nullptr) {
                LOG_ERROR("cannot load shape[%u] --- %s", si, obj->makeObjPath().c_str());
                return false;
            }

            obj_shapes[si]->shape(shape);
            out_shapes    [out_shape_idx] = shape;
            out_shape_defs[out_shape_idx] = shape_def;
            out_shape_idx += 1;
        }
    }

    return true;
}


static PhysicsShapeHandle __tryWrapInCompoundShape (
        PhysicsBodyDef* body_def,
        ecs::Array<PhysicsShapeHandle> const& shapes,
        ecs::Array<PhysicsShapeDefHeader*> const& shape_defs,
        float physics_scale
) {
    if (shapes.len == 1) {
        auto shp     = shapes    [0];
        auto shp_def = shape_defs[0];
        if (shp_def->isTransformDefault() == true)
            return shp;

        return g_engine_api.PhysicsShape_wrapInRotatedTranslatedShape(shp, shp_def, physics_scale);
    }


    return g_engine_api.PhysicsShape_createStaticCompoundShape(shapes.ptr, shape_defs.ptr, shapes.len, physics_scale);
}


static bool __onAfterChildrenObjsLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    
    auto def = (PhysicsBodyDef*)trait_def;
    auto scene = obj->scene();

    // revise def
    if (def->allowed_dofs == 0)
        def->allowed_dofs = scene->default_allowed_dofs();

    if (obj->on_body_contact_func() != nullptr)
        def->options |= (PhysicsBodyUserOptionFlags)PhysicsBodyUserOption::WANTS_CONTACT;

    auto has_pointer_callbacks = obj->on_pointer_pressed_func() != nullptr || obj->on_pointer_released_func() != nullptr || obj->on_pointer_move_func() != nullptr || obj->on_pointer_wheel_func() != nullptr;
    if (has_pointer_callbacks)
        def->options |= (PhysicsBodyUserOptionFlags)PhysicsBodyUserOption::PICKABLE;


    // find shape_defs of descendants
    ecs::ScopedMarker frame_alloc_scoped(g_engine_api.get_FrameAllocator());
    ecs::GrowableArray<Object*> objs_has_shape_def;
    ecs::GrowableArray<ObjectDef*> obj_defs_has_shape_def;
    ecs::GrowableArrayOp::createGrowableArray(&objs_has_shape_def    , g_engine_api.get_FrameAllocator(), 32);
    ecs::GrowableArrayOp::createGrowableArray(&obj_defs_has_shape_def, g_engine_api.get_FrameAllocator(), 32);
    uint32_t shape_def_count = __findDescendantsHasShapeDefs(objs_has_shape_def, obj_defs_has_shape_def, obj, obj_def, true);
    if (objs_has_shape_def.count <= 0)
        return true;


    // create shapes
    ecs::Array<PhysicsShapeHandle> shapes;
    ecs::Array<PhysicsShapeDefHeader*> shape_defs;
    ecs::ArrayOp::createArray(&shapes    , g_engine_api.get_FrameAllocator(), shape_def_count);
    ecs::ArrayOp::createArray(&shape_defs, g_engine_api.get_FrameAllocator(), shape_def_count);
    auto are_shapes_created = __createShapes(shapes, shape_defs, obj, objs_has_shape_def, obj_defs_has_shape_def);
    if (are_shapes_created == false)
        return false;


    // create final shape
    auto phy_scl = scene->physics_scale();
    auto final_shape = __tryWrapInCompoundShape(def, shapes, shape_defs, phy_scl);
    if (final_shape == nullptr)
        return false;

    if (def->isCenterOfMassValid() == true) {
        final_shape = g_engine_api.PhysicsShape_wrapInCenterOfMassShape(final_shape, def->center_of_mass, phy_scl);
        if (final_shape == nullptr)
            return false;
    }


    // create body
    float pos[3], rot[4], scl[3];
    transform_util::decomposeTransformMatrix(pos, rot, scl, obj->transform_matrix());
    auto body =
            g_engine_api.PhysicsWorld_createBody(
                scene->physics_world(), phy_scl, def, final_shape, pos, rot, def->options, obj->entity(), obj_def->is_active
            );
    if (body.isValid() == false)
        return false;

    obj->body()->handle(body);


    return true;
}


void __onTraitSetActive (Trait* trait, bool v) {
    auto body = (PhysicsBodyTrait*)trait;
    g_engine_api.PhysicsBody_setBodyActive(body->handle(), v);
}


void FunGateRegister__PhysicsBodyTrait () {
    auto type_hash = hashString64("PhysicsBody");
    TraitCallbackManager::registerOnLoad                 ("PhysicsBody"              , __onLoad, 1, OnTraitUpdateType::NONE);
    TraitCallbackManager::registerOnAfterChildrenObjsLoad(hashString64("PhysicsBody"), __onAfterChildrenObjsLoad);
    TraitCallbackManager::registerOnTraitSetActive       (hashString64("PhysicsBody"), __onTraitSetActive);
}


} // namespace fun_gate