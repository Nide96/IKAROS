#pragma once
#include "world.hpp"

namespace ik::acro_air {
// Body axes: right, up, back. The in-plane wrench is evaluated at the same
// four X-mixer locations as thrust. The vertical drag law stays in Flight.
struct Wrench {
    V force{0}, moment{0};
};

inline V baseline(V air, V drag) {
    return -drag * glm::abs(air) * air - .042 * air;
}

inline V hub(int i, double arm) {
    return {i == 0 || i == 3 ? -arm : arm, 0., i < 2 ? -arm : arm};
}

// Specific drag fitted on TII 01p/07p/13p. See docs/v38 for the reference
// mass, the motor command proxy, coordinate conventions and validation.
constexpr double referenceMass = .665;
constexpr V frame{.005771, 0., .004041}; // 1/m
constexpr V rotor{.283906, 0., .145104}; // 1/s, all four hubs at hover

inline Wrench planar(V air, V omega, double arm, V drag, const std::array<double, 4> &rpm, double hoverRpm) {
    const V tuning(drag.x / .040, 0., drag.z / .033);
    const double speed = glm::length(air);
    // Keep a positive quadratic resistance beyond the measured envelope.
    // A squared excess avoids a discontinuity in force or slope at 20 m/s.
    const double excess = speed > 20. ? sq(speed - 20.) / speed : 0.;
    Wrench out;
    out.force =
        -(frame * tuning * (referenceMass * speed) + V(drag.x, 0., drag.z) * excess + V(.042, 0., .042)) *
        air;
    const V perRpm = rotor * tuning * (referenceMass / (4. * hoverRpm));
    for (int i = 0; i < 4; ++i) {
        const V r = hub(i, arm);
        const V load = -perRpm * rpm[i] * (air + glm::cross(omega, r));
        out.force += load;
        out.moment += glm::cross(r, load);
    }
    return out;
}

constexpr double range = .35;
inline double groundGain(double gap, double alignment) {
    // gap is measured along the surface normal, alignment is n dot rotorUp.
    if (gap < 0. || alignment <= 0. || gap >= range * alignment)
        return 1.;
    const double distance = gap / alignment;
    return 1. + .13 * sq(alignment) * exp(-distance / .19) * (1. - sm(.18, range, distance));
}
} // namespace ik::acro_air
