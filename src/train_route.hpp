#pragma once
#include "train_follow.hpp"

namespace ik::train {
// Feed forward the train speed and correct the measured tracking error with
// ordinary Sport sticks. No pose override after takeoff.
inline Sticks input(const Flight &f) {
    const auto &s = line();
    const auto now = s.motion(f.streetTime());
    const V goal = tail(now) - gap * s.direction + (height - 2.1) * up;
    const V error = goal - f.a.p;
    const V front = Flight::flatForward(f.a.q), side = glm::cross(front, up);
    const double v = s.motion(f.streetTime() + .30).speed;
    V command = (s.direction * v + 1.6 * error) / f.sportSpeed();
    return {clamp(.27 * error.y - .06 * f.a.v.y, -.7, .7), glm::dot(s.direction, side),
            glm::dot(command, side), glm::dot(command, front)};
}
} // namespace ik::train
