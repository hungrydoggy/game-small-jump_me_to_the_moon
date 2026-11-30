#pragma once

#include <functional>
#include <string>
#include <vector>

#include <common/component/transform.h>
#include <common/core/getset.h>
#include <common/core/rel_ptr.h>
#include <common/ecs/array.h>
#include <common/ecs/fixed_hash_map.h>
#include <common/gpu_types.h>
#include <def/common/def_var.h>
#include <def/core/rel_array.h>
#include <def/physics/shape_def_header.h>

#include "./core/data_map.h"
#include "./core/func_map.h"
#include "./op/param_buffer.h"
#include "./view/view_data_base.h"



namespace fun_gate {


namespace ecs {
    struct StackAllocator;
}


using std::function;
using std::string;
using std::vector;

struct ObjectDef;
struct ObjectLoadContext;

class Object;
class PhysicsBodyTrait;
class PhysicsShapeTrait;
class Scene;
class Trait;
class ViewComponent;

using OnTraverseFunc = function<bool(Object* self)>; // if returns false, descendants will be pruned.


class Object {
    friend class Scene;

public: // get/set
    GETTER(EntityID, entity)
    GETTER(Scene*, scene)
    GETTER_CONST(string&, name)
    GETTER_NOCONST(DataMap&, data_map)
    GETTER_NOCONST(FuncMap&, func_map)
    GETTER(FiniteStateMachine*, fsm)
    GETTER(PhysicsBodyTrait*, body)
    GETTER_CONST(ecs::Array<PhysicsShapeTrait*>&, shapes)
    GETTER(OnBodyContactFunc, on_body_contact_func)
    GETTER(OnPointerPressedFunc , on_pointer_pressed_func )
    GETTER(OnPointerReleasedFunc, on_pointer_released_func)
    GETTER(OnPointerMoveFunc    , on_pointer_move_func    )
    GETTER(OnPointerWheelFunc   , on_pointer_wheel_func   )
    GETTER(bool, is_tree_root)
    GETTER(bool, is_active_self)
    GETTER_SETTER(bool, is_active_dirty)

    ecs::FixedHashMap<TraitTypeHash, Trait*> const&  trait_map () const { return trait_map_; }

    TransformComponent* transform () const;
    glm::vec3 const& position () const { return transform()->position; }
    glm::quat const& rotation () const { return transform()->rotation; }
    glm::vec3 const& scale    () const { return transform()->scale;    }
    void position (glm::vec3 const& v);
    void rotation (glm::quat const& v);
    void scale    (glm::vec3 const& v);
    inline void position (float x, float y, float z         ) { position({x, y, z   }); }
    inline void rotation (float x, float y, float z, float w) { rotation({w, x, y, z}); }
    inline void scale    (float x, float y, float z         ) { scale   ({x, y, z   }); }

    Color const& color () const;
    void color (Color const& color);
    inline void color (float r, float g , float b, float a) { color({r, g, b, a}); }

    glm::mat4 const& transform_matrix () const;

    ViewComponent* view () const;
    ViewDataBase* view_data () const;

    bool is_active ();
    void is_active_self (bool v);


public: // methods
    Object ();
    virtual ~Object ();

    void setTransformChanged ();

    bool load (ObjectLoadContext* ctx, Object* parent, ObjectDef* obj_def);

    Object* getParent () const;
    void setParent (Object* parent, bool keep_world_transform);
    Object* getFirstChild () const;
    Object* getPrevSibling () const;
    Object* getNextSibling () const;

    Object* findChild (StringHash64 name_hash) const;

    Object* findDescendantByBFS (StringHash64 name_hash) const;

    Object* findAncestor (StringHash64 name_hash) const;

    vector<Object*> collectChildren () const;
    uint32_t countChildren () const;

    string makeObjPath () const;
    void makeObjPathHashArray (ecs::Array<StringHash64>* out_hash_arr, ecs::StackAllocator* stack_alloc) const;

