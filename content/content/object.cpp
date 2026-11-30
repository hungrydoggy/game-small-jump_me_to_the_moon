#include "./object.h"

#include <math.h>

#include <common/core/log.h>
#include <common/core/transform_util.h>
#include <common/core/util.h>
#include <common/component/color.h>
#include <common/component/hierarchy.h>
#include <common/component/transform.h>
#include <common/component/transform_matrix.h>
#include <common/component/view.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/op/ecs_growable_array.h>
#include <common/op/ecs_string.h>
#include <common/engine_api.h>
#include <def/gpu/gpu_task_config_def.h>
#include <def/object/object_def.h>
#include <def/op/rel_array.h>

#include "./core/trait_callback_manager.h"
#include "./op/param_buffer.h"
#include "./trait/action_map.h"
#include "./trait/camera.h"
#include "./object_load_context.h"
#include "./scene.h"



namespace fun_gate {


extern EngineAPI g_engine_api;
extern ComponentID g_hierarchy_component_id;
extern ComponentID g_transform_component_id;
extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;


TransformComponent* Object::transform () const {
    return (TransformComponent*)g_engine_api.Pool_get(scene_->transform_component_pool(), entity_);
}


void Object::position (glm::vec3 const& v) {
    auto t = transform();
    t->position = v;

    if (is_active_self_)
        setTransformChanged();
}


void Object::rotation (glm::quat const& v) {
    auto t = transform();
    t->rotation = v;

    if (is_active_self_)
        setTransformChanged();
}


void Object::scale (glm::vec3 const& v) {
    auto t = transform();
    t->scale = v;

    if (is_active_self_)
        setTransformChanged();
}


Color const& Object::color () const {
    auto color_cmp = (ColorComponent*)g_engine_api.Pool_get(scene_->color_component_pool(), entity_);
    return color_cmp->color;
}


void Object::color (Color const& color) {
    auto color_cmp = (ColorComponent*)g_engine_api.Pool_get(scene_->color_component_pool(), entity_);
    color_cmp->color = color;
    scene_->color_component_pool()->is_dirty = true;
}


glm::mat4 const& Object::transform_matrix () const {
    auto tm_cmp = (TransformMatrixComponent*)g_engine_api.Pool_get(scene_->transform_matrix_component_pool(), entity_);
    return tm_cmp->transform_matrix;
}


ViewComponent* Object::view () const {
    return (ViewComponent*)g_engine_api.Pool_get(scene_->view_component_pool(), entity_);
}


ViewDataBase* Object::view_data () const {
    auto v = view();
    return (v)? (ViewDataBase*)v->view_data : nullptr;
}


bool Object::is_active () {
    if (scene_ == nullptr)
        return false;

    for (auto obj=this; obj; obj=obj->getParent()) {
        if (obj->is_active_self_ == false)
            return false;
    }

    return true;
}


inline static void __pushActiveDirtyObjRecursively (Object* obj) {

    obj->scene()->pushActiveDirtyObject(obj);

    for (auto chl=obj->getFirstChild(); chl; chl=chl->getNextSibling())
        __pushActiveDirtyObjRecursively(chl);
}


void Object::is_active_self (bool v) {
    if (is_active_self_ == v || this == scene_)
        return;

    is_active_self_ = v;

    if (is_active_dirty_)
        return;

    auto parent = getParent();
    auto need_update_active = parent == nullptr || parent->is_active();
    if (need_update_active == false)
        return;

    __pushActiveDirtyObjRecursively(this);
}


Object::Object ()
:entity_(kInvalidEntity)
,scene_(nullptr)
,fsm_(nullptr)
,body_(nullptr)
,is_tree_root_(false)
,is_active_self_(true)
{
}


Object::~Object () {
    for (auto& itr : data_map_.map())
        ((SceneVar*)&itr.second)->setNullWithoutDestroy();
}


void Object::setTransformChanged () {
    
    scene_->transform_component_pool()->is_dirty = true;

    if (descendants_has_body_.count > 0)
        scene_->enqueueBodyFrameEvents(descendants_has_body_.ptr, descendants_has_body_.count);
}


static void __addBasicComponents (EcsWorldHandle world, EntityID entity, ObjectDef* def) {
    HierarchyComponent hierarchy{};
    g_engine_api.World_addComponent(
            world,
            entity,
            g_hierarchy_component_id,
            &hierarchy,
            true
    );

    TransformComponent transform{
        { def->position[0], def->position[1], def->position[2] },
        { def->rotation[3], def->rotation[0], def->rotation[1], def->rotation[2] },
        { def->scale[0], def->scale[1], def->scale[2] },
    };
    g_engine_api.World_addComponent(
            world,
            entity,
            g_transform_component_id,
            &transform,
            true
    );

    TransformMatrixComponent transform_matrix{ {1.f} };
    g_engine_api.World_addComponent(
            world,
            entity,
            g_transform_matrix_component_id,
            &transform_matrix,
            true
    );

    ColorComponent color{
        { def->color[0], def->color[1], def->color[2], def->color[3] },
    };
    g_engine_api.World_addComponent(
            world,
            entity,
            g_color_component_id,
            &color,
            true
    );
}


SceneVar Object::_convertToSceneVar (DefVar const& v) const {
    
    if (v.is<std::vector<DefVar>>()) {
        auto& source = *v.p<std::vector<DefVar>>();
        std::vector<SceneVar> result;
        result.reserve(source.size());
        for (auto& e : source)
            result.push_back(_convertToSceneVar(e));
        return result;

    }else if (v.is<std::unordered_map<std::string, DefVar>>()) {
        auto& source = *v.p<std::unordered_map<std::string, DefVar>>();
        std::unordered_map<std::string, SceneVar> result;
        result.reserve(source.size());
        for (auto& itr : source)
            result[itr.first] = _convertToSceneVar(itr.second);
        return result;
    }

    return v;
}


bool Object::load (ObjectLoadContext* ctx, Object* parent, ObjectDef* def) {
    if (entity_ != kInvalidEntity) {
        LOG_ERROR("object is already loaded.");
        return false;
    }

    if (parent == nullptr) {
        LOG_ERROR("parent is nullptr.");
        return false;
    }


    // add entity & basic components
    scene_ = parent->scene_;
    entity_ = g_engine_api.World_createEntity(scene_->world());
    __addBasicComponents(scene_->world(), entity_, def);

    setParent(parent, false);

    g_engine_api.TransformComponent_computeTrasnformMatrix(
            scene_->transform_matrix_component_pool(),
            scene_->hierarchy_component_pool(),
            scene_->transform_component_pool(),
            scene_->hierarchy_component_pool()->active_count - 1,
            0
    );



    /// load
    name_                     = (def->name.len > 0)? def->name.ptr.get() : string("Obj.") + std::to_string(entity_);
    on_body_contact_func_     = def->on_body_contact_func;
    on_pointer_pressed_func_  = def->on_pointer_pressed_func;
    on_pointer_released_func_ = def->on_pointer_released_func;
    on_pointer_move_func_     = def->on_pointer_move_func;
    on_pointer_wheel_func_    = def->on_pointer_wheel_func;
    is_tree_root_             = def->is_tree_root;


    // load data_map
    for (uint32_t di=0; di<def->data_map_kv_pairs.len; ++di) {
        auto& pair = def->data_map_kv_pairs[di];
        data_map_.set(hashString64(pair.key.ptr.get()), _convertToSceneVar(pair.value));
    }


    // load func_map
    for (uint32_t fi=0; fi<def->func_map_kv_pairs.len; ++fi) {
        auto& pair = def->func_map_kv_pairs[fi];
        func_map_.setFunc(hashString64(pair.key.ptr.get()), CodeCallInfo(pair.value.path_hash, pair.value.index));
    }

    if (def->on_update_func != nullptr)
        scene_->addOnUpdateFunc(entity_, this, (EcsOnUpdateObjFunc)def->on_update_func);


    // load traits
    auto world_alloc = g_engine_api.World_getStackAllocator(scene_->world());
    auto is_trait_loaded = _load_loadTraits(ctx, def, world_alloc);
    if (is_trait_loaded== false)
        return false;


    // load children
    for (uint32_t ci=0; ci<def->children.len; ++ci) {
        auto chl_def = &def->children[ci];

        // add
        auto obj = scene_->addNewObject();

        // load
        auto loaded_ok = obj->load(ctx, this, chl_def);
        if (loaded_ok == false)
            return false;
    }



    /// after children load
    if (_load_onAfterChildrenLoad(ctx, def) == false)
        return false;


    is_active_self(def->is_active);


    ctx->def_obj_map[def] = this;
    return true;
}


Object* Object::getParent () const {
    if (scene_ == nullptr)
        return nullptr;

    auto hierarchy = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), entity_);
    return scene_->getObject(hierarchy->parent);
}


