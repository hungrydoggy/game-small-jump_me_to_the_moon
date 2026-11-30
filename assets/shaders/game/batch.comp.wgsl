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

    let _e36 = gl_GlobalInvocationID_1[0u];
    obj_idx = _e36;
    let _e37 = obj_idx;
    let _e39 = config.object_count;
    if (_e37 >= min(_e39, 2560u)) {
        return;
    }
    let _e42 = obj_idx;
    let _e45 = obj_buff.data[_e42];
    obj_data.transform = _e45.transform;
    obj_data.tex_rect = _e45.tex_rect;
    obj_data.color_scale = _e45.color_scale;
    obj_data.custom_vec4_0_ = _e45.custom_vec4_0_;
    obj_data.custom_vec4_1_ = _e45.custom_vec4_1_;
    obj_data.custom_vec2_0_ = _e45.custom_vec2_0_;
    obj_data.custom_vec2_1_ = _e45.custom_vec2_1_;
    obj_data.index_count = _e45.index_count;
    obj_data.first_index = _e45.first_index;
    obj_data.vertex_count = _e45.vertex_count;
    obj_data.first_vertex = _e45.first_vertex;
    obj_data.dst_index_offset = _e45.dst_index_offset;
    obj_data.dst_vertex_offset = _e45.dst_vertex_offset;
    obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex = _e45.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;
    obj_data.custom_float_0_ = _e45.custom_float_0_;
    obj_data.custom_float_1_ = _e45.custom_float_1_;
    obj_data.custom_float_2_ = _e45.custom_float_2_;
    vi = 0u;
    loop {
        let _e80 = vi;
        let _e82 = obj_data.vertex_count;
        if (_e80 < _e82) {
            let _e84 = vi;
            let _e86 = obj_data.dst_vertex_offset;
            let _e88 = vi;
            let _e90 = obj_data.first_vertex;
            let _e94 = ref_vertex_buff.vertices[(_e88 + _e90)];
            dynamic_vertex_buff.vertices[(_e84 + _e86)] = _e94;
            let _e97 = vi;
            let _e99 = obj_data.dst_vertex_offset;
            let _e101 = obj_idx;
            dynamic_vertex_buff.vertices[(_e97 + _e99)].object_idx = _e101;
            continue;
        } else {
            break;
        }
        continuing {
            let _e105 = vi;
            vi = (_e105 + bitcast<u32>(1i));
        }
    }
    ii = 0u;
    loop {
        let _e108 = ii;
        let _e110 = obj_data.index_count;
        if (_e108 < _e110) {
            let _e112 = ii;
            let _e114 = obj_data.dst_index_offset;
            let _e116 = ii;
            let _e118 = obj_data.first_index;
            let _e122 = ref_index_buff.indices[(_e116 + _e118)];
            let _e124 = obj_data.dst_vertex_offset;
            dynamic_index_buff.indices[(_e112 + _e114)] = (_e122 + _e124);
            continue;
        } else {
            break;
        }
        continuing {
            let _e128 = ii;
            ii = (_e128 + bitcast<u32>(1i));
        }
    }
    let _e131 = obj_idx;
    if (_e131 == 0u) {
        let _e134 = config.opaque_index_count;
        opaque_draw_cmd_buffer.cmd.index_count = _e134;
        opaque_draw_cmd_buffer.cmd.instance_count = 1u;
        opaque_draw_cmd_buffer.cmd.first_index = 0u;
        opaque_draw_cmd_buffer.cmd.vertex_offset = 0i;
        opaque_draw_cmd_buffer.cmd.first_instance = 0u;
        let _e146 = config.transparent_index_count;
        transparent_draw_cmd_buffer.cmd.index_count = _e146;
        transparent_draw_cmd_buffer.cmd.instance_count = 1u;
        let _e152 = config.opaque_index_count;
        transparent_draw_cmd_buffer.cmd.first_index = _e152;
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
