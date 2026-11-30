#pragma once

#include <common/common_types.h>



namespace fun_gate {


struct MTSDFDataHeader {
    StringHash64 type_hash;

    float basic_font_resolution_scale;
    float msdf_pixel_range;

    float outline_width = 0.f;  // ratio to size
    float shadow_spread = 0.f;  // ratio to size
    float shadow_uv_offset[2] { 0, 0 }; // ratio to size
    float outline_color[4] { 0, 0, 0, 1 };
    float shadow_color [4] { 0, 0, 0, 1 };
};


} // namespace fun_gate