void Object::setParent (Object* parent, bool keep_world_transform) {
    if (parent == nullptr) {
        LOG_ERROR("parent is nullptr.");
        return;
    }

    if (scene_ == nullptr) {
        LOG_ERROR("scene is nullptr.");
        return;
    }

    if (scene_ != parent->scene_) {
        LOG_ERROR("scene is not matched.");
        return;
    }


    auto old_parent = getParent();
    auto need_keep_world_transform = keep_world_transform == true && old_parent != nullptr;
    if (need_keep_world_transform) {
        auto trns_mat = computeRelativeTransform(parent);
        float p[3], r[4], s[3];
        transform_util::decomposeTransformMatrix(p, r, s, trns_mat);
        position(p[0], p[1], p[2]);
        rotation(r[0], r[1], r[2], r[3]);
        scale   (s[0], s[1], s[2]);
    }


    g_engine_api.HierarchyComponent_setParent(scene_->hierarchy_component_pool(), entity_, parent->entity_);
}


Object* Object::getFirstChild () const {
    if (scene_ == nullptr)
        return nullptr;

    auto hierarchy = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), entity_);
    return scene_->getObject(hierarchy->first_child);
}


Object* Object::getPrevSibling () const {
    if (scene_ == nullptr)
        return nullptr;

    auto hierarchy = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), entity_);
    return scene_->getObject(hierarchy->prev_sibling);
}


