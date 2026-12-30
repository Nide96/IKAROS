#pragma once

namespace ik::water {
// Shared by the GL world material and the SDL GPU river pass. Positions are
// in metres, footprint is the larger screen derivative on the water plane.
constexpr char surfaceGLSL[] = R"GL(
vec2 waterChop(vec2 p,float t,float footprint) {
    if(footprint>=.46) return vec2(0.);
    // Oblique, dispersive wave trains. Drop each octave before its crests
    // get narrower than a pixel, notably toward the horizon in FPV.
    vec2 shift=sin(vec2(dot(p,vec2(.73,.41)),dot(p,vec2(-.35,1.18)))-vec2(.96,1.32)*t);
    // At this footprint even the second octave is completely filtered
    // (.220 * 11.3 > 2.48). Keep the first one with its original phase.
    if(footprint>=.220) {
        float phase=dot(p,vec2(4.9,2.27));
        phase+=shift.x*.7+shift.y*.7;
        float x=sin(phase-7.28*t)*(1.-smoothstep(.86,2.48,footprint*5.4));
        return vec2(.012,.006)*x;
    }
    vec4 k=vec4(5.4,11.3,25.5,53.);
    vec4 phase=vec4(dot(p,vec2(4.9,2.27)),dot(p,vec2(-3.64,10.7)),
                    dot(p,vec2(25.1,-4.5)),dot(p,vec2(37.2,37.75)));
    phase+=shift.xyxy*vec4(.7,1.4,1.8,2.3)+shift.yxyx*.7;
    vec4 slope=sin(phase-vec4(7.28,10.53,15.82,22.8)*t)*
               (1.-smoothstep(vec4(.86),vec4(2.48),footprint*k));
    vec2 n=mat4x2(.012,.006,-.003,.011,.009,-.0016,.005,.005)*slope;
    // Wind ruffles the surface in patches. Short ripples break up a broad
    // solar reflection without leaving a glittering grid in the distance.
    if(footprint<.029) {
        vec2 wind=vec2(dot(p,vec2(65.,-12.)),dot(p,vec2(37.,94.)));
        vec2 small=sin(wind-vec2(25.5,31.7)*t+2.2*shift.yx+1.4*slope.zw);
        n+=small*(.009+.004*shift.x)*(1.-smoothstep(.007,.029,footprint));
    }
    return n;
}

// XY = perturbation of the normal, Z = fragmentary bright wave tips.
// No history buffer, so a replay or a teleport never leaves a phantom wake.
vec3 rotorRipples(vec2 p,float t,float footprint,vec4 jet,vec4 motion) {
    if(jet.w<=0. || footprint>=.14) return vec3(0.);
    vec2 d=p-jet.xy;
    float reach=1.28+2.55*jet.z;
    float speed=length(motion.xy);
    vec2 along=motion.xy/max(.01,speed);
    float aft=max(0.,-dot(d,along));
    float trail=min(5.,speed*.42);
    // Compress only the downstream half of the footprint. Blend smoothly
    // through hover and let the reflected highlights stretch into the wake.
    float stretch=aft*trail/(reach+trail);
    vec2 q=d+along*stretch;
    float r=length(q);
    if(r>=reach) return vec3(0.);
    vec2 dir=q/max(r,.001);
    vec2 local=vec2(dot(q,motion.zw),dot(q,vec2(-motion.w,motion.z)));
    vec2 a=local/max(r,.001);
    float lobes=1.-8.*a.x*a.x*a.y*a.y;
    vec2 eddy=sin(vec2(7.1*local.x+4.4*local.y,9.3*local.y-5.8*local.x)
                  +vec2(3.2,-4.1)*t+lobes*.6);
    float radius=r+(.028*lobes+.022*eddy.x+.014*eddy.y)*min(1.,r*3.);
    float pulse=radius*18.6-13.5*t;
    float capillary=radius*36.2-18.9*t+1.6*eddy.y;
    float fine=1.-smoothstep(.021,.068,footprint);
    float rim=smoothstep(.22,.96,r/jet.z);
    float pressure=jet.w*(1.-smoothstep(.05,.14,footprint));
    float decay=pressure*(1.-smoothstep(.36*jet.z,reach,r))/(1.+.32*stretch);
    float ridge=sin(pulse)+fine*(.49*sin(capillary)+.24*eddy.x);
    float rough=.82+.18*eddy.y;
    vec2 normal=dir*(rim*.16*ridge*rough+.094*sin(3.14159*rim));
    normal+=.033*fine*eddy*(1.-smoothstep(jet.z,reach,r));
    // Centimetre-scale cross ripples inside the turbulent jet. Keep the
    // low-frequency ring visible when the small ripples are filtered away.
    float micro=1.-smoothstep(.006,.021,footprint);
    vec2 scatter=sin(vec2(84.*radius+35.*local.y,123.*radius-41.*local.x)
                     -vec2(29.,35.)*t+2.4*eddy.yx+sin(capillary));
    float spray=.5+.5*scatter.x*scatter.y;
    normal+=micro*.048*scatter*(.54+.46*rim);
    float tips=decay*rim*fine*smoothstep(.38,1.40,ridge)
              *(.42+.35*eddy.y+micro*(spray-.2));
    return vec3(normal*decay,tips);
}
)GL";
} // namespace ik::water
