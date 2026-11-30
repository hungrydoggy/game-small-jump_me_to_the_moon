#pragma once

#include <common/gpu_types.h>

#include "./view_data_base.h"



namespace fun_gate {

struct NinePatchViewData {
    StringHash64 type_hash = hashString64("NinePatchView");

    float base_size    [2];
    float size         [2];
    float max_size     [2];
    float center_region[4];
    float pivot        [2];
    StretchOption l_stretch_option;
    StretchOption r_stretch_option;
    StretchOption t_stretch_option;
    StretchOption b_stretch_option;
    StretchOption c_stretch_options[2];
    GpuSamplerHandle samplers[9];  // lt t rt
                                   // l  c r
                                   // lb b rb
};


} // namespace fun_gate
