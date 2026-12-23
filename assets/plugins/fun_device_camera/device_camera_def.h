#pragma once

#include <stdint.h>

#include <common/common_types.h>
#include <common/device_camera_types.h>
#include <def/common/trait_def_header.h>
#include <def/core/code_call_info_def.h>
#include <def/core/rel_string.h>



namespace fun_device_camera {


struct DeviceCameraDef {
    fun_gate::TraitDefHeader header{ fun_gate::hashString64("DeviceCamera") };

    fun_gate::DeviceCameraFacing facing           = fun_gate::DeviceCameraFacing::BACK;
    uint32_t                     preferred_width  = 1920;
    uint32_t                     preferred_height = 1080;
    uint32_t                     preferred_fps    = 30;

    fun_gate::RelString device_name_hint;
    fun_gate::RelString texture_key;

    fun_gate::CodeCallInfoDef on_frame_size_changed;
    fun_gate::CodeCallInfoDef on_make_frame_size_changed_user_data;

    bool auto_open = true;
};


} // namespace fun_device_camera