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
        eye, seconds, range, [&](F point, F axis, double speed, double walk, unsigned seed) {
            F forward(axis.x, 0, axis.z);
            callback(paris_walk::Place{point, forward, axis.y * forward, speed}, walk, seed, false);
        });
}
} // namespace ik::perth_life
