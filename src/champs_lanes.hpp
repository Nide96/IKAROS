#pragma once
#include "world.hpp"

namespace ik::champs {
// Registration from the IKT / IKV survey to the newer street plan. Apply
// once, before tangents and collision bounds. Keep sample indices, signal
// phases and the archived SUMO schedules intact. Nothing to fit in flight.
inline constexpr F origin{392.22036f, 0, -1881.3108f}, axis{.89684878f, 0, .44233728f},
    side{-axis.z, 0, axis.x};
inline void alignLanes(auto &path, auto position) {
    // Identify the direction on a straight between two refuges, not on
    // the bend entering the roundabout or the approach to Concorde.
    int through = 0;
    bool near = false;
    for (auto &point : path) {
        const F d = position(point) - origin;
        if (d.x < 105 || d.x > 1920 || std::abs(d.z) > 1010)
            continue;
        const float s = glm::dot(d, axis), t = glm::dot(d, side);
        if (std::abs(t) < 70)
            near = true;
        if (s > 1310 && s < 1420 && std::abs(t) < 3.5f)
            through += t > 0 ? 1 : -1;
    }
    if (!near)
        return;
    auto band = [](float x, float a, float b, float c, float d) {
        return float(sm(a, b, x) * (1. - sm(c, d, x)));
    };
    for (auto &point : path) {
        F &p = position(point);
        const float s = glm::dot(p - origin, axis), t = glm::dot(p - origin, side);
        if (s < 170 || s > 2065 || std::abs(t) > 70)
            continue;
        // A narrow splitter at the north fork and three asymmetric kerbs.
        const float ds = 1.94f * band(s, 1184, 1197, 1214, 1224) * band(t, -69, -53, -31, -16) -
                         2.29f * band(s, 1583, 1592, 1598, 1608) * band(t, 3, 14, 30, 46) -
                         1.32f * band(s, 900, 916, 929, 944) * band(t, 2, 14, 36, 49) -
                         1.41f * band(s, 171, 180, 195, 206) * band(t, -47, -36, -13, 1);
        float dt = 0;
        if (through < 0)
            dt = -band(s, 1246, 1257, 2022, 2065) * float(sm(-67, -7, t) * (1.55 + .86 * sm(1285, 1490, s)));
        else if (through > 0)
            dt = 1.14f * band(s, 1246, 1257, 1504, 1527);
        p += ds * axis + dt * side;
    }
}
} // namespace ik::champs
