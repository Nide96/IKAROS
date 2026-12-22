#pragma once
#include "world.hpp"

namespace ik {
// The open passage under the Meurice. Stations are metres west of the
// eastern entrance. All four timing planes use the same local frame.
struct Rivoli {
    static constexpr V origin{2895.365, 9., -858.602};
    static inline const V axis = glm::normalize(V(-128.724, 0., -64.508));
    static inline const V side = glm::cross(axis, up);
    // Consecutive scoring apertures do not overlap vertically.
    static constexpr std::array<double, 4> height{9., 9.55, 7.85, 9.75};
    static constexpr double radius = .80;
    static double distance(V p) { return glm::dot(p - origin, axis); }
    static V ring(int gate) { return origin + axis * (3. + 45. * gate) + up * (height[gate] - origin.y); }
};
} // namespace ik
