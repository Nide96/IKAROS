#version 450
// Shared depth and material passes must agree at every MSAA sample.
invariant gl_Position;
layout(location=0) in vec3 position;
layout(location=1) in vec4 normalId;
layout(location=2) in vec4 albedo;
layout(location=3) in vec2 uv;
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

void main() {
    pos=position;
    normal=normalId.xyz;
    tint=albedo;
    st=uv;
    // The material occupies byte 15 in the packed QuayVertex.
    kind=int(round(normalId.w*127.));
    if(kind==57 || kind==58) {
        float reach=(1980.+min(1000.,abs(eyeTime.y)))*(options.y>.5?.62:1.);
        float reveal=smoothstep(reach-340.,reach,length(position-eyeTime.xyz));
        pos.y-=(1.-reveal)*255.*albedo.a;
    }
    gl_Position=vp*vec4(pos,1.);
}
