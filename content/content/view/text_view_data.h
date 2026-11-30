#pragma once

#include <common/ecs/array.h>
#include <common/op/u32_string_op.h>

#include "./mtsdf_data_header.h"



namespace fun_gate {


struct TextViewData {
    MTSDFDataHeader mtsdf_header{ hashString64("TextView") };

    MTSDFFontResourceHandle font;
    ecs::StackArray<uint32_t> codepoints;
    float font_size;
    float space_scale;
    float line_height_scale;
    float advance_scale;
    float pivot[2];


    void setText (char const* text, uint32_t text_len) {
        codepoints.count = ecs::U32StringOp::convertUtf8ToUtf32(codepoints.ptr, text, text_len, codepoints.capacity);
    }
};


} // namespace fun_gate