Object* Object::getNextSibling () const {
    if (scene_ == nullptr)
        return nullptr;

    auto hierarchy = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), entity_);
    return scene_->getObject(hierarchy->next_sibling);
}


Object* Object::findChild (StringHash64 name_hash) const {
    for (auto child=getFirstChild(); child; child=child->getNextSibling()) {
        if (hashString64(child->name_.c_str()) == name_hash)
            return child;
    }

    return nullptr;
}


Object* Object::findDescendantByBFS (StringHash64 name_hash) const {
    ecs::ScopedMarker frame_alloc_scoped(g_engine_api.get_FrameAllocator());

    ecs::GrowableArray<Object*> open_list;
    ecs::GrowableArrayOp::createGrowableArray(&open_list, g_engine_api.get_FrameAllocator(), 64);

    // add children first
    for (auto child=getFirstChild(); child; child=child->getNextSibling())
        *ecs::GrowableArrayOp::push(&open_list) = child;

    // find by bfs
    for (size_t oi=0; oi<open_list.count; ++oi) {
        auto obj = open_list[oi];
        if (hashString64(obj->name_.c_str()) == name_hash)
            return obj;

        for (auto chl=obj->getFirstChild(); chl; chl=chl->getNextSibling())
            *ecs::GrowableArrayOp::push(&open_list) = chl;
    }

    return nullptr;
}


Object* Object::findAncestor (StringHash64 name_hash) const {
    auto obj = getParent();
    while (obj != nullptr) {
        if (hashString64(obj->name_.c_str()) == name_hash)
            return obj;
    }

    return nullptr;
}


vector<Object*> Object::collectChildren () const {
    if (scene_ == nullptr)
        return {};

    auto hierarchy = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), entity_);
    auto child = scene_->getObject(hierarchy->first_child);
    if (child == nullptr)
        return {};


    // collect children
    vector<Object*> children;
    while (child != nullptr) {
        children.push_back(child);

        auto child_hier = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), child->entity_);
        child = scene_->getObject(child_hier->next_sibling);
    }

    return children;
}


uint32_t Object::countChildren () const {
    if (scene_ == nullptr)
        return {};

    auto hierarchy = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), entity_);
    auto child = scene_->getObject(hierarchy->first_child);
    if (child == nullptr)
        return {};


    // count children
    uint32_t count = 0;
    while (child != nullptr) {
        count += 1;

        auto child_hier = (HierarchyComponent*)g_engine_api.Pool_get(scene_->hierarchy_component_pool(), child->entity_);
        child = scene_->getObject(child_hier->next_sibling);
    }

    return count;
}


string Object::makeObjPath () const {
    vector<Object const*> obj_chain;
    for (auto p=this; p!=nullptr; p=p->getParent())
        obj_chain.push_back(p);

    std::stringstream ss;
    for (int pi=obj_chain.size()-1; pi>=0; --pi)
        ss << "/" << obj_chain[pi]->name_;

    return ss.str();
}


