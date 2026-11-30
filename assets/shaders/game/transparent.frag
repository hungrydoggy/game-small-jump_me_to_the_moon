#version 460
#extension GL_GOOGLE_include_directive : require

#include "./opaque.bind.glsl"
#include "./opaque.func.glsl"



/// in
layout (location = 0)      in vec2  i_st;
layout (location = 1) flat in uint  i_obj_idx;



/// out
layout (location = 0) out vec4  o_color;



void main () {

  vec2 st_dx = dFdx(i_st);
  vec2 st_dy = dFdy(i_st);

  ObjectData obj_data = obj_buff.data[i_obj_idx];

  uint tex_idx =  (obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex     ) & 0x7;
  uint sam_idx =  (obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex >> 3) & 0x7;
  bool is_sdf  = ((obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex >> 6) & 0x1) == 1;


  vec4 final_color;
  if (is_sdf == false) {  // case: normal
    final_color = _computeColor(obj_data, tex_idx, sam_idx, i_st, st_dx, st_dy);

  }else {  // case: use mtsdf
    final_color = _computeColor_withMTSDF(obj_data, tex_idx, sam_idx, i_st, st_dx, st_dy);
  }


  if (final_color.a < 0.004)
    discard;


  o_color = final_color;
}
