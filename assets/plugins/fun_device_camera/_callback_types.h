#pragma once

#include <stdint.h>



namespace fun_device_camera {


struct DeviceCamera;


using OnFrameSizeChangedFunc =
        void (*) (
            DeviceCamera* self,
            uint32_t      width,
            uint32_t      height,
            void*         user_data
        );
using OnMakeFrameSizeChangedUserDataFunc = void* (*) (DeviceCamera* self);


} // namespace fun_device_camera