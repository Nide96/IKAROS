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
} // namespace ik::gpu
