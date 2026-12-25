#pragma once
#include "world.hpp"
#include <optional>

namespace ik::gpu {
// Three seconds of motion at normal flight speeds. Limit the look-ahead
// to one tile even on fast demo passes. Only explicit cuts can jump farther.
inline F predictedTravel(F velocity) {
    F travel = velocity * 3.f;
    return travel / max(1.f, glm::length(travel) / 192.f);
}

// Two points on the projected flight path. A yaw of the camera alone
// does not turn the aircraft. Observe changes in ground velocity instead.
struct FlightPath {
    F travel, early;
    bool seek = false;
};
struct Tracker {
    F previousEye{}, previousVelocity{};
    double previousTime = -1.;
    float turn = 0.f;

    FlightPath observe(F eye, F velocity, double seconds) {
        const F straight = predictedTravel(velocity);
        const float dt = float(seconds - previousTime);
        const F2 from(previousVelocity.x, previousVelocity.z), to(velocity.x, velocity.z);
        const float speed = glm::length(velocity);
        const bool seek = previousTime >= 0. && seconds >= 0. && (dt < 0.f || dt > .25f);
        // A replay seek, camera cut, stop or reversal discards angular
        // history. Without an explicit flight clock keep the linear path.
        const bool valid = previousTime >= 0. && dt > 0.f && dt <= .25f && glm::dot(from, to) > 4.f &&
                           glm::dot(to, to) > 9.f && glm::distance(eye, previousEye) < 4.f + 2.f * dt * speed;
        previousEye = eye;
        previousVelocity = velocity;
        previousTime = seconds;
        if (valid) {
            const float rate = atan2f(from.x * to.y - from.y * to.x, glm::dot(from, to)) / dt;
            turn = std::abs(rate) < 2.8f ? std::lerp(turn, rate, dt / (.095f + dt)) : 0.f;
        } else
            turn = 0.f;
        const float angle = std::clamp(turn * min(3.f, 192.f / max(1.f, speed)), -1.65f, 1.65f);
        if (std::abs(angle) < .02f)
            return {straight, seek ? F(0) : .5f * straight, seek};
        // Integrate a constant turn rate, retaining linear climb. Both
        // chords are shorter than the original 192 m look-ahead budget.
        const F side(-straight.z, 0.f, straight.x);
        auto chord = [&](float u) {
            const float a = u * angle;
            F d = (sinf(a) * straight + (1.f - cosf(a)) * side) / angle;
            d.y = straight.y * u;
            return d;
        };
        return {chord(1.f), chord(.5f)};
    }
};
} // namespace ik::gpu
