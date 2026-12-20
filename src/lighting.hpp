#pragma once
namespace ik {
// The Paris lamp inventory stays on the device. Draw a 12 m radius quad per
// light at two texels per metre. Depth selects the strongest contribution so
// the second channel carries the height of that same lamp, even in overlaps.
constexpr char lampVs[] = R"GL(#version 330 core
layout(location=0) in vec3 lamp;
uniform vec2 origin;
flat out vec3 source;
void main() {
    vec2 p=(lamp.xz-origin)*2.;
    vec2 side=vec2(gl_VertexID & 1,gl_VertexID >> 1)*2.-1.;
    // One guard texel prevents rasterisation rounding from clipping the
    // outermost samples. The attenuation still reaches zero at 12 metres.
    gl_Position=vec4((p+side*25.)/512.,0.,1.);
    source=vec3(p+512.,lamp.y);
}
)GL";
constexpr char lampFs[] = R"GL(#version 330 core
flat in vec3 source;
layout(location=0) out vec2 field;
void main() {
    vec2 q=gl_FragCoord.xy-source.xy;
    float d2=.25*dot(q,q);
    float power=max(0.,(1.-d2/144.)/(1.+.082*d2));
    gl_FragDepth=power;
    field=vec2(power,power*source.z);
}
)GL";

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
