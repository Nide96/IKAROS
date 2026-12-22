#pragma once
#include "sim.hpp"

namespace ik::vegetation {
// One sample per displayed pose, shared with the reflection pass. Unlike a
// water footprint the jet may strike a branch at any altitude or attitude.
struct alignas(16) Flow {
    glm::vec4 hub{};  // position, thrust response
    glm::vec4 jet{};  // unit exhaust direction, initial radius
    glm::vec4 wind{}; // horizontal breeze, strength, leaf response (seconds)
    void apply(auto &shader) const {
        shader.set("plantHub", hub);
        shader.set("plantJet", jet);
        shader.set("plantWind", wind);
    }
};
static_assert(sizeof(Flow) == 48);

inline Flow sample(const Flight &f, bool visible = true) {
    Flow flow{};
    const auto &a = f.a;
    if (f.env.breeze && !f.rush.active) {
        // Scripted routes set a pose without integrating the flight model.
        const V wind = f.wind == V(0) ? f.env.wind(a.p, f.streetTime(), f.perth) : f.wind;
        const double speed = horiz(wind);
        const double factor = 1. / sqrt(1. + sq(speed / 2.4));
        flow.wind = {wind.x * factor, wind.z * factor, speed * factor, 0.};
        // About 11 mm at 1 m/s. Keep the extra motion small in gusts,
        // independently of the size of the tree and the existing branch bend.
        if (flow.wind.z > 0.f)
            flow.wind.w = .022f / (1.f + flow.wind.z);
    }
    if (!visible || f.grounded || f.crashed || f.inWater() || a.rpm <= 0.)
        return flow;
    const double thrust = 4. * f.c.maxN * sq(a.rpm / f.c.maxRPM);
    const double power = 1. - exp(-2. * thrust / (gravity * f.c.totalMass()));
    const double drift = sqrt(1. + sq(horiz(a.v) / 12.) + sq(flow.wind.z / 6.));
    flow.hub = glm::vec4(a.p, power / drift);
    flow.jet = glm::vec4(-(a.q * up), sqrt(2.) * f.c.arm + .063);
    return flow;
}

// Also extracted at configure time for the Vulkan vertex shaders.
constexpr char plantGLSL[] = R"GL(
uniform vec4 plantHub,plantJet,plantWind;
vec2 breeze(vec2 localWave) {
    return mat2(plantWind.xy,vec2(-plantWind.y,plantWind.x))*localWave;
}
// A small sideways curl and lift at the free ends. Use the undeformed
// world position so neighbouring leaves differ without per-frame noise.
// Both passes use the same distance, even with the eye mirrored in water.
vec3 leafFlutter(vec3 rest, vec3 eye, float t, float tip) {
    vec3 d=rest-vec3(eye.x,abs(eye.y),eye.z);
    float r2=dot(d,d);
    if(tip<=0. || plantWind.w<=0. || r2>=1156.) return vec3(0.);
    float gain=plantWind.w*tip*(1.-smoothstep(100.,1156.,r2));
    vec2 phase=vec2(dot(rest,vec3(1.63,.93,-.74)),dot(rest,vec3(-.84,2.52,1.97)));
    vec2 wave=sin(phase-vec2(6.9,10.6)*t);
    vec2 drift=breeze(vec2(.26*wave.y,.72*wave.x+.22*wave.y));
    return gain*vec3(drift.x,plantWind.z*(.5*wave.y-.16*wave.x),drift.y);
}
vec3 downwash(vec3 point) {
    vec3 d=point-plantHub.xyz;
    if(plantHub.w<=0. || dot(d,d)>19.) return vec3(0.);
    float axial=dot(d,plantJet.xyz);
    if(axial<=0. || axial>=4.) return vec3(0.);
    vec3 radial=d-axial*plantJet.xyz;
    radial.xz-=plantWind.xy*(.04*axial);
    radial/=plantJet.w+.32*axial;
    float w=plantHub.w*smoothstep(0.,.16,axial)*(1.-smoothstep(.45,4.,axial));
    w*=1.-smoothstep(.03,1.,dot(radial,radial));
    return w*(.105*plantJet.xyz+.36*radial);
}
)GL";
} // namespace ik::vegetation
