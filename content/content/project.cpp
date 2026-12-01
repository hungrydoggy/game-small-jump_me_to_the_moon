#include "./project.h"

#include <common/core/log.h>
#include <common/core/math.h>
#include <common/ecs/stack_allocator.h>
#include <common/event/key_event.h>
#include <common/event/pointer_event.h>
#include <def/object/scene_def.h>
#include <def/global_def.h>
#include <def/resolution.h>
#include <fun_tree/content/value.h>
#include <fun_tree/fun_tree.h>
#include <fun_tree/global_ref_map.h>

#include "./core/func_map.h"
#include "./core/global_data_map.h"
#include "./scene.h"



namespace fun_gate {


using std::make_shared;

    
bool Project::is_server () const {
    return false;
}


Project::Project ()
:backup_engine_alloc_marker_(0)
,is_inited_(false)
{
}


Project::~Project () {
    if (is_inited_ == false)
        return;

    for (auto& itr : data_map_->map())
        ((GlobalVar*)&itr.second)->setNullWithoutDestroy();
}


bool Project::init (
        uint16_t fps, int32_t window_width, int32_t window_height, string const& main_scene_path, GlobalDef* global_def
) {
    if (is_inited_ == true)
        return true;
    is_inited_ = true;


    fps_ = fps;
    spf_ = 1.f / (float)fps;

    scene_stack_.clear();
    active_scene_count_ = 1;

    delta_time_ = 0.f;

    need_physics_debug_draw_ = false;
    is_system_input_enabled_ = true;
    is_user_input_enabled_   = true;

#ifndef NDEBUG
    need_physics_debug_draw_ = true;
#endif


    auto engine_alloc = g_engine_api.get_engine_stack_alloc();
    backup_engine_alloc_marker_ = ecs::StackAllocatorOp::getMarker(engine_alloc);
    fun_tree::GlobalRefMap::push();


    // load data_map
    data_map_ = make_shared<GlobalDataMap>();
    for (uint32_t di=0; di<global_def->data_map_kv_pairs.len; ++di) {
        auto& pair = global_def->data_map_kv_pairs[di];
        data_map_->set(hashString64(pair.key.ptr.get()), pair.value);
    }


    // load func_map
    func_map_ = make_shared<FuncMap>();
    for (uint32_t fi=0; fi<global_def->func_map_kv_pairs.len; ++fi) {
        auto& pair = global_def->func_map_kv_pairs[fi];
        func_map_->setFunc(hashString64(pair.key.ptr.get()), CodeCallInfo(pair.value.path_hash, pair.value.index));
    }


    reshapeWindow(window_width, window_height);


    if (main_scene_path != "") {
        ecs::ScopedMarker engine_alloc_scoped(engine_alloc);

        // load scene
        auto def = ecs::StackAllocatorOp::push<SceneDef>(engine_alloc);
        auto def_loaded = fun_tree::FunTree::load(def, (FunTreeStackAllocator*)engine_alloc, main_scene_path);
        if (def_loaded == false) {
            LOG_ERROR("cannot load main_scene def --- %s", main_scene_path.c_str());
            return false;
        }

        auto scene = make_shared<Scene>();
        auto scene_loaded = scene->load(def);
        if (scene_loaded == false) {
            LOG_ERROR("cannot load main_scene --- %s", main_scene_path.c_str());
            return false;
        }


        // push scene
        pushScene(scene);
    }


    return _onInit();
}


void Project::shutdown () {

    fun_tree::GlobalRefMap::popWithoutRelease_dangerous();

    auto engine_alloc = g_engine_api.get_engine_stack_alloc();
    ecs::StackAllocatorOp::popToMarker(engine_alloc, backup_engine_alloc_marker_);

    scene_stack_.clear();
}


void Project::shutdownFast () {
    for (auto& scn : scene_stack_)
        scn->onShutdownFast();
}


void Project::processInput (
        KeyEvent* key_events,
        size_t key_event_count,
        PointerEvent* pointer_events,
        size_t pointer_event_count
) {

    if (is_input_enabled() == false)
        return;

    _processKeyInput(key_events, key_event_count);
    _processPointerInput(pointer_events, pointer_event_count);
}


void Project::update (float delta_time) {

    delta_time_ = delta_time;
    elapsed_time_ += delta_time;

    _onUpdate();
}


void Project::pushScene (shared_ptr<Scene> const& scene) {
    scene_stack_.push_back(scene);
}


shared_ptr<Scene> Project::popScene () {
    if (scene_stack_.size() <= 0)
        return nullptr;

    auto scene = scene_stack_.back();
    scene_stack_.pop_back();
    return scene;
}


Scene* Project::getScene (EcsWorldHandle world) const {
    for (auto& scn : scene_stack_) {
        if (scn->world() == world)
            return scn.get();
    }

    return nullptr;
}


template<class T>
static void __setGlobalRef (char const* key, T val) {
    
    auto ref = fun_tree::GlobalRefMap::getRef(hashString64(key));
    if (ref != nullptr && ref->type() == fun_tree::Content::Type::VALUE) {
        auto value = (fun_tree::Value*)ref.get();
        *value->var().p<T>() = val;

    }else {
        fun_tree::FunTree::ScopedStackAlloc scoped_alloc((FunTreeStackAllocator*)g_engine_api.get_engine_stack_alloc());
        fun_tree::GlobalRefMap::setRef(
                hashString64(key),
                new
                    (ecs::StackAllocatorOp::push(g_engine_api.get_engine_stack_alloc(), sizeof(fun_tree::Value)))
                    fun_tree::Value(fun_tree::Var(val), "global_ref_map")
        );
    }
}


void Project::reshapeWindow (int window_width, int window_height) {

    LOG_TRACE("on reshapeWindow (%d, %d)", window_width, window_height);

    _setResolution(window_width, window_height);


    __setGlobalRef("window_width" , (float)window_width_ );
    __setGlobalRef("window_height", (float)window_height_);

    __setGlobalRef("half_window_width" , window_width_  * 0.5f);
    __setGlobalRef("half_window_height", window_height_ * 0.5f);

    __setGlobalRef("double_window_width" , window_width_  * 2.f);
    __setGlobalRef("double_window_height", window_height_ * 2.f);
}


void Project::computeViewport (Rect<float>& out_viewport) {

    out_viewport.x(0.f);
    out_viewport.y(0.f);
    out_viewport.w(window_width_ );
    out_viewport.h(window_height_);

    auto window_aspect = (float)window_width_ / window_height_;
    auto screen_aspect = (float)screen_width_ / screen_height_;

    if (math::float_eq(window_aspect, screen_aspect) == true) {
        ;

    }else if (window_aspect > screen_aspect) {
        // pillarbox (left & right)
        out_viewport.w(window_height_ * screen_aspect);
        out_viewport.x((window_width_ - out_viewport.w()) * 0.5f);
    } else {
        // letterbox (top & bottom)
        out_viewport.h(window_width_ / screen_aspect);
        out_viewport.y((window_height_ - out_viewport.h()) * 0.5f);
    }
}


void Project::_processKeyInput (KeyEvent* events, size_t event_count) {
#ifndef NO_GRAPHICS

    if (scene_stack_.size() <= 0 || event_count <= 0)
        return;

    auto start_idx = math::max(scene_stack_.size() - active_scene_count_, (size_t)0);

    for (size_t ei=0; ei<event_count; ++ei) {
        auto& e = events[ei];

        // consume on scene
        bool event_consumed = false;
        for (auto si = scene_stack_.size() - 1;  si >= start_idx;  --si) {
            if (scene_stack_[si]->onKeyInput(&e) == true) {
                event_consumed = true;
                break;
            }
        }

        // consume on project
        if (event_consumed == false)
            _onKeyInput(e);
    }
#endif
}


void Project::_processPointerInput (PointerEvent* events, size_t event_count) {
#ifndef NO_GRAPHICS

    if (scene_stack_.size() <= 0 || event_count <= 0)
        return;

    Rect<float> viewport;
    computeViewport(viewport);

    auto start_idx = math::max(scene_stack_.size() - active_scene_count_, (size_t)0);

    for (size_t ei=0; ei<event_count; ++ei) {
        auto& e = events[ei];
        e.x -= viewport.x();
        e.y -= viewport.y();

        // consume on scene
        bool event_consumed = false;
        for (size_t si=0; si<scene_stack_.size(); ++si) {
            if (scene_stack_[(scene_stack_.size() - 1) - si]->onPointerInput(&e) == true) {
                event_consumed = true;
                break;
            }
        }

        // consume on project
        if (event_consumed == false)
            _onPointerInput(e);
    }
#endif
}


void Project::_setResolution (int32_t window_width, int32_t window_height) {

    window_width_  = window_width;
    window_height_ = window_height;

    auto resolution = g_engine_api.App_findNearestResolution(window_width, window_height);
    screen_width_  = resolution->width;
    screen_height_ = resolution->height;

    switch (resolution->base_axis) {
        case Axis::X:
            game_width_  = resolution->axis_size;
            game_height_ = game_width_ * screen_height_ / screen_width_;
            break;
        case Axis::Y:
            game_height_ = resolution->axis_size;
            game_width_  = game_height_ * screen_width_ / screen_height_;
            break;
        default:
            LOG_ERROR("unhandled --- %u", resolution->base_axis);
            return;
    }

    LOG_TRACE("(screen_width, screen_height) == (%d, %d)", screen_width_, screen_height_);
    LOG_TRACE("(game_width  , game_height  ) == (%f, %f)", game_width_  , game_height_  );


    #define SET_GLOBAL_REF_BASE(NAME, VAR_NAME, SCALE) \
        __setGlobalRef(#NAME, (float)VAR_NAME * SCALE)
    #define SET_GLOBAL_REF(NAME) \
        SET_GLOBAL_REF_BASE(NAME           , NAME ## _, 1.f ); \
        SET_GLOBAL_REF_BASE(half_   ## NAME, NAME ## _, 0.5f); \
        SET_GLOBAL_REF_BASE(double_ ## NAME, NAME ## _, 2.f )
    SET_GLOBAL_REF(screen_width );
    SET_GLOBAL_REF(screen_height);
    SET_GLOBAL_REF(game_width   );
    SET_GLOBAL_REF(game_height  );
    #undef SET_GLOBAL_REF_BASE
    #undef SET_GLOBAL_REF

    __setGlobalRef("screen_to_game_ratio", game_width_   / screen_width_);
    __setGlobalRef("game_to_screen_ratio", screen_width_ / game_width_  );

}


} // namespace fun_gate
