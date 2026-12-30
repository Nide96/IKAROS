#pragma once
#include "sim.hpp"

namespace ik::water {
struct Wash {
    glm::vec4 jet{};    // Centre XZ, rayon en mètres, intensité.
    glm::vec4 motion{}; // Vitesse XZ en m/s, axe droit unitaire projeté sur XZ.
};

// Keep the total pressure from wash(). Split it among the four jets using
// the individual RPMs in Flight and replay, in the same X/Z order as the
// mixer. Scripted poses may only specify the mean RPM.
inline glm::vec4 rotorLoads(const Flight &f) {
    glm::vec4 rpm(f.rpm[0], f.rpm[1], f.rpm[2], f.rpm[3]);
    const float energy = glm::dot(rpm, rpm);
    return energy > 1.f ? rpm * rpm * (4.f / energy) : glm::vec4(1.f);
}

// Evaluate from the displayed flight alone, including replays and camera cuts.
inline Wash wash(const Flight &f) {
    const Pose &a = f.a;
    constexpr double reach = 3.5;
    if (f.grounded || f.crashed || f.inWater() || a.rpm <= 0. || a.p.y <= 0. || a.p.y >= reach)
        return {};
    const V axis = a.q * up;
    if (axis.y <= .25 || a.p.y >= reach * axis.y)
        return {};

    // Trace the rotor axis down to Y = 0. The breeze deflects the jet during
    // its short trip to the surface (about 40 ms per metre).
    const double travel = a.p.y / axis.y;
    const double radius = sqrt(2.) * f.c.arm + .063 + .26 * travel;
    V centre = a.p + travel * (.04 * f.wind - axis);
    centre.y = 0.;
    auto crossesPad = [&](V dock) {
        return a.p.y >= dock.y && horiz(glm::mix(centre, a.p, dock.y / a.p.y) - dock) <= pad;
    };
    if (f.perth ? crossesPad(f.port()) : (crossesPad(start) || crossesPad(finish)))
        return {};
    // At steep angles the aircraft can still be over a bank while the
    // projected footprint clears it. Only then pay for a second ground query.
    auto blocked = [&](V p) {
        if (f.perth)
            return bool(perthMap(f.paris).below({p.x, a.p.y, p.z}, a.p.y));
        return cabinContact({p.x, 0., p.z}) || height(p.x, p.z) >= 0.;
    };
    if (blocked(centre) || (horiz(centre - a.p) > radius && blocked(a.p)))
        return {};

    // The mean RPM is present even in scripted routes. Estimate thrust using
    // the same quadratic law as Flight, then spread the footprint with height.
    const double thrust = 4. * f.c.maxN * sq(a.rpm / f.c.maxRPM);
    const double power = 1. - exp(-2. * thrust / (gravity * f.c.totalMass()));
    const double drift = sqrt(1. + sq(horiz(a.v) / 12.) + sq(horiz(f.wind) / 6.));
    const double intensity = power * sm(.25, .95, axis.y) * (1. - sm(.15, reach, travel)) / drift;
    const V side = a.q * right;
    const double length = horiz(side);
    return {{centre.x, centre.z, radius, intensity}, {a.v.x, a.v.z, side.x / length, side.z / length}};
}
} // namespace ik::water
