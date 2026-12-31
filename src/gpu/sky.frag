#version 450
#extension GL_GOOGLE_include_directive : require
#include "airlight.glsl"
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp; vec4 eyeTime; vec4 sunLight; vec4 options; mat4 sunVP; vec4 tiles;
    vec4 effects;
};
layout(set=2,binding=0) uniform sampler2D clouds;
layout(location=0) in vec3 ray;
layout(location=0) out vec4 color;
void main(){
    vec3 d=normalize(ray);
    float h=clamp(d.y,0.,1.);
    float s=max(0.,dot(d,sunLight.xyz));
    float haze=exp(-6.*h);
    bool dusk=sunLight.w==2.;
    float wet=options.z+options.w;
    vec2 p=vec2(atan(d.x,-d.z)*.15915494+.57,1.-asin(h)*.63661977);
    vec3 air=textureLod(clouds,p+vec2(.00023*eyeTime.w,0.),0.).rgb*2.;
    vec3 horizon=options.x==1.?ikParisClear(d,sunLight.xyz,dusk):ikClearRim(d,sunLight.xyz,dusk);
    vec3 c;
    if(dusk){
        float west=pow(s,5.);
        c=mix(vec3(.097,.172,.347),vec3(.023,.055,.162),smoothstep(.15,.83,h));
        c+=air*vec3(.156,.18,.28);
        c=mix(c,mix(vec3(.448,.36,.549),vec3(1.09,.46,.253),west)*(.51+.7*air),exp(-5.65*h));
        c+=vec3(.208,.075,.047)*west*exp(-19.*abs(h-.086));
    } else {
        c=air*mix(vec3(.47,.661,.924),vec3(1.03,.754,.549),haze);
        c=mix(c,vec3(1.01,.71,.478),.47*haze);
        c+=vec3(.56,.241,.077)*pow(s,22.)+vec3(.782,.477,.139)*pow(s,402.);
        c+=vec3(1.,.8,.65)*smoothstep(.99989,.99996,s);
    }
    // Meet the terrain and reflected horizon at exactly the same radiance.
    float ramp=options.x==1.?smoothstep(0.,dusk?.083:.146,d.y):smoothstep(-.044,.072,d.y);
    c=mix(horizon,c,ramp);
    vec3 bank=ikCloudRim(options.w,dusk);
    bank*=mix(1.,.56+.61*dot(air,vec3(.3,.595,.105)),smoothstep(.0,.3,h));
    color=vec4(mix(c,bank,wet),1.);
}
