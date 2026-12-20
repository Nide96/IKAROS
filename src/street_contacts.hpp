#pragma once
#include "actor_probe.hpp"
#include "water_motion.hpp"
#include "perth_walk.hpp"

namespace ik {
// Work in local metres for the animated limbs. The renderer uses the same
// skeleton at all three detail levels. Shadows are deliberately excluded.
inline bool touchesWalker(ActorProbe &body, const paris_walk::Place &place, double walk, unsigned seed,
                          int weather, bool covered) {
    using namespace paris_walk;
    float phase = phaseFor(walk, seed);
    F hip = hipAt(phase);
    V h(hip);
    if (body.capsule(h, h + V(0, .39, .04), .19) ||
        body.capsule(h + V(0, .61, .07), h + V(0, .73, .07), .112) ||
        (unit(seed + 6) < .39 && body.box(h + V(0, .29, -.17), V(.14, .20, .09))))
        return true;
    const bool umbrella = hasUmbrella(seed, weather, covered);
    F side = glm::cross(place.forward, F(up));
    F slope(glm::dot(place.gradient, side), 0, glm::dot(place.gradient, place.forward));
    for (int i = 0; i < 2; ++i) {
        const auto limb = limbs(i, hip, phase, strideFor(seed), slope, umbrella);
        V ankle(limb.ankle), hand(limb.hand);
        if (body.capsule(V(limb.socket), V(limb.knee), .086) || body.capsule(V(limb.knee), ankle, .067) ||
            body.capsule(ankle - V(0, .02, 0), ankle + V(0, -.03, .15), .061) ||
            body.capsule(V(limb.shoulder), V(limb.elbow), .082) || body.capsule(V(limb.elbow), hand, .064))
            return true;
        if (umbrella && i) {
            V peak = hand + V(-.11, .81, -.145);
            if (body.capsule(hand, peak, .009))
                return true;
            // Radial section of the same two sloping rings as Figure::canopy.
            V radial = body.point - peak;
            radial.y = 0;
            radial = glm::length(radial) > .0001 ? glm::normalize(radial) : right;
            V ridge = peak + .34 * radial - .074 * up;
            if (body.capsule(peak, ridge, .005) ||
                body.capsule(ridge, peak + .526 * radial - .232 * up, .005))
                return true;
        }
    }
    return false;
}

inline bool touchesBike(ActorProbe &bike, double slope) {
    // Wheel discs end well below the rider. Leave the space above both
    // wheels open instead of enclosing the whole bicycle in one tall box.
    for (double z : {-.53, .53}) {
        V center(0, .34 + slope * z, z);
        V radial = bike.point - center;
        radial.x = 0;
        V rim = center + radial * (.34 / max(.34, glm::length(radial)));
        if (bike.capsule(center, rim, .033))
            return true;
    }
    V stem(0, 1.007, .411), hip(0, 1.007, -.165);
    return bike.capsule(hip, {0, 1.38, .078}, .193) || bike.capsule({0, 1.44, .2}, {0, 1.52, .205}, .116) ||
           bike.capsule({0, .30, -.06}, hip, .145) || bike.capsule({0, .30, -.06}, stem, .065) ||
           bike.capsule(stem - .278 * right, stem + .278 * right, .028) ||
           bike.capsule({0, 1.34, .1}, stem, .14);
}
inline ActorHit streetContact(V point, V radius, double seconds, bool paris, bool network, bool race,
                              int weather, bool waterfront = true) {
    ActorHit hit;
    auto walker = [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
        if (hit.cause)
            return;
        const double scale = paris_walk::scaleFor(seed);
        V forward(p.forward);
        glm::dmat3 basis(glm::cross(forward, up), up, forward);
        ActorProbe body{glm::transpose(basis) * (point - V(p.point)) / scale, radius / scale};
        if (touchesWalker(body, p, walk, seed, weather, covered))
            hit = {"Impact avec un passant", basis * body.normal, p.speed * forward};
    };
    if (!paris) {
        perth_life::streets(F(point), seconds, 3.f, walker);
        if (waterfront && !hit.cause)
            perth_life::visit(F(point), seconds, 3.f, walker);
        return hit;
    }
    paris_walk::visit(F(point), seconds, 3.f, race, walker);
    if (network && !hit.cause)
        promenade::visit(F(point), seconds, 3.f, walker);
    if (network && !hit.cause)
        cycles::visit(F(point), seconds, 3.f, [&](F p, F forward, F gradient, double d, unsigned i) {
            V axis(forward);
            glm::dmat3 basis(glm::cross(axis, up), up, axis);
            ActorProbe bike{glm::transpose(basis) * (point - V(p)), radius};
            if (!hit.cause && touchesBike(bike, glm::dot(forward, gradient))) {
                double speed = (cycles::distanceAt(i, seconds + step) - d) / step;
                hit = {"Impact avec un cycliste", basis * bike.normal, speed * axis};
            }
        });
    return hit;
}
} // namespace ik
