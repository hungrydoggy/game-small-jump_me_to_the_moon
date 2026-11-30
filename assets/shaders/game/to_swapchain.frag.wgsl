@group(0) @binding(2) 
var opaque_color_texture: texture_2d<f32>;
@group(0) @binding(1) 
var color_sampler: sampler;
var<private> i_texcoord_1: vec2<f32>;
@group(0) @binding(3) 
var transparent_color_texture: texture_2d<f32>;
var<private> o_color: vec4<f32>;

fn main_1() {
    var opaq_col: vec4<f32>;
    var trns_col: vec4<f32>;
    var final_rgb: vec3<f32>;
    var mask2d: vec2<f32>;
    var mask: f32;

    let _e17 = i_texcoord_1;
    let _e18 = textureSample(opaque_color_texture, color_sampler, _e17);
    opaq_col = _e18;
    let _e19 = i_texcoord_1;
    let _e20 = textureSample(transparent_color_texture, color_sampler, _e19);
    trns_col = _e20;
    let _e21 = opaq_col;
    let _e24 = trns_col[3u];
    let _e27 = trns_col;
    let _e30 = trns_col[3u];
    final_rgb = ((_e21.xyz * (1f - _e24)) + (_e27.xyz * _e30));
    let _e33 = i_texcoord_1;
    let _e35 = i_texcoord_1;
    mask2d = (step(vec2<f32>(0f, 0f), _e33) * step(_e35, vec2<f32>(1f, 1f)));
    let _e39 = mask2d[0u];
    let _e41 = mask2d[1u];
    mask = (_e39 * _e41);
    let _e43 = final_rgb;
    let _e44 = mask;
    let _e45 = (_e43 * _e44);
    o_color = vec4<f32>(_e45.x, _e45.y, _e45.z, 1f);
    return;
}

@fragment 
fn main(@location(0) i_texcoord: vec2<f32>) -> @location(0) vec4<f32> {
    i_texcoord_1 = i_texcoord;
    main_1();
    let _e3 = o_color;
    return _e3;
}
