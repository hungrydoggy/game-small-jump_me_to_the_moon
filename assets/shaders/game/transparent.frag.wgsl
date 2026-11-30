struct ObjectData {
    transform: mat4x4<f32>,
    tex_rect: vec4<f32>,
    color_scale: vec4<f32>,
    custom_vec4_0_: vec4<f32>,
    custom_vec4_1_: vec4<f32>,
    custom_vec2_0_: vec2<f32>,
    custom_vec2_1_: vec2<f32>,
    index_count: u32,
    first_index: u32,
    vertex_count: u32,
    first_vertex: u32,
    dst_index_offset: u32,
    dst_vertex_offset: u32,
    bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex: u32,
    custom_float_0_: f32,
    custom_float_1_: f32,
    custom_float_2_: f32,
    custom_float_3_: f32,
}

struct ObjectBuffer {
    data: array<ObjectData>,
}

struct GlobalData {
    window_width: u32,
    window_height: u32,
    screen_width: u32,
    screen_height: u32,
    projview_mat: mat4x4<f32>,
    inv_proj_mat: mat4x4<f32>,
}

@group(1) @binding(5) 
var texture_array: texture_2d_array<f32>;
@group(1) @binding(1) 
var sampler_0_: sampler;
@group(1) @binding(2) 
var sampler_1_: sampler;
@group(1) @binding(3) 
var sampler_2_: sampler;
@group(1) @binding(4) 
var sampler_3_: sampler;
var<private> i_st_3: vec2<f32>;
@group(1) @binding(0) 
var<storage> obj_buff: ObjectBuffer;
var<private> i_obj_idx_1: u32;
var<private> o_color: vec4<f32>;
@group(0) @binding(0) 
var<uniform> global_data: GlobalData;

fn _sampleTextureGrad_u0028_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b(tex_idx: ptr<function, u32>, sam_idx: ptr<function, u32>, uv: ptr<function, vec2<f32>>, uv_dx: ptr<function, vec2<f32>>, uv_dy: ptr<function, vec2<f32>>) -> vec4<f32> {
    var sample_coord: vec3<f32>;

    let _e53 = (*uv);
    let _e54 = (*tex_idx);
    sample_coord = vec3<f32>(_e53.x, _e53.y, f32(_e54));
    let _e59 = (*sam_idx);
    switch bitcast<i32>(_e59) {
        case 0: {
            let _e70 = sample_coord;
            let _e71 = (*uv_dx);
            let _e72 = (*uv_dy);
            let _e78 = textureSampleGrad(texture_array, sampler_0_, vec2<f32>(_e70.x, _e70.y), i32(_e70.z), _e71, _e72);
            return _e78;
        }
        case 1: {
            let _e79 = sample_coord;
            let _e80 = (*uv_dx);
            let _e81 = (*uv_dy);
            let _e87 = textureSampleGrad(texture_array, sampler_1_, vec2<f32>(_e79.x, _e79.y), i32(_e79.z), _e80, _e81);
            return _e87;
        }
        case 2: {
            let _e88 = sample_coord;
            let _e89 = (*uv_dx);
            let _e90 = (*uv_dy);
            let _e96 = textureSampleGrad(texture_array, sampler_2_, vec2<f32>(_e88.x, _e88.y), i32(_e88.z), _e89, _e90);
            return _e96;
        }
        case 3: {
            let _e97 = sample_coord;
            let _e98 = (*uv_dx);
            let _e99 = (*uv_dy);
            let _e105 = textureSampleGrad(texture_array, sampler_3_, vec2<f32>(_e97.x, _e97.y), i32(_e97.z), _e98, _e99);
            return _e105;
        }
        default: {
            let _e61 = sample_coord;
            let _e62 = (*uv_dx);
            let _e63 = (*uv_dy);
            let _e69 = textureSampleGrad(texture_array, sampler_0_, vec2<f32>(_e61.x, _e61.y), i32(_e61.z), _e62, _e63);
            return _e69;
        }
    }
}

