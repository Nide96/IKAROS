#pragma once
#include "blue_hour.hpp"
namespace ik::blue {
// Deterministic reference flight, same sticks, terrain and controller as manual GPS.
inline Sticks input(const Flight &f) {
    auto nose = Flight::flatForward(f.a.q);
    const V delta = zone - f.a.p;
    const auto side = glm::cross(nose, up);
    double climb = std::clamp(delta.y * .27, -1., 1.);
    auto axis = [&](V direction) {
        double d = glm::dot(delta, direction);
        return f.a.p.y < 60. || horiz(delta) < 1. ? 0. : std::clamp(.055 * d, -.78, .78);
    };
    return {std::abs(delta.y) < .2 ? 0. : climb, 0., axis(side), axis(nose)};
}
} // namespace ik::blue
