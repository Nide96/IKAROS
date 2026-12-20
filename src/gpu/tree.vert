#version 450
#ifdef PARIS_TREES
#extension GL_GOOGLE_include_directive : require
#include "deciduous.glsl"
#endif
layout(location=0) in vec3 position;
layout(location=1) in vec4 normalId;
layout(location=2) in vec4 albedo;
layout(location=3) in vec2 uv;
layout(location=4) in vec4 base;
layout(location=5) in vec4 rotationTint;
layout(std140,set=1,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
layout(location=0) out vec3 pos;
layout(location=1) out vec3 normal;
layout(location=2) out vec4 tint;
layout(location=3) out vec2 st;
layout(location=4) flat out int kind;
void main(){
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
    if(effects.x>.5) {
        // Gusts travel downwind (+X, +Z), like the precipitation. Use the
        // root, not the instance index or eye Y: culling reorders instances
        // and the reflection pass mirrors the camera across the river.
        vec2 delta=base.xz-eyeTime.xz;
        float weight=1.-smoothstep(10000.,62500.,dot(delta,delta));
        if(weight>0.) {
            float t=eyeTime.w;
            float gust=sin(dot(base.xz,vec2(.159,.042))-1.61*t);
            float branch=sin(dot(base.xz,vec2(.49,-.23))-2.74*t);
            float strength=weight*(.013+.015*options.z+.006*options.w);
            vec2 bend=strength*vec2(gust+.31*branch,.26*gust-.33*branch);
            // Quadratic bending fixes the trunk foot and its tangent.
            // Keep the upper crowns of taller palms on a bounded slope.
            float h=max(position.y,0.);
            float u=h/(5.+h);
            pos.xz+=bend*(1.5*scale*h*u);
            normal.y-=dot(normal.xz,bend)*(1.5*u*(2.-u));
            normal=normalize(normal);
        }
    }
    st=uv;
    if(kind>=32 && uv.y>.5){
        // The root of a spray follows the wood. Only the free end flutters.
        vec2 delta=base.xz-eyeTime.xz;
        float weight=1.-smoothstep(1225.,6400.,dot(delta,delta));
        if(weight>0.){
            float flutter=sin(dot(local,vec3(1.43,.88,.46))+dot(base.xz,vec2(.31,.17))-eyeTime.w*4.87);
            pos.xz+=vec2(1.,.51)*(weight*flutter*scale*(.024+.022*options.z));
        }
    }
    gl_Position=vp*vec4(pos,1.);
}