fn _computeColor_withMTSDF_u0028_struct_u002d_ObjectData_u002d_mf44_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf2_u002d_vf2_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_f1_u002d_f1_u002d_f1_u002d_f11_u003b_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b(obj_data: ObjectData, tex_idx_1: u32, sam_idx_1: u32, i_st_1: vec2<f32>, st_dx: vec2<f32>, st_dy: vec2<f32>) -> vec4<f32> {
    var uv_1: vec2<f32>;
    var uv_dx_1: vec2<f32>;
    var uv_dy_1: vec2<f32>;
    var tex_color: vec4<f32>;
    var param: u32;
    var param_1: u32;
    var param_2: vec2<f32>;
    var param_3: vec2<f32>;
    var param_4: vec2<f32>;
    var msdf: vec3<f32>;
    var true_sdf: f32;
    var sharp_dist: f32;
    var unit_range: vec2<f32>;
    var screen_tex_size: vec2<f32>;
    var screen_px_range: f32;
    var aa_width: f32;
    var base_alpha: f32;
    var base_color: vec4<f32>;
    var outline_thickness: f32;
    var outline_threshold: f32;
    var outline_alpha: f32;
    var outline_color_val: vec4<f32>;
    var outline_color: vec4<f32>;
    var shadow_uv: vec2<f32>;
    var true_sdf_shadow: f32;
    var param_5: u32;
    var param_6: u32;
    var param_7: vec2<f32>;
    var param_8: vec2<f32>;
    var param_9: vec2<f32>;
    var shadow_thickness: f32;
    var shadow_threshold: f32;
    var shadow_alpha: f32;
    var shadow_color_val: vec4<f32>;
    var shadow_color: vec4<f32>;
    var final_color: vec4<f32>;

    uv_1 = ((i_st_1 * obj_data.tex_rect.zw) + obj_data.tex_rect.xy);
    uv_dx_1 = (st_dx * obj_data.tex_rect.zw);
    uv_dy_1 = (st_dy * obj_data.tex_rect.zw);
    param = tex_idx_1;
    param_1 = sam_idx_1;
    let _e101 = uv_1;
    param_2 = _e101;
    let _e102 = uv_dx_1;
    param_3 = _e102;
    let _e103 = uv_dy_1;
    param_4 = _e103;
    let _e104 = _sampleTextureGrad_u0028_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b((&param), (&param_1), (&param_2), (&param_3), (&param_4));
    tex_color = _e104;
    let _e105 = tex_color;
    msdf = _e105.xyz;
    let _e108 = tex_color[3u];
    true_sdf = _e108;
    let _e110 = msdf[0u];
    let _e112 = msdf[1u];
    let _e115 = msdf[0u];
    let _e117 = msdf[1u];
    let _e120 = msdf[2u];
    sharp_dist = max(min(_e110, _e112), min(max(_e115, _e117), _e120));
    let _e125 = textureDimensions(texture_array, 0i);
    unit_range = (vec2(obj_data.custom_float_2_) / vec2<f32>(vec2<i32>(_e125).xy));
    let _e130 = uv_dx_1;
    let _e132 = uv_dy_1;
    screen_tex_size = (vec2<f32>(1f, 1f) / max((abs(_e130) + abs(_e132)), vec2<f32>(0.000001f, 0.000001f)));
    let _e137 = unit_range;
    let _e138 = screen_tex_size;
    screen_px_range = max((0.5f * dot(_e137, _e138)), 1f);
    let _e142 = screen_px_range;
    aa_width = clamp((0.5f / _e142), 0.001f, 0.25f);
    let _e145 = aa_width;
    let _e147 = aa_width;
    let _e149 = sharp_dist;
    base_alpha = smoothstep((0.5f - _e145), (0.5f + _e147), _e149);
    let _e155 = base_alpha;
    let _e157 = (obj_data.color_scale.xyz * (obj_data.color_scale.w * _e155));
    let _e160 = base_alpha;
    base_color = vec4<f32>(_e157.x, _e157.y, _e157.z, (obj_data.color_scale.w * _e160));
    outline_thickness = ((obj_data.custom_float_0_ / obj_data.custom_float_3_) * 0.5f);
    let _e170 = aa_width;
    let _e171 = outline_thickness;
    outline_threshold = max(_e170, (0.5f - _e171));
    let _e174 = outline_threshold;
    let _e175 = aa_width;
    let _e177 = outline_threshold;
    let _e178 = aa_width;
    let _e180 = sharp_dist;
    outline_alpha = smoothstep((_e174 - _e175), (_e177 + _e178), _e180);
    let _e182 = base_alpha;
    let _e184 = outline_alpha;
    outline_alpha = (_e184 * (1f - _e182));
    outline_color_val = obj_data.custom_vec4_0_;
    let _e187 = outline_color_val;
    let _e190 = outline_color_val[3u];
    let _e191 = outline_alpha;
    let _e193 = (_e187.xyz * (_e190 * _e191));
    let _e195 = outline_color_val[3u];
    let _e196 = outline_alpha;
    outline_color = vec4<f32>(_e193.x, _e193.y, _e193.z, (_e195 * _e196));
    shadow_uv = (((i_st_1 - obj_data.custom_vec2_0_) * obj_data.tex_rect.zw) + obj_data.tex_rect.xy);
    param_5 = tex_idx_1;
    param_6 = sam_idx_1;
    let _e210 = shadow_uv;
    param_7 = _e210;
    let _e211 = uv_dx_1;
    param_8 = _e211;
    let _e212 = uv_dy_1;
    param_9 = _e212;
    let _e213 = _sampleTextureGrad_u0028_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b((&param_5), (&param_6), (&param_7), (&param_8), (&param_9));
    true_sdf_shadow = _e213.w;
    shadow_thickness = ((obj_data.custom_float_1_ / obj_data.custom_float_3_) * 0.5f);
    let _e219 = shadow_thickness;
    shadow_threshold = max(0f, (0.5f - _e219));
    let _e222 = shadow_threshold;
    let _e223 = true_sdf_shadow;
    shadow_alpha = smoothstep(_e222, 0.5f, _e223);
    shadow_color_val = obj_data.custom_vec4_1_;
    let _e226 = shadow_color_val;
    let _e229 = shadow_color_val[3u];
    let _e230 = shadow_alpha;
    let _e232 = (_e226.xyz * (_e229 * _e230));
    let _e234 = shadow_color_val[3u];
    let _e235 = shadow_alpha;
    shadow_color = vec4<f32>(_e232.x, _e232.y, _e232.z, (_e234 * _e235));
    let _e241 = shadow_color;
    final_color = _e241;
    let _e242 = outline_color;
    let _e243 = final_color;
    let _e245 = outline_color[3u];
    final_color = (_e242 + (_e243 * (1f - _e245)));
    let _e249 = base_color;
    let _e250 = final_color;
    let _e252 = base_color[3u];
    final_color = (_e249 + (_e250 * (1f - _e252)));
    let _e256 = final_color;
    return _e256;
}

