#include "./body.h"

#include <common/engine_api.h>

#include "../scene.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


bool PhysicsBodyTrait::is_active () const {
    return g_engine_api.PhysicsBody_isBodyActive(handle_);
}


namespace {
    struct DeferSetObjectActiveForceUserData {
        Object* self;
        bool is_active;
    };
}

static void __defer_setObjectActive_force (void* user_data) {
    auto ud = (DeferSetObjectActiveForceUserData*)user_data;

    auto self = ud->self;
    auto entity = self->entity();
    auto scene = self->scene();

    scene->setTraitActive_force(entity, ud->is_active, hashString64("PhysicsBody"));

    if (ud->is_active)
        scene->getObject_fast(entity)->setTransformChanged();
}


void PhysicsBodyTrait::is_active (bool v) {
    owner()->scene()->pushAfterPhysicsJob({
            __defer_setObjectActive_force,
            new
                (g_engine_api.FrameAllocator_push(sizeof(DeferSetObjectActiveForceUserData)))
                DeferSetObjectActiveForceUserData{ owner(), v }
    });
}


glm::vec3 PhysicsBodyTrait::getLinearVelocity () const {
    auto scl = owner()->scene()->physics_scale();
    float velocity[3];
    g_engine_api.PhysicsBody_getLinearVelocity(velocity, handle_);
    return glm::vec3(velocity[0] / scl, velocity[1] / scl, velocity[2] / scl);
}


namespace {
    struct DeferSetLinearVelocityUserData {
        PhysicsBodyHandle handle;
        float v[3];
    };
}
static void __defer_setLinearVelocity (void* user_data) {
    auto ud = (DeferSetLinearVelocityUserData*)user_data;
    g_engine_api.PhysicsBody_setLinearVelocity(ud->handle, ud->v);
}


void PhysicsBodyTrait::setLinearVelocity (float x, float y, float z) {
    auto scene = owner()->scene();
    auto scl = scene->physics_scale();

    scene->pushAfterPhysicsJob({
            __defer_setLinearVelocity,
            new
                (g_engine_api.FrameAllocator_push(sizeof(DeferSetLinearVelocityUserData)))
                DeferSetLinearVelocityUserData{ handle_, { x * scl, y * scl, z * scl } },
    });
}


namespace {
    struct DeferAddForceUserData {
        PhysicsBodyHandle handle;
        float v[3];
    };
}
static void __defer_addForce (void* user_data) {
    auto ud = (DeferAddForceUserData*)user_data;
    g_engine_api.PhysicsBody_addForce(ud->handle, ud->v);
}


void PhysicsBodyTrait::addForce (float x, float y, float z) {
    owner()->scene()->pushAfterPhysicsJob({
            __defer_addForce,
            new
                (g_engine_api.FrameAllocator_push(sizeof(DeferAddForceUserData)))
                DeferAddForceUserData{ handle_, { x, y, z } },
    });
}


namespace {
    struct DeferAddTorqueUserData {
        PhysicsBodyHandle handle;
        float v[3];
    };
}
static void __defer_addTorque (void* user_data) {
    auto ud = (DeferAddTorqueUserData*)user_data;
    g_engine_api.PhysicsBody_addTorque(ud->handle, ud->v);
}


void PhysicsBodyTrait::addTorque (float x, float y, float z) {
    owner()->scene()->pushAfterPhysicsJob({
            __defer_addTorque,
            new
                (g_engine_api.FrameAllocator_push(sizeof(DeferAddTorqueUserData)))
                DeferAddTorqueUserData{ handle_, { x, y, z } },
    });
}


} // namespace fun_gate