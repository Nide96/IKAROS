#pragma once
#include "acro_air.hpp"

namespace ik::acro_drive {
using Quad = std::array<double, 4>;
constexpr double timeConstant = .040;

// Only the change shared by all four rotors is identified by the axial
// acceleration. Keep phase 2 response for the differential PID corrections.
// Both parts have the same sign, so neither can push RPM past the target.
inline void advance(Quad &rpm, const Quad &goal, double dt, double motorTau, bool drive,
                    double collectiveTau = timeConstant) {
    Quad error;
    for (int i = 0; i < 4; ++i)
        error[i] = goal[i] - rpm[i];
    double common = 0.;
    if (drive) {
        const auto [low, high] = std::minmax_element(error.begin(), error.end());
        common = max(0., *low) + min(0., *high);
    }
    const double shared = common == 0. ? 0. : common * (1. - exp(-dt / (motorTau * (collectiveTau / .031))));
    const double rise = 1. - exp(-dt / motorTau);
    const double fall = 1. - exp(-dt / (1.26 * motorTau));
    for (int i = 0; i < 4; ++i)
        rpm[i] += shared + (error[i] - common) * (error[i] > 0. ? rise : fall);
}

constexpr double quarter = acro_air::referenceMass / 4.;
constexpr double commandScale = 75.870806; // m/s² per squared command proxy, offline calibration
constexpr double axial = .290202;          // 1/s per unit of that proxy
constexpr double frame = .023399;          // 1/m
constexpr double advanceLoss = .019833;    // 1/m
constexpr double translation = .018328;    // phase 3, 1/m
constexpr double liftSlope = .018902;      // phase 4, 1/m at reference hover
constexpr double liftLimit = .20;          // fraction of each rotor's static thrust

// Phase 5. Only the mean thrust deficit is identified from the piloted
// recordings. The old per-hub fluctuations remain separate from this fit.
constexpr double wakeTime = .040, wakeLoss = .15;
inline double wakeTarget(double axialSpeed, double inPlaneSpeed) {
    return sm(1.25, 4.7, -axialSpeed) * (1. - sm(1.2, 6., inPlaneSpeed));
}
inline double wakeStep(double level, double target, double dt) {
    return level + (target - level) * (-std::expm1(-dt / wakeTime));
}

// Body axes pitch, yaw, roll. Retain correction while the aircraft is
// braking after stick release, fade out as the pilot takes over yaw.
inline double rollWeight(V setpoint, V gyro) {
    return sm(2., 5., max(abs(setpoint.z), abs(gyro.z))) * (1. - sm(.10, .60, abs(setpoint.y)));
}
// After the roll stops, the four motors are still settling. Keep the
// pitch damping through this short transient, never through a pilot turn.
inline double brakingWeight(double previous, double rolling, V setpoint, double dt) {
    if (previous <= rolling || previous < 1e-6)
        return rolling;
    return max(rolling, previous * exp(-dt / .030) * (1. - sm(.10, .60, abs(setpoint.y))));
}
constexpr double yawP = 1., yawD = .5, pitchHold = .75, rotorFeedback = .25;

// Keep the low-speed linear damping. Restore the original quadratic
// coefficient progressively outside the measured axial speed envelope.
inline double drag(double v, double tuning) {
    constexpr double k = acro_air::referenceMass * frame;
    const double resistance = k * sq(v) + (.085 - k) * sq(max(0., abs(v) - 15.));
    return -.042 * v - (tuning / .085) * std::copysign(resistance, v);
}

// Static thrust scales with RPM². Subtracting a positive inflow squared
// is equivalent to an advance-ratio loss without division near zero RPM.
inline double remaining(double still, double inflow) {
    return max(0., still - quarter * advanceLoss * sq(max(0., inflow)));
}

// A quadratic speed term alone drives weak motors into the 130% stop.
// Scale by rotor speed relative to nominal hover, then saturate only the
// in-plane increment. Axial inflow can still unload the rotor at speed.
inline double lift(double still, double planar2) {
    if (still <= 0. || planar2 <= 0.)
        return 0.;
    const double ratio = min(2., sqrt(still / (quarter * gravity)));
    const double raw = quarter * liftSlope * ratio * planar2;
    const double limit = liftLimit * still;
    return raw * limit / sqrt(sq(raw) + sq(limit));
}

inline double induced(double still, V local, bool bounded = false) {
    const double speed = sqrt(still / (quarter * commandScale));
    const double planar2 = min(400., sq(local.x) + sq(local.z));
    if (bounded)
        return lift(still, planar2) - quarter * axial * speed * local.y;
    return quarter * (translation * planar2 - axial * speed * local.y);
}

// Body coordinates: right, up, back. Attitude has already transformed
// the air velocity. The integrator projects the resulting force once.
inline double thrust(double still, V local, bool bounded = true) {
    return clamp(remaining(still, local.y) + induced(still, local, bounded), 0., 1.30 * still);
}
} // namespace ik::acro_drive
