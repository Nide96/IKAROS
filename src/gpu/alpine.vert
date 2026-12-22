#version 450
#extension GL_GOOGLE_include_directive : require
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 tint;
layout(location=3) in float kind;
layout(std140,set=1,binding=0) uniform Scene {
    mat4 vp; vec4 eyeTime; vec4 sunLight; vec4 options; mat4 sunVP; vec4 tiles; vec4 effects;
    vec4 plantHub,plantJet,plantWind;
};
#include "vegetation.glsl"
layout(location=0) out vec3 pos;
layout(location=1) out vec3 n;
layout(location=2) out vec3 c;
layout(location=3) flat out int surface;
void main(){
    surface=int(kind+.5);
    c=tint;
    pos=position;
    n=normal;
    if(surface==7){
        // Only the tips sway. Sink subpixel blades back into the lawn
        // before the breeze can make them flash on the distant banks.
        float fade=smoothstep(38.,88.,distance(pos,eyeTime.xyz));
        float gust=sin(dot(pos.xz,vec2(.159,.042))-1.61*eyeTime.w);
        float wind=(.15+.19*options.z)*(1.-fade);
        pos.xz+=normal.y*wind*breeze(vec2(.29+.46*gust,.17*gust));
        pos+=normal.y*(1.-fade)*downwash(pos);
        pos.y-=fade*.39;
        n=vec3(.0,1.,.0);
    }
    gl_Position=vp*vec4(pos,1.);
}
