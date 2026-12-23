#include "./device_camera.h"

#include <common/component/view.h>
#include <common/core/log.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <content/object.h>
#include <content/project.h>
#include <content/scene.h>

#include "./device_camera_def.h"



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
    extern Project g_project;
}


namespace fun_device_camera {


DeviceCameraShared::~DeviceCameraShared () {
    shutdown();
}


DeviceCameraState DeviceCameraShared::state () const {
#ifndef NO_GRAPHICS
    return g_engine_api.DeviceCamera_getState();
#else
    return DeviceCameraState::CLOSED;
#endif
}


bool DeviceCameraShared::load (Scene* scene, DeviceCameraDef const* def) {
    shutdown();

    scene_ = scene;
    last_updated_time_ = -1.0;

    if (def) {
        facing_           = def->facing;
        preferred_width_  = def->preferred_width;
        preferred_height_ = def->preferred_height;
        preferred_fps_    = def->preferred_fps;

        if (def->device_name_hint.ptr.get())
            device_name_hint_ = def->device_name_hint.ptr.get();

        if (def->texture_key.ptr.get() && def->texture_key.ptr.get()[0] != '\0')
            texture_key_ = def->texture_key.ptr.get();
    }

    if (texture_key_.empty())
        texture_key_ = "__device_camera_preview";

    texture_key_hash_ = hashString64(texture_key_.c_str());

    if (def && def->auto_open)
        open();

    return true;
}


bool DeviceCameraShared::open () {
#ifndef NO_GRAPHICS
    if (is_open_) {
        auto st = g_engine_api.DeviceCamera_getState();
        if (st == DeviceCameraState::READY || st == DeviceCameraState::PENDING_PERMISSION)
            return true;
    }

    DeviceCameraOpenDesc desc{};
    desc.facing           = facing_;
    desc.preferred_width  = preferred_width_;
    desc.preferred_height = preferred_height_;
    desc.preferred_fps    = preferred_fps_;
    desc.device_name_hint = device_name_hint_.empty()? nullptr : device_name_hint_.c_str();

    if (g_engine_api.DeviceCamera_open(&desc) == false) {
        LOG_ERROR(
                "DeviceCameraShared::open failed (hint:'%s')",
                device_name_hint_.empty()? "" : device_name_hint_.c_str()
        );
        return false;
    }

    is_open_ = true;
    return true;
#else
    return false;
#endif
}


void DeviceCameraShared::close () {
#ifndef NO_GRAPHICS
    _releaseDynamicSlot();

    if (is_open_) {
        g_engine_api.DeviceCamera_close();
        is_open_ = false;
    }

    frame_width_  = 0;
    frame_height_ = 0;
    last_updated_time_ = -1.0;
#endif
}


void DeviceCameraShared::shutdown () {
    close();
}


void DeviceCameraShared::update () {
#ifndef NO_GRAPHICS
    if (is_open_ == false)
        return;

    auto elapsed_time = g_project.elapsed_time();
    if (last_updated_time_ >= elapsed_time)
        return;
    last_updated_time_ = elapsed_time;

    auto st = g_engine_api.DeviceCamera_getState();
    if (st != DeviceCameraState::READY) {
        // fall back to a temporary texture on device removal (onDeviceRemoved), permission denial, or background interruption
        if (st == DeviceCameraState::CLOSED || st == DeviceCameraState::ERROR_ || st == DeviceCameraState::DENIED)
            _releaseDynamicSlot();
        return;
    }

    DeviceCameraFrameView frame{};
    if (g_engine_api.DeviceCamera_acquirePreviewFrame(&frame, (fun_gate::DeviceCameraFrameFlags)fun_gate::DeviceCameraFrame::RGBA) == false)
        return;  // no new frame

    if (frame.rgba == nullptr || frame.width == 0 || frame.height == 0)
        return;

    auto memory = _findGpuTaskMemory();
    if (memory == nullptr)
        return;

    bool const need_reserve =
               (has_dyn_tex_ == false)
            || (frame.width  != frame_width_)
            || (frame.height != frame_height_);

    if (need_reserve) {
        _releaseDynamicSlot();

        auto handle =
                g_engine_api.GpuTaskMemory_reserveDynamicTexture(
                    memory,
                    texture_key_.c_str(),
                    frame.width,
                    frame.height,
                    frame.rgba
                );
        if (handle.isValid() == false) {
            LOG_ERROR(
                    "DeviceCameraShared: reserveDynamicTexture failed '%s' (%ux%u)",
                    texture_key_.c_str(), frame.width, frame.height
            );
            return;
        }

        dyn_tex_handle_  = handle;
        has_dyn_tex_     = true;
        frame_width_     = frame.width;
        frame_height_    = frame.height;
        frame_index_     = frame.frame_index;
        tex_generation_ += 1;

        return;  // reserveDynamicTexture already uploaded initial_pixels for the first frame
    }


    auto dtex_updated =
            g_engine_api.GpuTaskMemory_updateDynamicTexture(
                memory,
                texture_key_hash_,
                frame.rgba,
                frame.width,
                frame.height
            );
    if (dtex_updated)
        frame_index_ = frame.frame_index;
#endif
}


bool DeviceCameraShared::requestHighResCapture () {
#ifndef NO_GRAPHICS
    if (is_open_ == false)
        return false;

    return g_engine_api.DeviceCamera_requestHighResCapture();
#else
    return false;
#endif
}


bool DeviceCameraShared::pollHighResCapture (DeviceCameraFrameView* out_frame, uint32_t flags) {
#ifndef NO_GRAPHICS
    return g_engine_api.DeviceCamera_pollHighResCapture(out_frame, flags);
#else
    return false;
#endif
}


GpuTaskMemoryHandle DeviceCameraShared::_findGpuTaskMemory () const {
#ifndef NO_GRAPHICS
    if (scene_ == nullptr)
        return nullptr;

    auto runner = scene_->gpu_task_runner();
    if (runner == nullptr)
        return nullptr;

    return g_engine_api.GpuTaskRunner_get_memory(runner);
#else
    return nullptr;
#endif
}


void DeviceCameraShared::_releaseDynamicSlot () {
#ifndef NO_GRAPHICS
    if (has_dyn_tex_ == false)
        return;

    auto memory = _findGpuTaskMemory();
    if (memory != nullptr)
        g_engine_api.GpuTaskMemory_releaseDynamicTexture(memory, texture_key_hash_);

    dyn_tex_handle_ = {};
    has_dyn_tex_    = false;
    frame_width_    = 0;
    frame_height_   = 0;
#endif
}


bool DeviceCamera::load (DeviceCameraShared* shared, DeviceCameraDef const* def) {

    if (shared == nullptr || def == nullptr)
        return false;

    shared_ = shared;

    on_frame_size_changed_ =
            (OnFrameSizeChangedFunc)fun_tree::CodeSetRegistry::getCode(
                def->on_frame_size_changed.path_hash, def->on_frame_size_changed.index
            );

    if (def->on_make_frame_size_changed_user_data.isValid()) {
        auto make_user_data_func =
                (OnMakeFrameSizeChangedUserDataFunc)fun_tree::CodeSetRegistry::getCode(
                    def->on_make_frame_size_changed_user_data.path_hash, def->on_make_frame_size_changed_user_data.index
                );
        on_frame_size_changed_user_data_ = make_user_data_func(this);
    }

    return true;
}


void DeviceCamera::bindViewTexture (GpuTextureHandle tex_handle, uint32_t tex_generation) {
#ifndef NO_GRAPHICS
    if (owner() == nullptr)
        return;

    auto scene = owner()->scene();
    if (scene == nullptr || scene->view_component_pool() == nullptr || tex_handle.isValid() == false)
        return;

    auto view = (ViewComponent*)g_engine_api.Pool_get(scene->view_component_pool(), owner()->entity());
    if (view == nullptr || view->texture_count == 0)
        return;

    if (is_view_bound_ == false) {
        original_tex_handle_ = view->texture_handles[0];
        is_view_bound_       = true;
    }

    view->texture_handles[0] = tex_handle;
    bound_tex_generation_    = tex_generation;


    uint32_t const w = frameWidth ();
    uint32_t const h = frameHeight();
    if (w > 0 && h > 0 && (w != notified_width_ || h != notified_height_)) {
        notified_width_  = w;
        notified_height_ = h;
        if (on_frame_size_changed_)
            on_frame_size_changed_(this, w, h, on_frame_size_changed_user_data_);
    }
#endif
}


void DeviceCamera::unbindViewTexture () {
#ifndef NO_GRAPHICS
    if (is_view_bound_ == false || owner() == nullptr)
        return;

    auto scene = owner()->scene();
    if (scene && scene->view_component_pool()) {
        auto view = (ViewComponent*)g_engine_api.Pool_get(scene->view_component_pool(), owner()->entity());
        if (view != nullptr && view->texture_count > 0 && original_tex_handle_.isValid())
            view->texture_handles[0] = original_tex_handle_;
    }

    original_tex_handle_  = {};
    is_view_bound_        = false;
    bound_tex_generation_ = 0;
    notified_width_       = 0;
    notified_height_      = 0;
#endif
}


void DeviceCamera::setOnFrameSizeChanged (
        OnFrameSizeChangedFunc func,
        void*                  user_data,
        bool                   fire_if_ready
) {
    on_frame_size_changed_           = func;
    on_frame_size_changed_user_data_ = user_data;

    if (fire_if_ready && func && is_view_bound_) {
        uint32_t const w = frameWidth ();
        uint32_t const h = frameHeight();
        if (w > 0 && h > 0) {
            notified_width_  = w;
            notified_height_ = h;
            func(this, w, h, user_data);
        }
    }
}


} // namespace fun_device_camera