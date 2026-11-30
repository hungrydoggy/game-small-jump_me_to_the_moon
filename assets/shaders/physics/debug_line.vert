#version 450
#extension GL_GOOGLE_include_directive : require


struct DebugLineVertex {
    float x, y, z;
    uint  rgba;
};


/// buffers
layout(set=0, binding=0)
#include "../game/common/global_data.glsl"

layout(set=0, binding=1) readonly buffer DebugLineBuffer {
    DebugLineVertex vertices[];
};



/// out
layout(location = 0) out vec4 out_color;



void main() {
    DebugLineVertex v = vertices[gl_VertexIndex];
    gl_Position = global_data.projview_mat * vec4(v.x, v.y, v.z, 1.0);
    out_color   = unpackUnorm4x8(v.rgba);
}