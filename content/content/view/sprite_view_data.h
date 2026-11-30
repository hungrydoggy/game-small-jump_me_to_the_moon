#pragma once

#include <common/gpu_types.h>

#include "./view_data_base.h"



namespace fun_gate {


struct SpriteCellData {
    uint16_t duration_frm;

    GpuTextureHandle texture_handle;
    GpuSamplerHandle sampler_handle;
    float            image_size  [2];
    float            pivot       [2];
    StringHash64     material_hash;
};

struct SpriteViewData {
    StringHash64 type_hash = hashString64("SpriteView");

    Object* owner;

    uint16_t repeat_count;
    ecs::Array<SpriteCellData> cells;

    int16_t cur_cell_idx = 0;
    int16_t cur_repeat_idx = 0;
    int16_t cur_frame_idx = 0;
    float elapsed_frame_time = 0.f;
    bool is_start_frame = true;
};


} // namespace fun_gate
