#version 450
#extension GL_GOOGLE_include_directive : require
#ifdef PARIS_TREES
#include "deciduous.glsl"
#endif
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
    // Anchor to the rest mesh, independent of wind, draw order and view.
    leafPhase=fract(dot(base.xz,vec2(.153,.317))+dot(normalId.xyz,vec3(3.83,6.17,5.43)));
    float c=base.w, s=rotationTint.x;
    mat2 xz=mat2(c,-s,s,c);
    float scale=length(vec2(c,s));
    vec3 local=position;
    kind=int(round(normalId.w*127.));
#ifdef PARIS_TREES
    local=shapeTree(local, normalId.xyz, albedo.a, rotationTint, base.xyz);
    float warmth=rotationTint.y-rotationTint.z;
    vec3 variation=vec3(rotationTint.y,rotationTint.z,1.-.24*warmth);
    tint=vec4(clamp(albedo.rgb*variation,0.,1.), albedo.a);
#else
    tint=vec4(clamp(albedo.rgb*rotationTint.yzw,0.,1.),albedo.a);
#endif
    pos=base.xyz+vec3(xz*local.xz,local.y*scale).xzy;
    normal=normalize(vec3(xz*normalId.xz,normalId.y*scale).xzy);
    cityCanopy(pos,normal,local,scale,kind);
    st=uv;
    gl_Position=vp*vec4(pos,1.);
}
