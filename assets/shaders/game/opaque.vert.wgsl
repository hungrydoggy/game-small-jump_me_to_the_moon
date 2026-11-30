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

struct gl_PerVertex {
    @builtin(position) gl_Position: vec4<f32>,
    gl_PointSize: f32,
    gl_ClipDistance: array<f32, 1>,
    gl_CullDistance: array<f32, 1>,
}

struct GlobalData {
    window_width: u32,
    window_height: u32,
    screen_width: u32,
    screen_height: u32,
    projview_mat: mat4x4<f32>,
    inv_proj_mat: mat4x4<f32>,
}

struct VertexOutput {
    @builtin(position) gl_Position: vec4<f32>,
    @location(0) member: vec2<f32>,
    @location(1) @interpolate(flat) member_1: u32,
}

var<private> i_position_1: vec3<f32>;
var<private> i_obj_idx_1: u32;
@group(1) @binding(0) 
var<storage> obj_buff: ObjectBuffer;
var<private> unnamed: gl_PerVertex = gl_PerVertex(vec4<f32>(0f, 0f, 0f, 1f), 1f, array<f32, 1>(), array<f32, 1>());
@group(0) @binding(0) 
var<uniform> global_data: GlobalData;
var<private> o_st: vec2<f32>;
var<private> i_st_1: vec2<f32>;
var<private> o_obj_idx: u32;
@group(1) @binding(1) 
var sampler_0_: sampler;
@group(1) @binding(2) 
var sampler_1_: sampler;
@group(1) @binding(3) 
var sampler_2_: sampler;
@group(1) @binding(4) 
var sampler_3_: sampler;
@group(1) @binding(5) 
var texture_array: texture_2d_array<f32>;

fn _computePrjPos_u0028_struct_u002d_ObjectData_u002d_mf44_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf2_u002d_vf2_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_f1_u002d_f1_u002d_f1_u002d_f11_u003b_mf44_u003b(obj_data: ObjectData, projview_mat: mat4x4<f32>) -> vec4<f32> {
    let _e41 = i_position_1;
    return ((projview_mat * obj_data.transform) * vec4<f32>(_e41.x, _e41.y, _e41.z, 1f));
}

fn main_1() {
    var obj_idx: u32;
    var obj_data_1: ObjectData;

    let _e39 = i_obj_idx_1;
    obj_idx = _e39;
    let _e40 = obj_idx;
    let _e43 = obj_buff.data[_e40];
    obj_data_1.transform = _e43.transform;
    obj_data_1.tex_rect = _e43.tex_rect;
    obj_data_1.color_scale = _e43.color_scale;
    obj_data_1.custom_vec4_0_ = _e43.custom_vec4_0_;
    obj_data_1.custom_vec4_1_ = _e43.custom_vec4_1_;
    obj_data_1.custom_vec2_0_ = _e43.custom_vec2_0_;
    obj_data_1.custom_vec2_1_ = _e43.custom_vec2_1_;
    obj_data_1.index_count = _e43.index_count;
    obj_data_1.first_index = _e43.first_index;
    obj_data_1.vertex_count = _e43.vertex_count;
    obj_data_1.first_vertex = _e43.first_vertex;
    obj_data_1.dst_index_offset = _e43.dst_index_offset;
    obj_data_1.dst_vertex_offset = _e43.dst_vertex_offset;
    obj_data_1.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex = _e43.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    obj_data_1.custom_float_0_ = _e43.custom_float_0_;
    obj_data_1.custom_float_1_ = _e43.custom_float_1_;
    obj_data_1.custom_float_2_ = _e43.custom_float_2_;
    obj_data_1.custom_float_3_ = _e43.custom_float_3_;
    let _e80 = obj_data_1;
    let _e82 = global_data.projview_mat;
    let _e83 = _computePrjPos_u0028_struct_u002d_ObjectData_u002d_mf44_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf4_u002d_vf2_u002d_vf2_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_u1_u002d_f1_u002d_f1_u002d_f1_u002d_f11_u003b_mf44_u003b(_e80, _e82);
    unnamed.gl_Position = _e83;
    let _e85 = i_st_1;
    o_st = _e85;
    let _e86 = obj_idx;
    o_obj_idx = _e86;
    return;
}

@vertex 
fn main(@location(0) i_position: vec3<f32>, @location(2) i_obj_idx: u32, @location(1) i_st: vec2<f32>) -> VertexOutput {
    i_position_1 = i_position;
    i_obj_idx_1 = i_obj_idx;
    i_st_1 = i_st;
    main_1();
    let _e11 = unnamed.gl_Position.y;
    unnamed.gl_Position.y = -(_e11);
    let _e13 = unnamed.gl_Position;
    let _e14 = o_st;
    let _e15 = o_obj_idx;
    return VertexOutput(_e13, _e14, _e15);
}
