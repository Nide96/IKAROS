#pragma once
#include "actor_probe.hpp"
#include <algorithm>
#include <span>

namespace ik::storefront {
enum class Type : uint8_t { Cafe, Kitchen, Bakery, Flowers, Books };
struct Front {
    F wall, normal;
    Type type;
    uint8_t style, sign;
    bool terrace;
    F axis() const { return {normal.z, 0.f, -normal.x}; }
    F at(float x, float y, float z) const { return wall + x * axis() + y * F(up) + z * normal; }
    bool awning() const { return type == Type::Kitchen || type == Type::Cafe; }
    F table() const { return at(0, 0, 2.62); }
};
#include "storefront_data.inc"

inline std::span<const Front> locations(bool french) {
    return french ? std::span<const Front>(paris) : perth;
}
inline void visit(bool french, F point, float radius, auto callback) {
    auto list = locations(french);
    auto it = std::lower_bound(list.begin(), list.end(), point.x - radius,
                               [](const Front &s, float x) { return s.wall.x < x; });
    for (; it != list.end() && it->wall.x <= point.x + radius; ++it)
        if (std::abs(point.z - it->wall.z) <= radius && std::abs(point.y - it->wall.y) <= radius)
            callback(*it);
}
// Measured from the existing wall plane. The valance and canvas are
// independent thin faces. The flight path underneath remains unobstructed.
constexpr float halfWidth = 2.28f, high = 3.55f, shadeWidth = 2.17f;
inline void shade(auto quad) {
    const F a(-shadeWidth, 2.89, .179), b(shadeWidth, 2.89, .179);
    const F c(shadeWidth, 2.54, .934), d(-shadeWidth, 2.54, .934);
    quad(d, c, b, a);
    quad(d - F(0, .156, 0), c - F(0, .156, 0), c, d);
}
inline ActorHit contact(bool french, V point, V radius) {
    ActorHit hit;
    visit(french, F(point), 4.5f + float(glm::length(radius)), [&](const Front &s) {
        if (hit.cause)
            return;
        const glm::dmat3 basis(V(s.axis()), up, V(s.normal));
        ActorProbe b{glm::transpose(basis) * (point - V(s.wall)), radius};
        if (b.point.z > .934 + radius.z || b.point.z < -radius.z ||
            std::abs(b.point.x) > halfWidth + radius.x || b.point.y > high + radius.y)
            return;
        bool touched = b.box({0., 1.72, .042}, {halfWidth, 1.83, .042}) ||
                       b.box({0., 3.20, .099}, {halfWidth, .35, .099}) ||
                       b.box({0., .14, .079}, {halfWidth, .25, .079});
        for (double x : {-2.198, -.72, .72, 2.198})
            touched = touched || b.box({x, 1.57, .086}, {.082, 1.29, .086});
        if (!touched && s.awning() && b.point.y + radius.y >= 2.38)
            shade(
                [&](V a, V d, V c, V e) { touched = touched || b.triangle(a, d, c) || b.triangle(a, c, e); });
        if (touched)
            hit = {"Impact avec une devanture", basis * b.normal};
    });
    return hit;
}
} // namespace ik::storefront
