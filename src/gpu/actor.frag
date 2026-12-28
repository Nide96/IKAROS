#version 450
#extension GL_GOOGLE_include_directive : require
#include "airlight.glsl"
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) flat in int surface;
layout(location=4) flat in float brake;
layout(location=5) flat in int vehicle;
layout(location=6) flat in float roadFade;
layout(location=7) in vec4 seat;
layout(location=0) out vec4 color;
layout(set=2,binding=0) uniform sampler2DShadow shade;
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
layout(set=2,binding=1) uniform sampler2DShadow nearShade;
layout(set=2,binding=2) uniform sampler2DArray bounceMap;
layout(set=2,binding=3) uniform sampler2DShadow movingShade;
layout(set=2,binding=4) uniform sampler3D localLight;
#include "lighting.glsl"
// Dark fabric behind the glass. Both rows fade to the ordinary tinted
// material before their projected size is too small to resolve.
float upholstery(vec4 seat) {
    vec2 p=seat.xy/max(.04,seat.z);
    vec2 q=vec2(abs(abs(p.x)-seat.w),p.y);
    // Keep headrest widths in metres even as the row spacing changes.
    vec2 pad=max(vec2(q.x,abs(q.y-.05))-vec2(.064,.046),vec2(0.));
    float rest=1.-smoothstep(.00045,.0041,dot(pad,pad));
    float shoulder=1.-smoothstep(.17,.254,q.x+1.8*max(0.,q.y+.12));
    return max(shoulder,rest);
}

void main() {
    if(options.y>.5 && pos.y<-.01) discard;
    // Fixed screen-door pattern, also in reflections. No per-frame noise
    // or alpha blending that could corrupt the temporal motion tag.
    if(roadFade>0. && roadFade>=fract(52.982*fract(dot(floor(gl_FragCoord.xy),vec2(.06711,.005837)))))
        discard;
    if(surface==11) {
        float a=max(0.,1.-dot(n.xy,n.xy))*n.z;
        if(a<.03) discard;
        color=vec4(c*(sunLight.w>1.5?.6:1.),a);
        return;
    }
    if(surface==8) {
        color=vec4(clamp(c*(sunLight.w>1.5?1.18:1.04),0.,1.),1.);
        return;
    }
    if(surface==5) {
        color=vec4(c,.34);
        return;
    }
    vec3 delta=pos-eyeTime.xyz;
    float dist=length(delta);
    vec3 v=delta/max(.001,dist);
    vec3 h=normalize(n);
    if(dot(h,v)>0.)h=-h;
    float shadow=sceneVisibility(pos,h,dist);
    vec3 sun=sunLight.xyz;
    bool blue=sunLight.w>1.5;
    float day=blue?.48:1.;
    float weather=options.z+options.w;
    float ndl=max(0.,dot(h,sun))*shadow;
    float rim=pow(clamp(1.-abs(dot(v,h)),0.,1.),3.);
    vec3 ray=reflect(v,h);
    float spec=pow(max(0.,dot(ray,sun)),72.)*shadow;
    vec3 ambient=mix(vec3(.39,.375,.385),vec3(.65,.756,.89),.5+.5*h.y);
    ambient*=skyTransfer(pos,h,dist);
    vec3 warm=vec3(.77,.57,.35)*(1.-.84*weather);
    vec3 rgb=c*(ambient+warm*ndl);
    bool closeBody=options.y<.5 && dist<95. && (surface==0 || surface==1 || surface==4);
    float blend=closeBody?1.-smoothstep(54.,95.,dist):0.;
    if(closeBody) {
        float roughness=surface==1?.25:surface==4?.36:.8;
        vec3 physical=pbrLight(c,h,-v,ambient,sunEnergy(warm)*shadow,roughness,
                               surface==4?.26:0.,1.);
        rgb=mix(rgb,physical,blend);
        spec*=1.-blend;
    }
    vec3 cloud=mix(vec3(.48,.57,.65),vec3(.784,.823,.859),options.w);
    if(surface==1 || surface==4) {
        vec3 horizon=blue?vec3(.86,.43,.33):vec3(.97,.79,.61);
        vec3 zenith=blue?vec3(.19,.28,.54):vec3(.47,.661,.924);
        vec3 reflected=mix(horizon,zenith,smoothstep(-.05,.51,ray.y));
        reflected=mix(vec3(.17,.18,.19),reflected,smoothstep(-.21,.05,ray.y));
        reflected=mix(reflected,cloud,weather);
        if(surface==1 && dist<43. && seat.z>.1) {
            float contrast=(1.-smoothstep(27.,43.,dist))*smoothstep(.10,.27,seat.z);
            float fabric=contrast*upholstery(seat);
            rgb*=1.+.10*contrast-.45*fabric;
            reflected*=1.-.19*fabric*(1.-rim);
        }
        rgb=surface==1
           ? mix(rgb*.72,reflected,.21+.61*rim)+.82*spec*(1.-weather)
           : mix(rgb,reflected,.14+.27*rim)+.67*spec*(1.-weather);
    } else if(surface==2 || surface==3) {
        // Parked vehicles retain a dark lens and a small sun reflection.
        if(brake<0.) rgb=rgb*.27+spec*.18*(1.-weather);
        else rgb=c*(surface==2?1.63:1.04+brake*1.1)/day;
    } else if(surface==0) {
        rgb+=.135*spec+.06*rim;
        rgb=mix(rgb,vec3(.8,.87,.94),options.w*.45*smoothstep(.82,.99,h.y));
    }
    if(surface==12) {
        // Grain fixed to the stone. Fade the detail before undersampling.
        vec2 st=(pos.xz+pos.y*vec2(.781,.869))*45.;
        vec2 w=fwidth(st);
        float fine=1.-smoothstep(.26,1.27,max(w.x,w.y));
        vec2 cell=floor(st);
        vec3 p=fract(vec3(cell.xyx)*vec3(.1031,.1030,.0973));
        p+=dot(p,p.yzx+33.33);
        float speck=fract((p.x+p.y)*p.z);
        rgb*=1.+fine*(speck-.5)*.216;
    }
    rgb*=mix(vec3(.72,.79,1.),vec3(1.),day)*day;
    rgb=ikAir(rgb,v,sun,blue,options.zw,int(options.x),dist,.5*(pos.y+abs(eyeTime.y)),0.);
    rgb=max(vec3(.0),(rgb-.31)*(blue?1.048:1.115)+.31);
    vec3 shoulder=max(rgb-.704,0.);
    float tag=1.;
    if(effects.z>.5 && options.y<.5) {
        // Parked cars use scene reprojection. Leave spinning wheels and
        // variable-intensity brake lights out of the moving-body history.
        if(brake<0.) tag=clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.);
        else if(vehicle>0 && surface!=3 && surface!=6 && surface!=7)
            tag=float(248+vehicle)/255.;
    }
    color=vec4(min(rgb,.704)+shoulder/(1.+shoulder*3.378),tag);
}
