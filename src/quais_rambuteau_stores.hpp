#pragma once
#include "actor_probe.hpp"
#include <string_view>

namespace ik::rambuteau {
struct Store {
    F foot, front;
    float halfWidth, reach;
    unsigned palette;
    std::u32string_view title;
    unsigned display = 0; // 0 existing storefront, 1 clothing, 2 restaurant, 3 display case
    F across() const { return {front.z, 0, -front.x}; }
    glm::mat3 frame() const { return {across(), F(up), front}; }
    F at(float x, float y, float z) const { return foot + frame() * F(x, y, z); }
    static constexpr float hinge = 3.53f, lip = 2.96f, fringe = .32f;
    F corner(float side, bool open) const {
        return {side * halfWidth, open ? lip : hinge, open ? reach : .07f};
    }
};
#include "quais_rambuteau_stores.inc"

inline ActorHit storeContact(V p, V radius) {
    if (p.y < 7.0 || p.y > 14.8 || p.x < 4090 || p.x > 4670 || p.z < -680 || p.z > -423)
        return {};
    for (const auto &s : stores) {
        if (std::abs(p.x - s.foot.x) > s.halfWidth + 4. || std::abs(p.z - s.foot.z) > 7.)
            continue;
        glm::dmat3 frame(s.frame());
        ActorProbe d{glm::transpose(frame) * (p - V(s.foot)), radius};
        if (d.point.z < -radius.z - .05 || d.point.z > s.reach + radius.z + .08)
            continue;
        if (s.display && d.box({0., 1.53, .082}, {s.halfWidth, 1.88, .104}))
            return {"Impact avec une devanture", frame * d.normal};
        const V a(s.corner(-1, false)), b(s.corner(1, false)), c(s.corner(1, true)), e(s.corner(-1, true));
        if (d.triangle(a, b, c) || d.triangle(c, e, a) ||
            d.box({0, s.lip - .5 * s.fringe, s.reach}, {s.halfWidth, .5 * s.fringe, .025}) ||
            d.box({0, s.hinge, .025}, {s.halfWidth, .093, .142}))
            return {"Impact avec un store", frame * d.normal};
    }
    return {};
}
} // namespace ik::rambuteau
