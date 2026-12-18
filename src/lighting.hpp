#pragma once
namespace ik {
// The field stores attenuation and weighted height. It is generated from
// the municipal inventory in Paris, or luminous mesh edges in Perth.
constexpr char quayLightFs[] = R"GL(
uniform sampler2D quayLights;
uniform vec2 lampOrigin;
float lampField(vec3 point) {
    vec2 uv=(point.xz-lampOrigin)/512.+.5;
    vec2 r=texture(quayLights,uv).rg;
    float height=r.y/max(.0001,r.x);
    float dy=height-point.y;
    float edge=max(abs(uv.x-.5),abs(uv.y-.5));
    return r.x/(1.+.139*dy*dy)*(1.-smoothstep(8.,15.,abs(dy)))*(1.-smoothstep(.405,.491,edge));
}
)GL";

// Quarter-resolution separable diffusion. The alpha channel carries the
// occlusion of the light shaft, not the brightness of the sample.
constexpr char blurFs[] = R"GL(#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D image;
uniform vec2 offsetUV;
void main(){
    vec4 c=texture(image,uv)*.216;
    for(int i=0;i<3;i++){
        float x=i==0?1.39:(i==1?3.29:5.21);
        float w=i==0?.23:(i==1?.125:.037);
        c+=w*(texture(image,uv+x*offsetUV)+texture(image,uv-x*offsetUV));
    }
    color=c;
}
)GL";
} // namespace ik