void Object::makeObjPathHashArray (ecs::Array<StringHash64>* out_hash_arr, ecs::StackAllocator* stack_alloc) const {

    auto frame_alloc = g_engine_api.get_FrameAllocator();
    bool need_frame_scoped = stack_alloc == frame_alloc;
    auto frame_marker = ecs::StackAllocatorOp::getMarker(frame_alloc);

    ecs::GrowableArray<Object const*> obj_chain;
    ecs::GrowableArrayOp::createGrowableArray(&obj_chain, g_engine_api.get_FrameAllocator(), 64);
    for (auto p=this; p!=nullptr; p=p->getParent())
        *ecs::GrowableArrayOp::push(&obj_chain) = p;


    ecs::ArrayOp::createArray(out_hash_arr, stack_alloc, obj_chain.count);
    for (int pi=(int)obj_chain.count-1; pi>=0; --pi)
        (*out_hash_arr)[pi] = hashString64(obj_chain[pi]->name_.c_str());

    if (need_frame_scoped)
        ecs::StackAllocatorOp::popToMarker(frame_alloc, frame_marker);

}


Object* Object::findTreeRoot () const {
    auto obj = getParent();
    while (obj != nullptr) {
        if (obj->is_tree_root() == true)
            return obj;

        obj = obj->getParent();
    }

    return obj;
}


Object* Object::findByPath (string const& obj_path) const {
    if (obj_path == "")
        return nullptr;

    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_scoped(frame_alloc);
    ecs::String replaced_path;
    ecs::StringOp::setReplacement(&replaced_path, frame_alloc, obj_path.data(), obj_path.length(), "\\", 1, "/", 1);

    ecs::GrowableArray<ecs::String> tokens;
    ecs::StringOp::split(&tokens, 8, frame_alloc, replaced_path.ptr, replaced_path.len, "/", 1);

    ecs::Array<StringHash64> path_hash_list;
    ecs::ArrayOp::createArray(&path_hash_list, frame_alloc, tokens.count);
    for (uint32_t ti=0; ti<tokens.count; ++ti)
        path_hash_list[ti] = hashString64(tokens[ti].ptr);

    return findByPathHashArray(path_hash_list.ptr, path_hash_list.len);
}


Object* Object::findByPathHashArray (StringHash64 obj_path_hash_arr[], uint32_t obj_path_hash_arr_len) const {

    auto cur = (Object*)this;
    if (obj_path_hash_arr[0] == hashString64(""))
        cur = cur->scene();


    enum class FindingMode {
        NORMAL,
        DESCENDANT,
        ANCESTOR,
    };
    FindingMode finding_mode = FindingMode::NORMAL;
    for (uint32_t pi=0; pi<obj_path_hash_arr_len; ++pi) {
        auto& ph = obj_path_hash_arr[pi];
        if (cur == nullptr)
            return nullptr;

        // ignore (current)
        if (ph == hashString64("") || ph == hashString64(".")) {
            finding_mode = FindingMode::NORMAL;
            continue;
        }

        // parent
        if (ph == hashString64("..")) {
            cur = cur->getParent();
            finding_mode = FindingMode::NORMAL;
            continue;
        }

        // tree_root
        if (ph == hashString64("~")) {
            auto is_first_tree_node = cur->is_tree_root() == true && pi == 0;
            if (is_first_tree_node == false)
                cur = cur->findTreeRoot();
            finding_mode = FindingMode::NORMAL;
            continue;
        }

        // start descendant mode
        if (ph == hashString64("*")) {
            finding_mode = FindingMode::DESCENDANT;
            continue;
        }

        // start ancestor mode
        if (ph == hashString64("..*")) {
            finding_mode = FindingMode::ANCESTOR;
            continue;
        }


        // for finding mode
        switch (finding_mode) {
            case FindingMode::NORMAL:
                cur = cur->findChild(ph);
                break;

            case FindingMode::DESCENDANT:
                cur = cur->findDescendantByBFS(ph);
                break;

            case FindingMode::ANCESTOR:
                cur = cur->findAncestor(ph);
                break;
        }


        finding_mode = FindingMode::NORMAL;
    }

    return cur;
}


