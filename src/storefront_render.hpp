#pragma once
#include "perth.hpp"
#include "storefront.hpp"

namespace ik::storefront {
// Build the static shopfronts once, after the last original map vertex.
// Contiguous prefixes preserve every silhouette at the distant level.
struct Group : Bounds {
    unsigned first = 0, coarse = 0, fine = 0;
    unsigned count(F eye, bool mirror) const {
        const F d = eye - glm::clamp(eye, lo, hi);
        const float dd = glm::dot(d, d);
        if (dd > sq(mirror ? 97.f : 184.f))
            return 0;
        return !mirror && dd < sq(57.f) ? fine : coarse;
    }
};
using Groups = std::vector<Group>;
enum Finish : uint8_t { Display = 45, Fascia, Canvas, Paint, Brass };
// At most 67 quads, including the two faces of the canvas.
inline size_t capacity(bool french) {
    return locations(french).size() * 67 * 6;
}
inline void paint(std::vector<QuayVertex> &vertices, Groups &groups, bool french) {
    groups.clear();
    auto shops = locations(french);
    groups.reserve(shops.size());
    vertices.reserve(vertices.size() + capacity(french));
    for (const Front &s : shops) {
        Group g;
        g.first = unsigned(vertices.size());
        const glm::mat3 basis(s.axis(), F(up), s.normal);
        const uint8_t tag = 8 * uint8_t(s.type) + s.sign;
        constexpr unsigned colours[] = {0x234f47, 0x692c30, 0x293d54, 0x374b43, 0x754128, 0x9b443a,
                                        0x33505c, 0x353c47, 0x356165, 0x63533f, 0x723648, 0x3e5443};
        unsigned wood = colours[s.style], brass = 0xd4a365;
        auto quad = [&](F a, F b, F c, F d, unsigned rgb, Finish finish, bool sill = false) {
            F n = glm::normalize(basis * glm::cross(b - a, d - a));
            auto v = [&](F point, float u, float t) {
                F p = s.wall + basis * point;
                g.add(p);
                return QuayVertex{p,
                                  {int8_t(std::lround(127.f * n.x)), int8_t(std::lround(127.f * n.y)),
                                   int8_t(std::lround(127.f * n.z))},
                                  uint8_t(finish),
                                  {uint8_t(rgb >> 16), uint8_t(rgb >> 8), uint8_t(rgb)},
                                  tag,
                                  {glm::packHalf1x16(u), glm::packHalf1x16(sill ? 3.f - t : t)}};
            };
            const auto v0 = v(a, 0, 1), v1 = v(b, 1, 1), v2 = v(c, 1, 0), v3 = v(d, 0, 0);
            vertices.insert(vertices.end(), {v0, v1, v2, v0, v2, v3});
        };
        auto face = [&](float x0, float x1, float y0, float y1, float z, unsigned rgb, Finish kind,
                        bool sill = false) {
            quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, rgb, kind, sill);
        };
        // Open back against the surveyed wall. Separate sill, cornice and
        // four pilasters cast real shadows as the drone passes the window.
        auto panel = [&](float l, float r, float low, float top, float z, float back, unsigned rgb,
                         Finish kind, bool sill = false) {
            face(l, r, low, top, z, rgb, kind, sill);
            quad({l, low, back}, {l, low, z}, {l, top, z}, {l, top, back}, rgb, Paint);
            quad({r, low, z}, {r, low, back}, {r, top, back}, {r, top, z}, rgb, Paint);
            quad({l, top, z}, {r, top, z}, {r, top, back}, {l, top, back}, rgb, Paint);
            quad({l, low, back}, {r, low, back}, {r, low, z}, {l, low, z}, rgb, Paint);
        };
        face(-halfWidth, halfWidth, .28, 2.85, .084, 0x3a4850, Display);
        // Same V=2..3 (bottom to top) as the Rivoli kickboards.
        panel(-halfWidth, halfWidth, -.11, .39, .158, -.03, wood, Paint, true);
        panel(-halfWidth, halfWidth, 2.85, high, .198, -.03, wood, Fascia);
        if (s.awning())
            shade([&](F a, F b, F c, F d) { quad(a, b, c, d, wood, Canvas); });
        g.coarse = unsigned(vertices.size()) - g.first;
        for (float x : {-2.198f, -.72f, .72f, 2.198f}) {
            panel(x - .082f, x + .082f, .39, 2.85, .172, .078, wood, Paint);
            face(x - .047, x - .035, .427, 2.815, .176, brass, Brass);
            face(x + .035, x + .047, .427, 2.815, .176, brass, Brass);
        }
        for (float side : {-1.f, 1.f}) {
            const float x = side * 1.447f;
            face(x - .629, x + .629, .414, .433, .104, brass, Brass);
            panel(x - .633, x + .633, 2.15, 2.186, .138, .084, wood, Paint);
            face(x - .629, x + .629, 2.19, 2.20, .14, brass, Brass);
            panel(side * .079f - .016f, side * .079f + .016f, .96, 1.33, .152, .084, brass, Brass);
        }
        face(-2.255, 2.255, 3.482, 3.501, .211, brass, Brass);
        face(-2.255, 2.255, 2.903, 2.914, .211, brass, Brass);
        g.fine = unsigned(vertices.size()) - g.first;
        groups.push_back(g);
    }
}
} // namespace ik::storefront