    Object* findTreeRoot () const;

    Object* findByPath (string const& obj_path) const;
    Object* findByPathHashArray (StringHash64 obj_path_hash_arr[], uint32_t obj_path_hash_arr_len) const;

    glm::mat4 computeRelativeTransform (Object* target_space);

    void traverse (OnTraverseFunc on_traverse_func) const;

    template <class TraitType>
    inline TraitType* getTrait (TraitTypeHash type_hash) const {
        auto tp = trait_map_.find(type_hash);
        if (tp == nullptr)
            return nullptr;

        return dynamic_cast<TraitType*>(*tp);
    }

    inline void onBodyContact (Object* opposite, PhysicsCollisionEvent* event, PhysicsContactPoint* contact_points) const {
        if (on_body_contact_func_ != nullptr)
            on_body_contact_func_((Object*)this, opposite, event, contact_points);
    }

    ecs::StackAllocator* getFrameStackAllocator () const;

    template <class... Ts>
    inline bool sendMessage (string const& target_path, char const* name, Ts const& ... params) const {
        auto is_ok = sendMessage(target_path, hashString64(name), params...);
        if (is_ok == false)
            LOG_ERROR("sendMessage failed --- name: %s   to: %s", name, target_path.c_str());
        return is_ok;
    }

    template <class... Ts>
    inline bool sendMessage (string const& target_path, StringHash64 name, Ts const& ... params) const {
        auto target = findByPath(target_path);
        if (target == nullptr)
            return false;

        return sendMessage(target, name, params...);
    }

    template <class... Ts>
    inline bool sendMessage (Object* target, char const* name, Ts const& ... params) const {
        if (target == nullptr)
            return false;

        auto is_ok = sendMessage(target, hashString64(name), params...);
        if (is_ok == false)
            LOG_ERROR("sendMessage failed --- name: %s   to: %s", name, target->makeObjPath().c_str());
        return is_ok;
    }

    template <class... Ts>
    inline bool sendMessage (Object* target, StringHash64 name, Ts const& ... params) const {
        auto frame_alloc = getFrameStackAllocator();
        auto pb = ParamBufferOp::createParamBuffer<void>(frame_alloc, target, params...);
        return target->_receiveMessage(name, pb);
    }

    inline bool activateAction (char const* action_name) {
        return activateAction(hashString64(action_name));
    }
    bool activateAction (StringHash64 action_name_hash);
    void inactivateAction ();


protected:
    bool _load_loadTraits (ObjectLoadContext* ctx, ObjectDef* def, ecs::StackAllocator* world_alloc);
    bool _load_onAfterChildrenLoad (ObjectLoadContext* ctx, ObjectDef* def);
    bool _load_onPostLoad (ObjectLoadContext* ctx, ObjectDef* def);
    SceneVar _convertToSceneVar (DefVar const& v) const;


private: // vars
    EntityID entity_;

    Scene* scene_;

    string name_;

    DataMap data_map_;
    FuncMap func_map_;

    FiniteStateMachine* fsm_;

    PhysicsBodyTrait* body_;
    ecs::Array<PhysicsShapeTrait*> shapes_;
    ecs::StackArray<Object*> descendants_has_body_;

    OnBodyContactFunc on_body_contact_func_;
    OnPointerPressedFunc  on_pointer_pressed_func_;
    OnPointerReleasedFunc on_pointer_released_func_;
    OnPointerMoveFunc     on_pointer_move_func_;
    OnPointerWheelFunc    on_pointer_wheel_func_;

    ecs::FixedHashMap<TraitTypeHash, Trait*> trait_map_;

    bool is_tree_root_   : 1;
    bool is_active_self_ : 1;
    bool is_active_dirty_: 1;


private: // methods
    bool _receiveMessage (StringHash64 name, fun_tree::ParamBuffer* param_buffer);
};


} // namespace fun_gate
