#version 450
#extension GL_GOOGLE_include_directive : require
layout(location=0) in vec3 position;
layout(location=1) in vec4 normalId;
layout(location=2) in vec4 albedo;
layout(location=3) in vec2 uv;
layout(location=4) in vec4 base;
layout(location=5) in vec4 rotationTint;
layout(location=6) in float transition;
layout(location=5) flat out float lodMix;
layout(location=6) flat out float leafPhase;
#include "canopy_motion.glsl"
layout(location=0) out vec3 pos;
layout(location=1) out vec3 normal;
layout(location=2) out vec4 tint;
layout(location=3) out vec2 st;
layout(location=4) flat out int kind;
void main(){
    lodMix=transition;
    leafPhase=fract(dot(base.xz,vec2(.153,.317))+dot(normalId.xyz,vec3(3.83,6.17,5.43)));
    float c=base.w, s=rotationTint.x;
    float scale=length(vec2(c,s));
    float spread=rotationTint.w;
    mat2 xz=mat2(c,-s,s,c);
    pos=base.xyz+vec3(xz*(position.xz*spread),position.y*scale).xzy;
    normal=normalize(vec3(xz*normalId.xz,normalId.y*scale*spread).xzy);

    alpineCanopy(pos,scale);
    if(options.y>.5) pos.y=max(0.,pos.y);
    float warmth=rotationTint.z;
    tint=vec4(albedo.rgb*abs(rotationTint.y)*vec3(warmth,1.,1.-.55*(warmth-1.)),albedo.a);
    st=uv;
    kind=int(round(normalId.w*127.))*(rotationTint.y<0.?-1:1);
    gl_Position=vp*vec4(pos,1.);
}
