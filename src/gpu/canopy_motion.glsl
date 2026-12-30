// One pose for the visible tree, its reflection and its close sun caster.
// The cached horizon and weather cover set options.x to -1 and stay at rest.
layout(std140,set=1,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
    vec4 plantHub,plantJet,plantWind;
};
#include "vegetation.glsl"

// Keep a coherent travelling gust across neighbouring crowns. The phase
// never depends on the draw order or instantaneous wind direction.
vec2 boughWave(vec2 base) {
    float t=eyeTime.w;
    float gust=sin(dot(base,vec2(.159,.042))-1.61*t);
    float branch=sin(dot(base,vec2(.49,-.23))-2.74*t);
    float swell=sin(dot(base,vec2(.055,.078))-.72*t);
    return vec2((.32+gust+.31*branch)*(1.+.26*swell),branch);
}
vec3 rotorLeaves(vec3 p) {
    vec3 jet=downwash(p);
    if(dot(jet,jet)<1.e-10) return jet;
    // The wake pulses and curls around the thrust axis, including in calm
    // weather. The envelope still comes from actual attitude, RPM and drift.
    float phase=dot(p-plantHub.xyz,vec3(3.2,5.1,-2.5))-11.3*eyeTime.w;
    return jet*(1.+.17*sin(phase))+.23*cos(phase)*cross(plantJet.xyz,jet);
}

void cityCanopy(inout vec3 pos,inout vec3 normal,vec3 local,float scale,int material) {
    vec3 rest=pos;
    vec2 delta=base.xz-eyeTime.xz;
    float radius2=dot(delta,delta);
    float weight=1.-smoothstep(10000.,62500.,radius2);
    if(effects.x>.5 && weight>0. && plantWind.z>0.) {
        vec2 wave=boughWave(base.xz);
        float strength=weight*(.013+.015*options.z+.006*options.w);
        vec2 bend=strength*breeze(vec2(wave.x,-.33*wave.y));
        // Let the bole stiffen in strong gusts. A slope bounded by .08
        // keeps the wide Paris crowns inside their existing culling sphere.
        if(options.x>.5) bend*=inversesqrt(1.+156.25*dot(bend,bend));
        // Quadratic bending fixes the trunk foot and its tangent.
        float h=max(position.y,0.);
        float u=h/(5.+h);
        pos.xz+=bend*(1.5*scale*h*u);
        normal.y-=dot(normal.xz,bend)*(1.5*u*(2.-u));
        normal=normalize(normal);
    }
    if(material>=32 && uv.y>.5 && radius2<6400. && plantWind.z>0.) {
        float strength=1.-smoothstep(1225.,6400.,radius2);
        // A shared pulse at the twig and a small twist across its tips.
        // Both views and the close caster use the same object-space phase.
        float phase=dot(local,vec3(1.43,.88,.46))+dot(base.xz,vec2(.31,.17))-eyeTime.w*4.87;
        if(options.x>.5) phase+=albedo.a*6.2831853;
        float flutter=strength*sin(phase)*scale*(.024+.022*options.z);
        pos.xz+=breeze(vec2(1.,.26))*flutter;
        if(options.x>.5) pos.y+=plantWind.z*flutter*(uv.x-.5);
    }
    if(material>=32 || material==6) {
        float flex=material>=32 ? clamp(uv.y,0.,1.) : .42*smoothstep(.15,1.8,position.y);
        pos+=flex*rotorLeaves(pos);
        // Palms and shrubs have no leaf UVs. Keep their stem axis still.
        float tip=material>=32 ? flex : flex*smoothstep(.15,.95,length(position.xz));
        pos+=leafFlutter(rest,eyeTime.xyz,eyeTime.w,tip*(1.-.75*options.w));
    }
}

void alpineCanopy(inout vec3 pos,float scale) {
    vec3 rest=pos;
    vec2 delta=base.xz-eyeTime.xz;
    float wind=1.-smoothstep(2304.,29241.,dot(delta,delta));
    if(wind>0. && (plantWind.z>0. || options.w>0.)) {
        vec2 wave=boughWave(base.xz);
        float h=max(position.y,0.);
        float strength=wind*scale*(.009+.011*options.z+.006*options.w);
        pos.xz+=strength*.1*h*h*breeze(vec2(wave.x,-.33*wave.y));
        pos.y+=strength*albedo.a*albedo.a*(plantWind.z*wave.y*1.52-2.85*options.w);
    }
    pos+=albedo.a*albedo.a*smoothstep(.1,.8,position.y)*rotorLeaves(pos);
    // The branch attachment has weight .08, the terminal shoot 1.
    float snow=max(options.w,smoothstep(120.,165.,rest.y));
    float tip=.55*smoothstep(.12,1.,albedo.a)*(1.-.75*snow);
    pos+=leafFlutter(rest,eyeTime.xyz,eyeTime.w,tip);
}
