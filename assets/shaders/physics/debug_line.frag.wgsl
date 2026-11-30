var<private> frag_color: vec4<f32>;
var<private> in_color_1: vec4<f32>;

fn main_1() {
    let _e2 = in_color_1;
    frag_color = _e2;
    return;
}

@fragment 
fn main(@location(0) in_color: vec4<f32>) -> @location(0) vec4<f32> {
    in_color_1 = in_color;
    main_1();
    let _e3 = frag_color;
    return _e3;
}
