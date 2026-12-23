#pragma once

#include <stdint.h>
#include <string>

#include <common/common_types.h>
#include <common/core/getset.h>
#include <common/device_camera_types.h>
#include <common/gpu_types.h>
#include <content/trait/trait.h>

#include "./_callback_types.h"



namespace fun_gate {
    class Object;
    class Scene;
}


namespace fun_device_camera {


struct DeviceCameraDef;


class DeviceCameraShared {
public: // get/set
    GETTER(bool                      , is_open       )
    GETTER(bool                      , has_dyn_tex   )
    GETTER(uint32_t                  , frame_width   )
    GETTER(uint32_t                  , frame_height  )
    GETTER(uint64_t                  , frame_index   )
    GETTER(fun_gate::GpuTextureHandle, dyn_tex_handle)
    GETTER(uint32_t                  , tex_generation)

    fun_gate::DeviceCameraState state () const;


public: // methods
    DeviceCameraShared  () = default;
    ~DeviceCameraShared ();

    DeviceCameraShared (DeviceCameraShared const&) = delete;
    DeviceCameraShared& operator= (DeviceCameraShared const&) = delete;

    bool load (fun_gate::Scene* scene, DeviceCameraDef const* def);

    bool open  ();
    void close ();
    void update ();
    void shutdown ();

    bool requestHighResCapture ();
    bool pollHighResCapture (
            fun_gate::DeviceCameraFrameView* out_frame,
            uint32_t flags=(fun_gate::DeviceCameraFrameFlags)fun_gate::DeviceCameraFrame::GRAY
    );


private: // vars
    fun_gate::Scene*             scene_ = nullptr;

    fun_gate::DeviceCameraFacing facing_            = fun_gate::DeviceCameraFacing::BACK;
    uint32_t                     preferred_width_   = 1920;
    uint32_t                     preferred_height_  = 1080;
    uint32_t                     preferred_fps_     = 30;
    std::string                  device_name_hint_;
    std::string                  texture_key_;
    fun_gate::StringHash64       texture_key_hash_ = 0;

    bool                         is_open_       = false;
    bool                         has_dyn_tex_   = false;

    uint32_t                     frame_width_  = 0;
    uint32_t                     frame_height_ = 0;
    uint64_t                     frame_index_  = 0;

    fun_gate::GpuTextureHandle   dyn_tex_handle_{};
    uint32_t                     tex_generation_ = 0;

    double                       last_updated_time_ = -1.0;


private: // methods
    fun_gate::GpuTaskMemoryHandle _findGpuTaskMemory () const;
    void _releaseDynamicSlot ();
};


class DeviceCamera : public fun_gate::Trait {
public: // static
    static constexpr fun_gate::TraitTypeHash kTypeHash = fun_gate::hashString64("DeviceCamera");


public: // get/set
    GETTER_SETTER(DeviceCameraShared*, shared)
    GETTER(bool, is_view_bound )
    GETTER(uint32_t, bound_tex_generation)

    fun_gate::DeviceCameraState state () const {
        return shared_? shared_->state() : fun_gate::DeviceCameraState::CLOSED;
    }
    bool     isOpen      () const { return shared_? shared_->is_open()       : false; }
    uint32_t frameWidth  () const { return shared_? shared_->frame_width()   : 0;     }
    uint32_t frameHeight () const { return shared_? shared_->frame_height()  : 0;     }
    uint64_t frameIndex  () const { return shared_? shared_->frame_index()   : 0;     }


public: // methods
    DeviceCamera () = default;

    fun_gate::TraitTypeHash type_hash () const override { return kTypeHash; }

    bool load (DeviceCameraShared* shared, DeviceCameraDef const* def);

    bool open  () { return shared_? shared_->open() : false; }
    void close () {
        unbindViewTexture();
        if (shared_)
            shared_->close();
    }

    bool requestHighResCapture () {
        return shared_? shared_->requestHighResCapture() : false;
    }
    bool pollHighResCapture (
            fun_gate::DeviceCameraFrameView* out_frame,
            uint32_t flags=(fun_gate::DeviceCameraFrameFlags)fun_gate::DeviceCameraFrame::GRAY
    ) {
        return shared_? shared_->pollHighResCapture(out_frame, flags) : false;
    }

    void bindViewTexture   (fun_gate::GpuTextureHandle tex_handle, uint32_t tex_generation);
    void unbindViewTexture ();

    void setOnFrameSizeChanged (
            OnFrameSizeChangedFunc func,
            void*                  user_data     = nullptr,
            bool                   fire_if_ready = true
    );


private: // vars
    DeviceCameraShared*        shared_               = nullptr;
    fun_gate::GpuTextureHandle original_tex_handle_{};
    bool                       is_view_bound_        = false;
    uint32_t                   bound_tex_generation_ = 0;

    OnFrameSizeChangedFunc on_frame_size_changed_           = nullptr;
    void*                  on_frame_size_changed_user_data_ = nullptr;
    uint32_t               notified_width_                  = 0;
    uint32_t               notified_height_                 = 0;
};


} // namespace fun_device_camera