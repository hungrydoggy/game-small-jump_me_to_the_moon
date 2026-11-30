struct DebugLineVertex {
    x: f32,
    y: f32,
    z: f32,
    rgba: u32,
}

struct DebugLineBuffer {
    vertices: array<DebugLineVertex>,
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
    @location(0) member: vec4<f32>,
}

@group(0) @binding(1) 
var<storage> unnamed: DebugLineBuffer;
var<private> gl_VertexIndex_1: i32;
var<private> unnamed_1: gl_PerVertex = gl_PerVertex(vec4<f32>(0f, 0f, 0f, 1f), 1f, array<f32, 1>(), array<f32, 1>());
@group(0) @binding(0) 
var<uniform> global_data: GlobalData;
var<private> out_color: vec4<f32>;

fn main_1() {
    var v: DebugLineVertex;

    let _e13 = gl_VertexIndex_1;
    let _e16 = unnamed.vertices[_e13];
    v.x = _e16.x;
    v.y = _e16.y;
    v.z = _e16.z;
    v.rgba = _e16.rgba;
    let _e26 = global_data.projview_mat;
    let _e28 = v.x;
    let _e30 = v.y;
    let _e32 = v.z;
    unnamed_1.gl_Position = (_e26 * vec4<f32>(_e28, _e30, _e32, 1f));
    let _e37 = v.rgba;
    out_color = unpack4x8unorm(_e37);
    return;
}

@vertex 
fn main(@builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    gl_VertexIndex_1 = i32(gl_VertexIndex);
    main_1();
    let _e7 = unnamed_1.gl_Position.y;
    unnamed_1.gl_Position.y = -(_e7);
    let _e9 = unnamed_1.gl_Position;
    let _e10 = out_color;
    return VertexOutput(_e9, _e10);
}
