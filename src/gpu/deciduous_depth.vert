#version 450
#extension GL_GOOGLE_include_directive : require
#include "deciduous.glsl"
layout(location=0) in vec3 position;
layout(location=1) in vec4 normalId;
layout(location=2) in vec4 albedo;
layout(location=3) in vec2 uv;
layout(location=4) in vec4 base;
layout(location=5) in vec4 rotationTint;
layout(std140,set=1,binding=0) uniform Depth { mat4 transform; };
layout(location=0) out vec2 st;
layout(location=1) flat out int kind;
void main(){
    float c=base.w, s=rotationTint.x;
    vec3 p=shapeTree(position,normalId.xyz,albedo.a,rotationTint,base.xyz);
    vec3 pos=base.xyz+vec3(mat2(c,-s,s,c)*p.xz,p.y*length(vec2(c,s))).xzy;
    gl_Position=transform*vec4(pos,1.);
    st=uv;
    kind=int(round(normalId.w*127.));
}
