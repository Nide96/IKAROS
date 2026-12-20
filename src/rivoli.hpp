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
    bool active = false;
    int first = 0, next = 0;
    double start = -1., last = -1.;
    std::array<double, 3> split{};
    bool complete() const { return next == 4; }
    int cleared() const { return std::max(next - 1, first); }
    double elapsed(double now) const { return start < 0 ? 0. : (complete() ? last : now) - start; }
    void begin(int sector) {
        *this = {};
        active = true;
        first = next = std::clamp(sector, 0, 2);
    }
    // Called after physical contact resolution, at 480 Hz. Interpolate the
    // intersection, not the HUD clock or the 30 Hz Blackbox samples.
    const char *advance(V before, V now, double time, double dt) {
        if (complete())
            return nullptr;
        if (distance(now) < 45. * first - .8 || std::abs(glm::dot(now - origin, side)) > 1.53)
            return "Sortie de la galerie";
        V target = ring(next);
        double from = glm::dot(before - target, axis), to = glm::dot(now - target, axis);
        if (from >= 0. || to < 0.)
            return nullptr;
        double part = -from / (to - from);
        V miss = glm::mix(before, now, part) - target;
        if (glm::dot(miss, miss) > radius * radius)
            return "Porte manquée";
        double crossing = time - (1. - part) * dt;
        if (next == first)
            start = crossing;
        else
            split[next - 1] = crossing - last;
        last = crossing;
        ++next;
        return nullptr;
    }
};
} // namespace ik
