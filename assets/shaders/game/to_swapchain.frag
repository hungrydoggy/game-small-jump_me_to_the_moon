#version 460
#extension GL_GOOGLE_include_directive : require

/// buffers
layout (set=0, binding=1) uniform sampler   color_sampler;
layout (set=0, binding=2) uniform texture2D opaque_color_texture;
layout (set=0, binding=3) uniform texture2D transparent_color_texture;



/// in
layout(location = 0) in vec2 i_texcoord;



/// out
layout (location = 0) out vec4 o_color;



/// others



void main () {
  // blend color
  vec4 opaq_col = texture(sampler2D(opaque_color_texture     , color_sampler), i_texcoord);
  vec4 trns_col = texture(sampler2D(transparent_color_texture, color_sampler), i_texcoord);

  vec3 final_rgb = opaq_col.rgb * (1.0 - trns_col.a) + trns_col.rgb * trns_col.a;

  // apply mask (letter box)
  vec2 mask2d = step(vec2(0.0), i_texcoord) * step(i_texcoord, vec2(1.0));
  float mask = mask2d.x * mask2d.y;
  o_color = vec4(final_rgb * mask, 1.0);

}