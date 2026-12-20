#version 450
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
    float scale=length(vec2(c,s));
    float spread=rotationTint.w;
    mat2 xz=mat2(c,-s,s,c);
    pos=base.xyz+vec3(xz*(position.xz*spread),position.y*scale).xzy;
    normal=normalize(vec3(xz*normalId.xz,normalId.y*scale*spread).xzy);

    // Independent of the dispatch order and identical in the reflection.
    // The trunk foot does not drift, the flexible tips droop under snow.
    vec2 delta=base.xz-eyeTime.xz;
    float wind=1.-smoothstep(2304.,29241.,dot(delta,delta));
    if(wind>0.){
        float t=eyeTime.w;
        float gust=sin(dot(base.xz,vec2(.159,.042))-1.61*t);
        float branch=sin(dot(base.xz,vec2(.49,-.23))-2.74*t);
        float h=max(position.y,0.);
        float strength=wind*scale*(.009+.011*options.z+.006*options.w);
        vec2 axis=vec2(gust+.31*branch,.26*gust-.33*branch);
        pos.xz+=strength*.1*h*h*axis;
        pos.y+=strength*albedo.a*albedo.a*(branch*1.52-2.85*options.w);
    }
    if(options.y>.5) pos.y=max(0.,pos.y);
    float warmth=rotationTint.z;
    tint=vec4(albedo.rgb*abs(rotationTint.y)*vec3(warmth,1.,1.-.55*(warmth-1.)),albedo.a);
    st=uv;
    kind=int(round(normalId.w*127.))*(rotationTint.y<0.?-1:1);
    gl_Position=vp*vec4(pos,1.);
}
