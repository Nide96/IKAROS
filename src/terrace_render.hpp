#pragma once
#include "terrace.hpp"
#include "paris_walk.hpp"

namespace ik::cafe {
inline void furniture(Mesh &mesh, const Table &t, bool paris, bool detail) {
    const F wood(.51, .254, .117), iron(.082, .098, .103), linen(.97, .87, .675);
    F stripe = paris ? F(.69, .107, .065) : F(.026, .43, .48);
    auto basis = t.basis();
    auto at = [&](F p) { return t.center + basis * p; };
    mesh.disk(at({0, .034, 0}), .237, .068, iron, 10);
    mesh.tubeBetween(t.center, at({0, height, 0}), .026, iron, 6);
    mesh.disk(at({0, top, 0}), radius, .044, wood, detail ? 24 : 12);
    if (detail) {
        mesh.disk(at({0, top + .022f, 0}), .432, .003, linen);
        for (float s : {-1.f, 1.f})
            mesh.disk(at({s * .129f, .783, s * .296f}), .08, .01, F(.97f), 12);
    }
    for (float s : {-1.f, 1.f}) {
        mesh.box(at({0, .433, s * seat}), {.436, .044, .392}, stripe, 0, basis);
        mesh.box(at({0, .802, s * (seat + .16f)}), {.42, .22, .036}, wood, 0, basis);
    }
    legs([&](F a, F b, float r) { mesh.tubeBetween(at(a), at(b), r, iron, 4); });
    awning([&](F a, F b, F c, bool light) {
        F col = light ? linen : stripe;
        F low = .09f * U;
        mesh.tri(at(a), at(b), at(c), col);
        mesh.tri(at(a), at(c), at(b), .77f * col);
        mesh.quad(at(c), at(b), at(b) - low, at(c) - low, col);
        if (detail && light)
            mesh.tubeBetween(at(a) - .016f * U, at(b) - .016f * U, .01f, iron, 4);
    });
}
inline unsigned append(Mesh &mesh, bool paris, F eye, double time, int weather, int quality,
                       const paris_walk::Aircraft &aircraft) {
    unsigned count = 0;
    float limit = quality == 0 ? 57.f : quality == 1 ? 89.f : 117.f;
    visit(
        paris, eye, limit, time,
        [&](const Table &t) { furniture(mesh, t, paris, glm::distance(eye, t.center) < 20.f); },
        [&](const auto &p, double walk, unsigned seed, bool covered) {
            paris_walk::drawWalker(mesh, eye, p, limit + 1.f, walk, seed, weather, quality, covered,
                                   aircraft);
            ++count;
        });
    return count;
}
} // namespace ik::cafe
