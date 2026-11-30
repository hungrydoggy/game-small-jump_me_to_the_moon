#ifndef OPAQUE_FUNC
#define OPAQUE_FUNC

#include "./opaque.bind.glsl"



vec4 _sampleTextureGrad (uint tex_idx, uint sam_idx, vec2 uv, vec2 uv_dx, vec2 uv_dy) {

    vec3 sample_coord = vec3(uv, float(tex_idx));

    switch (sam_idx) {
        case 0: return textureGrad(sampler2DArray(texture_array, sampler_0), sample_coord, uv_dx, uv_dy);
        case 1: return textureGrad(sampler2DArray(texture_array, sampler_1), sample_coord, uv_dx, uv_dy);
        case 2: return textureGrad(sampler2DArray(texture_array, sampler_2), sample_coord, uv_dx, uv_dy);
        case 3: return textureGrad(sampler2DArray(texture_array, sampler_3), sample_coord, uv_dx, uv_dy);
        default:
            return textureGrad(sampler2DArray(texture_array, sampler_0), sample_coord, uv_dx, uv_dy);
    }
}


vec4 _computeColor_withMTSDF (
        const in ObjectData obj_data,
        const in uint tex_idx,
        const in uint sam_idx,
        const in vec2 i_st,
        const in vec2 st_dx,
        const in vec2 st_dy
) {

    vec2 uv = i_st * obj_data.tex_rect.zw + obj_data.tex_rect.xy;
    vec2 uv_dx = st_dx * obj_data.tex_rect.zw;
    vec2 uv_dy = st_dy * obj_data.tex_rect.zw;
    vec4 tex_color = _sampleTextureGrad(tex_idx, sam_idx, uv, uv_dx, uv_dy);

    vec3 msdf = tex_color.rgb;
    float true_sdf = tex_color.a;

    float sharp_dist = max(min(msdf.r, msdf.g), min(max(msdf.r, msdf.g), msdf.b));

    vec2 unit_range = vec2(obj_data.sdf_pixel_range) / vec2(textureSize(sampler2DArray(texture_array, sampler_0), 0).xy);
    vec2 screen_tex_size = vec2(1.0) / max(abs(uv_dx) + abs(uv_dy), vec2(1e-6));
    float screen_px_range = max(0.5 * dot(unit_range, screen_tex_size), 1.0);
    float aa_width = clamp(0.5 / screen_px_range, 0.001, 0.25);


    // base
    float base_alpha = smoothstep(0.5 - aa_width, 0.5 + aa_width, sharp_dist);
    vec4 base_color = vec4(obj_data.color_scale.rgb * (obj_data.color_scale.a * base_alpha), obj_data.color_scale.a * base_alpha);


    // outline
    float outline_thickness = obj_data.sdf_outline_width / obj_data.sdf_half_pixel_range_ratio * 0.5;
    float outline_threshold = max(aa_width, 0.5 - outline_thickness);

    float outline_alpha = smoothstep(outline_threshold - aa_width, outline_threshold + aa_width, sharp_dist);
    outline_alpha *= (1.0 - base_alpha);
    vec4 outline_color_val = obj_data.sdf_outline_color;
    vec4 outline_color = vec4(outline_color_val.rgb * (outline_color_val.a * outline_alpha), outline_color_val.a * outline_alpha);


    // shadow
    vec2 shadow_uv = (i_st - obj_data.sdf_shadow_uv_offset) * obj_data.tex_rect.zw + obj_data.tex_rect.xy;
    float true_sdf_shadow = _sampleTextureGrad(tex_idx, sam_idx, shadow_uv, uv_dx, uv_dy).a;

    float shadow_thickness = obj_data.sdf_shadow_spread / obj_data.sdf_half_pixel_range_ratio * 0.5;
    float shadow_threshold = max(0.0, 0.5 - shadow_thickness);
    float shadow_alpha = smoothstep(shadow_threshold, 0.5, true_sdf_shadow);
    vec4 shadow_color_val = obj_data.sdf_shadow_color;
    vec4 shadow_color = vec4(shadow_color_val.rgb * (shadow_color_val.a * shadow_alpha), shadow_color_val.a * shadow_alpha);


    // final
    vec4 final_color = shadow_color;
    final_color = outline_color + final_color * (1.0 - outline_color.a);
    final_color = base_color + final_color * (1.0 - base_color.a);

    return final_color;
}


vec4 _computeColor (
        const in ObjectData obj_data,
        const in uint tex_idx,
        const in uint sam_idx,
        const in vec2 i_st,
        const in vec2 st_dx,
        const in vec2 st_dy
) {
    vec2 uv = i_st * obj_data.tex_rect.zw + obj_data.tex_rect.xy;
    vec2 uv_dx = st_dx * obj_data.tex_rect.zw;
    vec2 uv_dy = st_dy * obj_data.tex_rect.zw;
    vec4 tex_color = _sampleTextureGrad(tex_idx, sam_idx, uv, uv_dx, uv_dy);
    return tex_color * obj_data.color_scale;
}



#endif  // #ifndef OPAQUE_FUNC