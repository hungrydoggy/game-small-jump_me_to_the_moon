struct Config {
    projview_mat: mat4x4<f32>,
    object_count: u32,
    opaque_object_count: u32,
    opaque_index_count: u32,
    transparent_index_count: u32,
}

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

struct VertexData {
    position: vec3<f32>,
    st: vec2<f32>,
    object_idx: u32,
}

struct DynamicVertexBuffer {
    vertices: array<VertexData>,
}

struct RefVertexBuffer {
    vertices: array<VertexData>,
}

struct DynamicIndexBuffer {
    indices: array<u32>,
}

struct RefIndexBuffer {
    indices: array<u32>,
}

struct DrawCommand {
    index_count: u32,
    instance_count: u32,
    first_index: u32,
    vertex_offset: i32,
    first_instance: u32,
}

struct OpaqueDrawCommandBuffer {
    cmd: DrawCommand,
}

struct TransparentDrawCommandBuffer {
    cmd: DrawCommand,
}

var<private> gl_GlobalInvocationID_1: vec3<u32>;
@group(0) @binding(0) 
var<uniform> config: Config;
@group(0) @binding(1) 
var<storage> obj_buff: ObjectBuffer;
@group(0) @binding(4) 
var<storage, read_write> dynamic_vertex_buff: DynamicVertexBuffer;
@group(0) @binding(2) 
var<storage> ref_vertex_buff: RefVertexBuffer;
@group(0) @binding(5) 
var<storage, read_write> dynamic_index_buff: DynamicIndexBuffer;
@group(0) @binding(3) 
var<storage> ref_index_buff: RefIndexBuffer;
@group(1) @binding(0) 
var<storage, read_write> opaque_draw_cmd_buffer: OpaqueDrawCommandBuffer;
@group(1) @binding(1) 
var<storage, read_write> transparent_draw_cmd_buffer: TransparentDrawCommandBuffer;

fn main_1() {
    var obj_idx: u32;
    var obj_data: ObjectData;
    var vi: u32;
    var ii: u32;

    let _e37 = gl_GlobalInvocationID_1[0u];
    obj_idx = _e37;
    let _e38 = obj_idx;
    let _e40 = config.object_count;
    if (_e38 >= min(_e40, 2560u)) {
        return;
    }
    let _e43 = obj_idx;
    let _e46 = obj_buff.data[_e43];
    obj_data.transform = _e46.transform;
    obj_data.tex_rect = _e46.tex_rect;
    obj_data.color_scale = _e46.color_scale;
    obj_data.custom_vec4_0_ = _e46.custom_vec4_0_;
    obj_data.custom_vec4_1_ = _e46.custom_vec4_1_;
    obj_data.custom_vec2_0_ = _e46.custom_vec2_0_;
    obj_data.custom_vec2_1_ = _e46.custom_vec2_1_;
    obj_data.index_count = _e46.index_count;
    obj_data.first_index = _e46.first_index;
    obj_data.vertex_count = _e46.vertex_count;
    obj_data.first_vertex = _e46.first_vertex;
    obj_data.dst_index_offset = _e46.dst_index_offset;
    obj_data.dst_vertex_offset = _e46.dst_vertex_offset;
    obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex = _e46.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    obj_data.custom_float_0_ = _e46.custom_float_0_;
    obj_data.custom_float_1_ = _e46.custom_float_1_;
    obj_data.custom_float_2_ = _e46.custom_float_2_;
    obj_data.custom_float_3_ = _e46.custom_float_3_;
    vi = 0u;
    loop {
        let _e83 = vi;
        let _e85 = obj_data.vertex_count;
        if (_e83 < _e85) {
            let _e87 = vi;
            let _e89 = obj_data.dst_vertex_offset;
            let _e91 = vi;
            let _e93 = obj_data.first_vertex;
            let _e97 = ref_vertex_buff.vertices[(_e91 + _e93)];
            dynamic_vertex_buff.vertices[(_e87 + _e89)] = _e97;
            let _e100 = vi;
            let _e102 = obj_data.dst_vertex_offset;
            let _e104 = obj_idx;
            dynamic_vertex_buff.vertices[(_e100 + _e102)].object_idx = _e104;
            continue;
        } else {
            break;
        }
        continuing {
            let _e108 = vi;
            vi = (_e108 + bitcast<u32>(1i));
        }
    }
    ii = 0u;
    loop {
        let _e111 = ii;
        let _e113 = obj_data.index_count;
        if (_e111 < _e113) {
            let _e115 = ii;
            let _e117 = obj_data.dst_index_offset;
            let _e119 = ii;
            let _e121 = obj_data.first_index;
            let _e125 = ref_index_buff.indices[(_e119 + _e121)];
            let _e127 = obj_data.dst_vertex_offset;
            dynamic_index_buff.indices[(_e115 + _e117)] = (_e125 + _e127);
            continue;
        } else {
            break;
        }
        continuing {
            let _e131 = ii;
            ii = (_e131 + bitcast<u32>(1i));
        }
    }
    let _e134 = obj_idx;
    if (_e134 == 0u) {
        let _e137 = config.opaque_index_count;
        opaque_draw_cmd_buffer.cmd.index_count = _e137;
        opaque_draw_cmd_buffer.cmd.instance_count = 1u;
        opaque_draw_cmd_buffer.cmd.first_index = 0u;
        opaque_draw_cmd_buffer.cmd.vertex_offset = 0i;
        opaque_draw_cmd_buffer.cmd.first_instance = 0u;
        let _e149 = config.transparent_index_count;
        transparent_draw_cmd_buffer.cmd.index_count = _e149;
        transparent_draw_cmd_buffer.cmd.instance_count = 1u;
        let _e155 = config.opaque_index_count;
        transparent_draw_cmd_buffer.cmd.first_index = _e155;
        transparent_draw_cmd_buffer.cmd.vertex_offset = 0i;
        transparent_draw_cmd_buffer.cmd.first_instance = 0u;
    }
    return;
}

@compute @workgroup_size(256, 1, 1) 
fn main(@builtin(global_invocation_id) gl_GlobalInvocationID: vec3<u32>) {
    gl_GlobalInvocationID_1 = gl_GlobalInvocationID;
    main_1();
}
