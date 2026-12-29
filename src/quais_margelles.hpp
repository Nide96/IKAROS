#pragma once
#include "actor_probe.hpp"
#include <array>

// Coordinates of the outer arris of the coping, in the same frame as the
// permanent quays. One shared profile for the visible face and flight contacts.
namespace ik::quais_margelles {
struct Reach {
    F p, q;
    float width, sign;
    F axis() const { return glm::normalize((q - p) * F(1, 0, 1)); }
    float length() const { return glm::length((q - p) * F(1, 0, 1)); }
    F inward() const { return sign * glm::cross(axis(), F(up)); }
    float height(float u) const { return glm::mix(p.y, q.y, glm::clamp(u / length(), 0.f, 1.f)); }
    F at(float u, float v, float y) const { return p * F(1, 0, 1) + u * axis() + v * inward() + y * F(up); }
};
inline Reach edge(float x, float z, float slope, F a, F b, float width) {
    auto u = glm::normalize(F(1, 0, slope)), v = glm::cross(u, F(up));
    auto point = [&](F k) { return F(x, k.y, z) + k.x * u + k.z * v; };
    return {point(a), point(b), width, -1};
}
inline const std::array<Reach, 12> reaches{{
    {{1608, 2.053, -687.89}, {1705, 2.053, -690.19}, 2.12f, 1},
    {{1764, 2.147, -692.03}, {1940, 2.147, -697.07}, 2.22f, 1},
    edge(2950.877, -405.022, .52344, {-7, 1.36, 3.83}, {38, 1.642, 4.14}, 1.26),
    // The shore slopes away from the straight abutment at both ends.
    // Return the cap into the surveyed ground, below the existing paving.
    edge(3168.38, -320.994, .36606, {-12, 1.937, 3.47}, {-3, 2.038, 6.93}, 1.40),
    edge(3168.38, -320.994, .36606, {-3, 2.038, 6.93}, {32, 2.046, 7.53}, 1.40),
    edge(3168.38, -320.994, .36606, {32, 2.046, 7.53}, {44, 1.949, 3.48}, 1.40),
    edge(3516.027, -222.036, .31589, {-25, 2.194, 7.32}, {11, 2.24, 2.52}, 1.27),
    edge(3516.027, -222.036, .31589, {11, 2.24, 2.52}, {35, 2.185, 3.25}, 1.27),
    // Iéna, Bourdonnais and the Trocadéro bank.
    {{140.30163f, 1.026f, -243.38885f}, {162.13204f, 1.026f, -266.53863f}, 5.30f, 1},
    {{247.92957f, 1.935f, -356.62567f}, {273.88390f, 1.935f, -383.71161f}, 4.30f, 1},
    {{208.94725f, 1.785f, -472.49998f}, {237.60604f, 1.785f, -506.09554f}, 6.45f, -1},
    {{11.35341f, 1.480f, -252.76876f}, {31.54370f, 1.480f, -277.86179f}, 4.00f, -1},
}};
inline ActorHit contact(V p, V radius) {
    if (p.y > 2.7 || p.y < -.65 || p.x < 0 || p.x > 3560 || p.z < -703 || p.z > -198 ||
        (p.x > 300 && p.x < 1600))
        return {};
    for (auto &r : reaches) {
        if (p.x < r.p.x - 3 || p.x > r.q.x + 3)
            continue;
        glm::dmat3 frame(r.axis(), up, r.inward());
        ActorProbe d{glm::transpose(frame) * (p - V(r.p.x, 0, r.p.z)), radius};
        double height = r.height(float(d.point.x)), half = r.length() * .5;
        if (d.box({half, (height - .4) * .5, r.width * .5}, {half, (height + .4) * .5, r.width * .5}))
            return {"Impact sur la rive en pierre", frame * d.normal};
    }
    return {};
}
} // namespace ik::quais_margelles
