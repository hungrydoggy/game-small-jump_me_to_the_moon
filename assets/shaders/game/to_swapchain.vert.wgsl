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
}

var<private> unnamed: gl_PerVertex = gl_PerVertex(vec4<f32>(0f, 0f, 0f, 1f), 1f, array<f32, 1>(), array<f32, 1>());
var<private> i_position_1: vec2<f32>;
@group(0) @binding(0) 
var<uniform> global_data: GlobalData;
var<private> o_texcoord: vec2<f32>;

fn _makeScaleMat_u0028_vf3_u003b(scale: ptr<function, vec3<f32>>) -> mat4x4<f32> {
    let _e21 = (*scale)[0u];
    let _e23 = (*scale)[1u];
    let _e25 = (*scale)[2u];
    return mat4x4<f32>(vec4<f32>(_e21, 0f, 0f, 0f), vec4<f32>(0f, _e23, 0f, 0f), vec4<f32>(0f, 0f, _e25, 0f), vec4<f32>(0f, 0f, 0f, 1f));
}

fn _makeTranslationMat_u0028_vf3_u003b(translation: ptr<function, vec3<f32>>) -> mat4x4<f32> {
    let _e21 = (*translation)[0u];
    let _e23 = (*translation)[1u];
    let _e25 = (*translation)[2u];
    return mat4x4<f32>(vec4<f32>(1f, 0f, 0f, 0f), vec4<f32>(0f, 1f, 0f, 0f), vec4<f32>(0f, 0f, 1f, 0f), vec4<f32>(_e21, _e23, _e25, 1f));
}

fn main_1() {
    var base_uv: vec2<f32>;
    var param: vec3<f32>;
    var param_1: vec3<f32>;
    var window_aspect: f32;
    var screen_aspect: f32;
    var scale_1: vec2<f32>;

    let _e25 = i_position_1;
    unnamed.gl_Position = vec4<f32>(_e25.x, _e25.y, 0f, 1f);
    param = vec3<f32>(0.5f, 0.5f, 0f);
    let _e30 = _makeTranslationMat_u0028_vf3_u003b((&param));
    param_1 = vec3<f32>(0.5f, -0.5f, 1f);
    let _e31 = _makeScaleMat_u0028_vf3_u003b((&param_1));
    let _e33 = i_position_1;
    base_uv = ((_e30 * _e31) * vec4<f32>(_e33.x, _e33.y, 0f, 1f)).xy;
    let _e40 = global_data.window_width;
    let _e43 = global_data.window_height;
    window_aspect = (f32(_e40) / f32(_e43));
    let _e47 = global_data.screen_width;
    let _e50 = global_data.screen_height;
    screen_aspect = (f32(_e47) / f32(_e50));
    scale_1 = vec2<f32>(1f, 1f);
    let _e53 = window_aspect;
    let _e54 = screen_aspect;
    if (_e53 > _e54) {
        let _e56 = window_aspect;
        let _e57 = screen_aspect;
        scale_1[0u] = (_e56 / _e57);
    } else {
        let _e60 = screen_aspect;
        let _e61 = window_aspect;
        scale_1[1u] = (_e60 / _e61);
    }
    let _e64 = base_uv;
    let _e66 = scale_1;
    o_texcoord = (((_e64 - vec2<f32>(0.5f, 0.5f)) * _e66) + vec2<f32>(0.5f, 0.5f));
    return;
}

@vertex 
fn main(@location(0) i_position: vec2<f32>) -> VertexOutput {
    i_position_1 = i_position;
    main_1();
    let _e6 = unnamed.gl_Position.y;
    unnamed.gl_Position.y = -(_e6);
    let _e8 = unnamed.gl_Position;
    let _e9 = o_texcoord;
    return VertexOutput(_e8, _e9);
}
