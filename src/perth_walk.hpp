#pragma once
#include "paris_traffic.hpp"
#include "street_motion.hpp"

namespace ik::perth_life {
// The same kerb-relative tracks feed both the fixed-step contact solver
// and the worker building the moving bodies. The tide never affects them.
inline const ParisTraffic &footpaths() {
    static const ParisTraffic paths(resource("assets/perth/walks.ikt"), true);
    return paths;
}
inline void streets(F eye, double seconds, float range, auto callback) {
    footpaths().pedestrians(
        eye, seconds, range,
        [&](F point, F axis, double speed, double walk, unsigned seed, double rate, int destination) {
            F forward(axis.x, 0, axis.z);
            paris_walk::Place p{
                point,      forward, axis.y * forward, speed, paris_walk::manner(seed, seconds, rate),
                destination};
            // The street archive already separates the two flows. Keep both
            // feet on its measured line, draw the shoulder and arm in as the
            // other person passes. Use the same index even at a culling edge.
            footpaths().pedestrians(
                point, seconds, 3.f, [&](F q, F facing, double, double, unsigned id, double, int) {
                    if (id == seed || glm::dot(forward, facing) > -.4f)
                        return;
                    F d = q - point;
                    float amount = float(1. - sm(1.45, 3., glm::length(d)));
                    if (amount <= p.passing)
                        return;
                    p.passing = amount;
                    p.manner.lean =
                        -.75f * amount * std::clamp(glm::dot(d, glm::cross(forward, F(0, 1, 0))), -1.f, 1.f);
                });
            p.manner.swing *= 1.f - .4f * p.passing;
            callback(p, walk, seed, false);
        });
}
} // namespace ik::perth_life