glm::mat4 Object::computeRelativeTransform (Object* target_space) {

    if (target_space == nullptr) {
        LOG_ERROR("target_space is nullptr.");
        return glm::mat4(1.f);
    }

    if (scene_ == nullptr) {
        LOG_ERROR("scene is nullptr.");
        return glm::mat4(1.f);
    }

    if (scene_ != target_space->scene_) {
        LOG_ERROR("scene is not matched.");
        return glm::mat4(1.f);
    }

    auto can_use_computed_transform =
               scene_->hierarchy_component_pool()->is_dirty == false
            && scene_->transform_component_pool()->is_dirty == false;
    if (can_use_computed_transform) {
        auto trns_mat_pool = scene_->transform_matrix_component_pool();
        auto my_trns_mat     = (TransformMatrixComponent*)g_engine_api.Pool_get(trns_mat_pool, entity_              );
        auto target_trns_mat = (TransformMatrixComponent*)g_engine_api.Pool_get(trns_mat_pool, target_space->entity_);
        return glm::inverse(target_trns_mat->transform_matrix) * my_trns_mat->transform_matrix;
    }


    /// find common ancestor and compute matrix
    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_scoped(frame_alloc);

    // make my_ancestor_chain
    ecs::GrowableArray<Object*> my_ancestor_chain;
    ecs::GrowableArrayOp::createGrowableArray(&my_ancestor_chain, frame_alloc, 16);
    for (auto obj=this; obj!=scene_; obj=obj->getParent())
        *ecs::GrowableArrayOp::push(&my_ancestor_chain) = obj;

    // make target_ancestor_chain
    size_t common_ancestor_idx_of_mine = my_ancestor_chain.count - 1;
    ecs::GrowableArray<Object*> target_ancestor_chain;
    ecs::GrowableArrayOp::createGrowableArray(&target_ancestor_chain, frame_alloc, 16);
    for (auto obj=target_space; obj!=scene_; obj=obj->getParent()) {
        *ecs::GrowableArrayOp::push(&target_ancestor_chain) = obj;
        auto found_idx = my_ancestor_chain.find(obj);
        if (found_idx != kInvalidGrowableArrayIdx) {
            common_ancestor_idx_of_mine = found_idx;
            break;
        }
    }

    // compute transform matrix
    glm::mat4 result(1.f);
    for (size_t ti=0; ti<target_ancestor_chain.count; ++ti) {
        auto tr = target_ancestor_chain[(target_ancestor_chain.count - 1) - ti]->transform();
        result  = glm::translate(result, tr->position);
        result *= glm::mat4_cast(tr->rotation);
        result  = glm::scale(result, tr->scale);
    }
    result = glm::inverse(result);

    for (size_t ai=0; ai<=common_ancestor_idx_of_mine; ++ai) {
        auto tr = my_ancestor_chain[common_ancestor_idx_of_mine - ai]->transform();
        result  = glm::translate(result, tr->position);
        result *= glm::mat4_cast(tr->rotation);
        result  = glm::scale(result, tr->scale);
    }


    return result;
}


void Object::traverse (OnTraverseFunc on_traverse_func) const {
    auto need_traverse = on_traverse_func((Object*)this);
    if (need_traverse == false)
        return;

    for (auto child=getFirstChild(); child; child=child->getNextSibling())
        child->traverse(on_traverse_func);
}


ecs::StackAllocator* Object::getFrameStackAllocator () const {
    return g_engine_api.get_FrameAllocator();
}


bool Object::activateAction (StringHash64 action_name_hash) {
    auto action_map = getTrait<ActionMap>(hashString64("ActionMap"));
    if (action_map == nullptr)
        return false;

    return action_map->activateAction(action_name_hash);
}


void Object::inactivateAction () {
    auto action_map = getTrait<ActionMap>(hashString64("ActionMap"));
    if (action_map == nullptr)
        return;

    action_map->inactivateAction();
}


static void __gatherTraits (ecs::GrowableArray<TraitDefHeader*>& all_traits, ObjectDef* def) {

    ecs::GrowableArrayOp::createGrowableArray(&all_traits, g_engine_api.get_FrameAllocator(), 64);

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
}


