#pragma once

#include <memory>
#include <string>
#include <vector>

#include <common/core/getset.h>
#include <common/core/rectangle.h>
#include <common/common_types.h>



namespace fun_gate {


using std::shared_ptr;
using std::string;
using std::vector;

struct GlobalDef;
struct KeyEvent;
struct PointerEvent;
struct TaskWorkerThread;

class FuncMap;
class GlobalDataMap;
class Scene;


class Project {
public: // getter/setter
    GETTER(uint16_t, fps)
    GETTER(float, spf)
    GETTER(int32_t, window_width )
    GETTER(int32_t, window_height)
    GETTER(int32_t, screen_width )
    GETTER(int32_t, screen_height)
    GETTER(float, game_width )
    GETTER(float, game_height)
    GETTER_SETTER(size_t, active_scene_count)
    GETTER(float, delta_time)
    GETTER(float, elapsed_time)
    GETTER_SETTER(bool, need_physics_debug_draw)
    GETTER_SETTER(bool, is_system_input_enabled)
    GETTER_SETTER(bool, is_user_input_enabled  )

    inline uint32_t delta_frame () const {
        return (uint32_t)(delta_time_ / spf_);
    }

    inline bool is_input_enabled () const {
        return is_system_input_enabled_ && is_user_input_enabled_;
    }

    inline GlobalDataMap& data_map () const { return *data_map_; }
    inline FuncMap&       func_map () const { return *func_map_; }

    bool is_server () const;


public: // methods
    Project ();
    virtual ~Project ();

    bool init (uint16_t fps, int32_t window_width, int32_t window_height, string const& main_scene_path, GlobalDef* global_def);

    void shutdown ();
    void shutdownFast ();

    void processInput (
            KeyEvent* key_events,
            size_t key_event_count,
            PointerEvent* pointer_events,
            size_t pointer_event_count
    );

    void update (float delta_time);

    void pushScene (shared_ptr<Scene> const& scene);
    shared_ptr<Scene> popScene ();

    inline size_t getSceneCount() const {
        return scene_stack_.size();
    }

    inline Scene* getScene (int32_t idx) const {
        return scene_stack_[idx].get();
    }

    Scene* getScene (EcsWorldHandle world) const;

    Scene* getTopScene () const {
        return scene_stack_.back().get();
    }

    void reshapeWindow (int32_t window_width, int32_t window_height);

    void computeViewport (Rect<float>& out_viewport);


protected: // methods
    virtual bool _onInit () { return true; }

    virtual void _onKeyInput (KeyEvent const& e) {}
    virtual void _onPointerInput (PointerEvent const& e) {}

    virtual void _onUpdate () {}


private: // vars
    uint16_t fps_;
    float spf_;

    int32_t window_width_;
    int32_t window_height_;

    int32_t screen_width_;
    int32_t screen_height_;

    float game_width_;
    float game_height_;

    vector<shared_ptr<Scene>> scene_stack_;
    size_t active_scene_count_;

    shared_ptr<GlobalDataMap> data_map_;
    shared_ptr<FuncMap      > func_map_;


    float delta_time_;
    float elapsed_time_;

    MemoryMarker backup_engine_alloc_marker_;

    bool is_inited_                   : 1;
    bool need_physics_debug_draw_     : 1;
    bool is_system_input_enabled_ : 1;
    bool is_user_input_enabled_   : 1;


private: // methods
    void _processKeyInput (KeyEvent* events, size_t event_count);
    void _processPointerInput (PointerEvent* events, size_t event_count);

    void _setResolution (int32_t window_width, int32_t window_height);
};


} // namespace fun_gate