fn _computeColor_u0028_struct_u002d_ObjectData_u002d_mf44_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf2_u002d_vf2_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_f1_u002d_f1_u002d_f1_u002d_f11_u003b_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b(obj_data_1: ObjectData, tex_idx_2: u32, sam_idx_2: u32, i_st_2: vec2<f32>, st_dx_1: vec2<f32>, st_dy_1: vec2<f32>) -> vec4<f32> {
    var uv_2: vec2<f32>;
    var uv_dx_2: vec2<f32>;
    var uv_dy_2: vec2<f32>;
    var tex_color_1: vec4<f32>;
    var param_10: u32;
    var param_11: u32;
    var param_12: vec2<f32>;
    var param_13: vec2<f32>;
    var param_14: vec2<f32>;

    uv_2 = ((i_st_2 * obj_data_1.tex_rect.zw) + obj_data_1.tex_rect.xy);
    uv_dx_2 = (st_dx_1 * obj_data_1.tex_rect.zw);
    uv_dy_2 = (st_dy_1 * obj_data_1.tex_rect.zw);
    param_10 = tex_idx_2;
    param_11 = sam_idx_2;
    let _e74 = uv_2;
    param_12 = _e74;
    let _e75 = uv_dx_2;
    param_13 = _e75;
    let _e76 = uv_dy_2;
    param_14 = _e76;
    let _e77 = _sampleTextureGrad_u0028_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b((&param_10), (&param_11), (&param_12), (&param_13), (&param_14));
    tex_color_1 = _e77;
    let _e78 = tex_color_1;
    return (_e78 * obj_data_1.color_scale);
}

