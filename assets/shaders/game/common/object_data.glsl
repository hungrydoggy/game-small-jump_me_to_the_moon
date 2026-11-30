#ifndef OBJECT_DATA
#define OBJECT_DATA



struct ObjectData {
  // 16byte unit group
  mat4 transform;
  vec4 tex_rect;
  vec4 color_scale;
  vec4 custom_vec4_0;
  vec4 custom_vec4_1;

  // 8byte unit group
  vec2 custom_vec2_0;  // vat_uv;
  vec2 custom_vec2_1;  // old_vat_uv;

  // 4byte unit group
  uint index_count;
  uint first_index;
  uint vertex_count;
  uint first_vertex;
  uint dst_index_offset;
  uint dst_vertex_offset;

  uint bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex;

  float custom_float_0;
  float custom_float_1;
  float custom_float_2;
  float custom_float_3;

  // 4byte padding
  // total 192 bytes
};


// for VAT mode
#define vat_u_unit          custom_float_0
#define old_vat_u_unit      custom_float_1
#define vat_offset_scl      custom_vec4_0
#define old_vat_offset_scl  custom_vec4_1
#define vat_uv              custom_vec2_0
#define old_vat_uv          custom_vec2_1


// for MTSDF mode
#define sdf_outline_width           custom_float_0
#define sdf_shadow_spread           custom_float_1
#define sdf_pixel_range             custom_float_2
#define sdf_half_pixel_range_ratio  custom_float_3
#define sdf_outline_color           custom_vec4_0
#define sdf_shadow_color            custom_vec4_1
#define sdf_shadow_uv_offset        custom_vec2_0



#endif  // #ifndef OBJECT_DATA