#version 450
#extension GL_GOOGLE_include_directive : require
#include "deciduous.glsl"
layout(location=0) in vec3 position;
layout(location=1) in vec4 normalId;
layout(location=2) in vec4 albedo;
layout(location=3) in vec2 uv;
layout(location=4) in vec4 base;
layout(location=5) in vec4 rotationTint;
#include "canopy_motion.glsl"
layout(location=0) out vec2 st;
layout(location=1) flat out int kind;
void main(){
    float c=base.w, s=rotationTint.x;
    kind=int(round(normalId.w*127.));
    vec3 p=shapeTree(position,normalId.xyz,albedo.a,rotationTint,base.xyz,uv.y,kind);
    vec3 pos=base.xyz+vec3(mat2(c,-s,s,c)*p.xz,p.y*length(vec2(c,s))).xzy;
    st=uv;
    if(options.x>=0.) {
        vec3 unused=normalId.xyz;
        cityCanopy(pos,unused,p,length(vec2(c,s)),kind);
    }
    gl_Position=vp*vec4(pos,1.);
}
