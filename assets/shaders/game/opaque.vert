#version 460
#extension GL_GOOGLE_include_directive : require

#include "./opaque.bind.glsl"



/// in
layout (location = 0) in vec3 i_position;
layout (location = 1) in vec2 i_st;
layout (location = 2) in uint i_obj_idx;



/// out
layout (location = 0)      out vec2  o_st;
layout (location = 1) flat out uint  o_obj_idx;



vec3 _fetchVAT (uint vat_idx, vec2 uv, float u_add, vec4 offset_scl) {
  return texture(sampler2DArray(texture_array, sampler_0), vec3(uv + vec2(u_add, 0), vat_idx)).xyz * offset_scl.w + offset_scl.xyz;
}

vec4 _computePrjPos_withVAT (const in ObjectData obj_data, const in mat4 projview_mat) {
  float vat_progress = ((obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex >>  7) & 0xff) / 255.f;
  uint  vat_idx      =  (obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex >> 15) & 0x07;
  uint  old_vat_idx  =  (obj_data.bpk_3oldvat_3vat_8vatprg_1sdf_3sam_3tex >> 18) & 0x07;

  uint vertex_idx = gl_VertexIndex - obj_data.dst_vertex_offset;

  vec3 vat     = _fetchVAT(    vat_idx,  obj_data.    vat_uv,  obj_data.    vat_u_unit * vertex_idx,  obj_data.    vat_offset_scl);
  vec3 old_vat = _fetchVAT(old_vat_idx,  obj_data.old_vat_uv,  obj_data.old_vat_u_unit * vertex_idx,  obj_data.old_vat_offset_scl);

  vec3 vat_result = (vat * vat_progress) + (old_vat * (1.f - vat_progress));
  return projview_mat * obj_data.transform * vec4(i_position + vat_result, 1.0f);
}


vec4 _computePrjPos (const in ObjectData obj_data, const in mat4 projview_mat) {
  return projview_mat * obj_data.transform * vec4(i_position, 1.0f);
}


void main () {
  uint obj_idx = i_obj_idx;
  ObjectData obj_data = obj_buff.data[obj_idx];

	gl_Position = _computePrjPos(obj_data, global_data.projview_mat);

  o_st = i_st;
  o_obj_idx = obj_idx;
}