#version 450
#extension GL_GOOGLE_include_directive : require
#include "transition.glsl"
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 tint;
layout(location=3) in vec2 st;
layout(location=4) flat in int kind;
layout(location=0) out vec4 color;
layout(set=2,binding=0) uniform sampler2DShadow shade;
layout(set=2,binding=1) uniform sampler2DArray materials;
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
void main() {
    vec3 n=normalize(normal+vec3(.00001));
    vec3 delta=pos-eyeTime.xyz;
    float dist=length(delta);
    bool night=sunLight.w>1.5;
    float storm=options.z+options.w;
    vec3 albedo=tint.rgb;
    float tip=tint.a;
    float brush=0.;
    float aa=clamp(fwidth(tip),.002,.08);
    vec2 dx=dFdx(st),dy=dFdy(st);
    int lodMask=treeCoverage();
    gl_SampleMask[0]=lodMask;
    if(kind!=0){
        // The coverage mask uses the same mip chain and gradients in the
        // mirror. Alpha is reserved for temporal depth, not transparency.
        vec4 m=textureGrad(materials,vec3(st,float(abs(kind)-16)),dx,dy);
        float wood=m.g*(1.-m.a);
        float coverage=m.a+wood;
        if(tiles.x>1.5){
            int samples=int(4.*coverage+.5);
            if(samples==0) discard;
            gl_SampleMask[0]=lodMask & (samples==4 ? 15 : samples==3 ? 13 : samples==2 ? 9 : 1);
        }else if(coverage<.38) discard;
        float twig=wood/max(.01,coverage);
        brush=(m.r/max(.01,m.a)-.56)*(1.-twig);
        albedo=mix(albedo*(1.+.93*brush),vec3(.27,.20,.127),twig);
        tip*=1.-twig;
    }else if(dist<95.){
        brush=(textureGrad(materials,vec3(st,7.),dx,dy).a-.51)*(1.-smoothstep(53.,95.,dist));
        albedo*=clamp(1.+brush*1.63,.65,1.39);
    }
    float snow=max(options.w,smoothstep(120.,165.,pos.y));
    float coat=smoothstep(.03,.81,.74*n.y+.40*tip+.42*brush)*snow;
    if(kind!=0) albedo=mix(albedo,vec3(.834,.899,.964),coat);
    albedo*=1.-.12*options.z;

    vec3 q=(sunVP*vec4(pos+.115*n,1.)).xyz;
    float edge=max(abs(q.x),abs(q.y));
    float visibility=1.;
    if(edge<1. && q.z>0. && q.z<1. && storm<.97) {
        q.xy=q.xy*vec2(.5,-.5)+.5;
        visibility=mix(textureLod(shade,vec3(q.xy,q.z-.00016),0.),1.,smoothstep(.85,1.,edge));
    }
    float nl=dot(sunLight.xyz,n);
    float fill=.5+.5*n.y;
    vec3 ambient=mix(vec3(.32,.30,.29),vec3(.54,.65,.82),fill);
    vec3 key=vec3(.91,.66,.42)*max(0.,nl);
    float scatter=max(0.,dot(sunLight.xyz,delta/max(dist,.001)));
    key+=vec3(.29,.38,.115)*max(0.,-nl)*tip*(.5+scatter)*(1.-coat);
    ambient=mix(ambient,vec3(.58,.65,.72)*(.9+.16*n.y),.85*storm);
    vec3 rgb=albedo*(ambient+key*visibility*(1.-.88*storm));
    if(night) rgb*=vec3(.46,.53,.69);

    // Stable bulbs at the water-facing bough tips. Fade out below two
    // pixels rather than making subpixel ornaments blink in the distance.
    if(kind<0 && effects.w>.5) {
        float fade=1.-smoothstep(38.,80.,dist);
        float bulb=smoothstep(.91-aa,.96+aa,tint.a);
        float pulse=.9+.1*sin(1.47*eyeTime.w+st.y*2.);
        vec3 amber=vec3(1.,.51,.157);
        vec3 ice=vec3(.53,.81,1.);
        vec3 glow=mix(amber,ice,smoothstep(.26,.65,sin(3.1*st.y+st.x)));
        rgb+=fade*pulse*glow*(night?1.47:.83)*(bulb+.13*smoothstep(.72,.975,tip));
    }
    // Match the slopes' sunward haze and thinner air above the valley.
    float facing=pow(scatter,8.);
    vec3 haze=night?mix(vec3(.26,.32,.49),vec3(.92,.463,.293),facing):
                    mix(vec3(.762,.79,.819),vec3(1.,.765,.574),facing);
    vec3 overcast=mix(vec3(.48,.57,.65),vec3(.784,.823,.859),options.w);
    if(night) overcast*=vec3(.43,.50,.66);
    float density=.00068+.00165*options.z+.00205*options.w;
    density*=1.-.39*smoothstep(62.,362.,.5*(pos.y+eyeTime.y));
    rgb=mix(mix(haze,overcast,storm),rgb,exp(-density*dist));
    rgb=max(vec3(.0),(rgb-.31)*(night?1.048:1.115)+.31);
    rgb+=vec3(.008,.015,.028)*(1.-smoothstep(.0,.43,rgb.g));
    vec3 shoulder=max(rgb-.704,0.);
    float depth=effects.z>.5?clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.):1.;
    color=vec4(min(rgb,.704)+shoulder/(1.+shoulder*3.378),depth);
}