fn main_1() {
    var st_dx_2: vec2<f32>;
    var st_dy_2: vec2<f32>;
    var obj_data_2: ObjectData;
    var tex_idx_3: u32;
    var sam_idx_3: u32;
    var is_sdf: bool;
    var final_color_1: vec4<f32>;

    let _e54 = i_st_3;
    let _e55 = dpdx(_e54);
    st_dx_2 = _e55;
    let _e56 = i_st_3;
    let _e57 = dpdy(_e56);
    st_dy_2 = _e57;
    let _e58 = i_obj_idx_1;
    let _e61 = obj_buff.data[_e58];
    obj_data_2.transform = _e61.transform;
    obj_data_2.tex_rect = _e61.tex_rect;
    obj_data_2.color_scale = _e61.color_scale;
    obj_data_2.custom_vec4_0_ = _e61.custom_vec4_0_;
    obj_data_2.custom_vec4_1_ = _e61.custom_vec4_1_;
    obj_data_2.custom_vec2_0_ = _e61.custom_vec2_0_;
    obj_data_2.custom_vec2_1_ = _e61.custom_vec2_1_;
    obj_data_2.index_count = _e61.index_count;
    obj_data_2.first_index = _e61.first_index;
    obj_data_2.vertex_count = _e61.vertex_count;
    obj_data_2.first_vertex = _e61.first_vertex;
    obj_data_2.dst_index_offset = _e61.dst_index_offset;
    obj_data_2.dst_vertex_offset = _e61.dst_vertex_offset;
    obj_data_2.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex = _e61.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    obj_data_2.custom_float_0_ = _e61.custom_float_0_;
    obj_data_2.custom_float_1_ = _e61.custom_float_1_;
    obj_data_2.custom_float_2_ = _e61.custom_float_2_;
    obj_data_2.custom_float_3_ = _e61.custom_float_3_;
    let _e99 = obj_data_2.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    tex_idx_3 = (_e99 & 7u);
    let _e102 = obj_data_2.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    sam_idx_3 = ((_e102 >> bitcast<u32>(3i)) & 7u);
    let _e107 = obj_data_2.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    is_sdf = (((_e107 >> bitcast<u32>(6i)) & 1u) == 1u);
    let _e112 = is_sdf;
    if (_e112 == false) {
        let _e114 = obj_data_2;
        let _e115 = tex_idx_3;
        let _e116 = sam_idx_3;
        let _e117 = i_st_3;
        let _e118 = st_dx_2;
        let _e119 = st_dy_2;
        let _e120 = _computeColor_u0028_struct_u002d_ObjectData_u002d_mf44_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf2_u002d_vf2_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_f1_u002d_f1_u002d_f1_u002d_f11_u003b_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b(_e114, _e115, _e116, _e117, _e118, _e119);
        final_color_1 = _e120;
    } else {
        let _e121 = obj_data_2;
        let _e122 = tex_idx_3;
        let _e123 = sam_idx_3;
        let _e124 = i_st_3;
        let _e125 = st_dx_2;
        let _e126 = st_dy_2;
        let _e127 = _computeColor_withMTSDF_u0028_struct_u002d_ObjectData_u002d_mf44_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf2_u002d_vf2_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_f1_u002d_f1_u002d_f1_u002d_f11_u003b_u1_u003b_u1_u003b_vf2_u003b_vf2_u003b_vf2_u003b(_e121, _e122, _e123, _e124, _e125, _e126);
        final_color_1 = _e127;
    }
    let _e129 = final_color_1[3u];
    if (_e129 < 0.004f) {
        discard;
    }
    let _e131 = final_color_1;
    o_color = _e131;
    return;
}

@fragment 
fn main(@location(0) i_st: vec2<f32>, @location(1) @interpolate(flat) i_obj_idx: u32) -> @location(0) vec4<f32> {
    i_st_3 = i_st;
    i_obj_idx_1 = i_obj_idx;
    main_1();
    let _e5 = o_color;
    return _e5;
}
