#pragma once
#include "city_routes.hpp"

namespace ik::gpu::profiles {
// A camera course, independent of input, frame pacing and the physics
// integrator. Both profiles use every pose at the same simulation time.
enum class Section { Seine, Quay, Chalet, Butte };
inline const char *name(Section s) {
    switch (s) {
    case Section::Seine:
        return "seine";
    case Section::Quay:
        return "quay";
    case Section::Butte:
        return "butte";
    default:
        return "chalet";
    }
}
inline V position(Section s, double t) {
    double u = t / 3.;
    switch (s) {
    case Section::Seine:
        // Third span. The afternoon sun is at (-.93,.48,.64).
        return ienaBank + (77.90 + 1.6 * sin(pi * u)) * acrossIena + (35. - 70. * u) * upstream +
               (2.12 + .37 * cos(2 * pi * u)) * up;
    case Section::Quay:
        return V(61.5 + 3.1 * cos(2 * pi * u), 2.25 + .32 * cos(2 * pi * u), -49. - 68. * u);
    case Section::Chalet:
        return V(-6. + 23. * u, 4.35 - 1.6 * sin(pi * u), -96. + 18. * u);
    case Section::Butte:
        return V(3930.28 + 4. * sin(pi * u), 98. + 6. * u, -3222.11 + 12. * u);
    }
    return {};
}
inline Pose at(Section s, double t, bool roll = false) {
    Pose a{};
    a.p = position(s, t);
    a.v = (position(s, t + .001) - position(s, t - .001)) * 500.;
    a.rpm = 10800;
    auto front = glm::normalize(a.v);
    if (s == Section::Chalet)
        front = glm::normalize(stations[0] + up - a.p);
    else if (s == Section::Butte)
        front = glm::normalize(glm::mix(V(4200, 28, 400), V(337, 138, -156), sm(0., 3., t)) - a.p);
    const double rollAngle = roll ? 2. * pi * sm(.5, 2.5, t) : 0.;
    a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y), right) *
          glm::angleAxis(rollAngle, ahead) * glm::angleAxis(-.113, right);
    return a;
}
} // namespace ik::gpu::profiles