bool Object::_load_loadTraits (ObjectLoadContext* ctx, ObjectDef* def, ecs::StackAllocator* world_alloc) {

    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_alloc_scoped(frame_alloc);
    ecs::GrowableArray<TraitDefHeader*> all_traits;
    __gatherTraits(all_traits, def);


    // count traits per type
    ecs::FixedHashMap<StringHash64, uint16_t> traithash_count_map;
    ecs::FixedHashMapOp::create(&traithash_count_map, frame_alloc, all_traits.count);
    for (uint32_t ti=0; ti<all_traits.count; ++ti) {
        auto trait = all_traits[ti];
        uint16_t count = 0;
        auto count_p = traithash_count_map.find(trait->type_hash);
        if (count_p != nullptr)
            count = *count_p;

        auto max_instances = TraitCallbackManager::getMaxInstances(trait->type_hash);
        if (count >= max_instances) {
            LOG_WARN("trait %s is too many. max_instances is %u", TraitCallbackManager::getTypeName(trait->type_hash), max_instances);
            continue;
        }

        traithash_count_map.insert(trait->type_hash, count + 1);
    }


    auto shape_count_p = traithash_count_map.find(hashString64("PhysicsShape"));
    if (shape_count_p != nullptr)
        ecs::ArrayOp::createArray(&shapes_, world_alloc, *shape_count_p);


    // load traits
    ecs::FixedHashMapOp::create(&trait_map_, world_alloc, all_traits.count);
    uint32_t shape_idx = 0;
    for (uint32_t ti=0; ti<all_traits.count; ++ti) {
        auto trait_def_header = all_traits[ti];
        auto trait = TraitCallbackManager::dispatchOnLoad(ctx, this, def, trait_def_header);
        if (trait == nullptr) {
            LOG_ERROR("cannot load trait[%u] --- %s", ti, makeObjPath().c_str());
            return false;
        }

        switch (trait_def_header->type_hash) {
            case hashString64("FiniteStateMachine"):
                fsm_ = (FiniteStateMachine*)trait;
                break;
            case hashString64("PhysicsBody"):
                body_ = (PhysicsBodyTrait*)trait;
                break;
            case hashString64("PhysicsShape"):
                shapes_[shape_idx] = (PhysicsShapeTrait*)trait;
                shape_idx += 1;
                break;
            case hashString64("View"):
                continue;
            default:
                break;
        }

        trait_map_.insert(trait_def_header->type_hash, trait);
    }


    return true;
}


bool Object::_load_onAfterChildrenLoad (ObjectLoadContext* ctx, ObjectDef* def) {
    
    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_alloc_scoped(frame_alloc);
    ecs::GrowableArray<TraitDefHeader*> all_traits;
    __gatherTraits(all_traits, def);


    for (uint32_t ti=0; ti<all_traits.count; ++ti) {
        auto trait_def_header = all_traits[ti];
        auto is_ok = TraitCallbackManager::dispatchOnAfterChildrenObjsLoad(ctx, this, def, trait_def_header);
        if (is_ok == false) {
            LOG_ERROR("failed on_after_children_load() of trait[%u] --- %s", ti, makeObjPath().c_str());
            return false;
        }
    }

    return true;
}


bool Object::_load_onPostLoad (ObjectLoadContext* ctx, ObjectDef* def) {

    for (uint32_t ci=0; ci<def->children.len; ++ci) {
        auto chl_def = &def->children[ci];
        auto chl = ctx->def_obj_map.at(chl_def);
        chl->_load_onPostLoad(ctx, chl_def);
    }


    // trait    
    auto frame_alloc = g_engine_api.get_FrameAllocator();
    ecs::ScopedMarker frame_alloc_scoped(frame_alloc);
    ecs::GrowableArray<TraitDefHeader*> all_traits;
    __gatherTraits(all_traits, def);

    for (uint32_t ti=0; ti<all_traits.count; ++ti) {
        auto trait_def_header = all_traits[ti];
        auto is_ok = TraitCallbackManager::dispatchOnPostLoad(ctx, this, def, trait_def_header);
        if (is_ok == false) {
            LOG_ERROR("failed on_post_load() of trait[%u] --- %s", ti, makeObjPath().c_str());
            return false;
        }
    }


    // on_post_load_func
    if (def->on_post_load_func != nullptr)
        def->on_post_load_func(this);


    return true;
}


namespace {
    struct OnTraitReceiveMessageUserData_ {
        StringHash64 name;
        fun_tree::ParamBuffer* param_buffer;
        bool result;
    };
}

bool Object::_receiveMessage (StringHash64 name, fun_tree::ParamBuffer* param_buffer) {

    auto call_inf = func_map_.getFunc(name);
    if (call_inf != nullptr)
        return call_inf->invokeWithParamBuffer<void>(nullptr, param_buffer);

    OnTraitReceiveMessageUserData_ ud{ name, param_buffer, false };
    trait_map_.forEach(
            [](uint32_t idx, TraitTypeHash key, Trait* value, OnTraitReceiveMessageUserData_* ud) {
                auto res = TraitCallbackManager::dispatchOnTraitReceiveMessage(value, ud->name, ud->param_buffer);
                ud->result = ud->result || res;
                return true;
            },
            &ud
    );
    return ud.result;
}


} // namespace fun_gate
