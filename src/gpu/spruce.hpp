#pragma once
#include "perth.hpp"
#include "gpu/spruce_needles.hpp"
#include <glm/gtc/packing.hpp>

// A proxy is ten metres high and has a nominal base radius of 1.6 m.
// Both the colour and shadow vertices restore each Fir's exact h and r.
namespace ik::gpu::spruce {
constexpr unsigned shapes = 4;
constexpr float baseRadius = 1.6f;
constexpr F upAxis(0, 1, 0);
inline F radial(float a) {
    return {cosf(a), 0.f, sinf(a)};
}
inline bool decorated(const Fir &fir) {
    // Only the water-facing trees flanking the two cabins have bulbs.
    if (fir.p.y > 2.1f)
        return false;
    for (auto cabin : stations) {
        F d = fir.p - F(cabin);
        if (glm::dot(d, d) < 225.f)
            return true;
    }
    return false;
}

struct Crown {
    std::vector<QuayVertex> vertices;
    unsigned shape, lod;
    QuayVertex vertex(F p, F normal, F color, float outer, int mat, F2 uv = F2(0)) const {
        QuayVertex v{};
        v.p = p;
        normal = glm::normalize(normal);
        for (int j = 0; j < 3; ++j) {
            v.n[j] = int8_t(roundf(normal[j] * 127.f));
            v.rgb[j] = uint8_t(clamp(color[j], 0.f, 255.f));
        }
        v.id = uint8_t(mat);
        v.params = uint8_t(outer * 255.f);
        if (!mat)
            uv = {p.x * .75f + p.z * .53f, p.y * .78f + p.z * .47f - p.x * .38f};
        v.uv[0] = glm::packHalf1x16(uv.x);
        v.uv[1] = glm::packHalf1x16(uv.y);
        return v;
    }
    void face(QuayVertex a, QuayVertex b, QuayVertex c) { vertices.insert(vertices.end(), {a, b, c}); }
    void trunk() {
        int n = lod == 0 ? 8 : 4;
        auto ring = [&](int i, bool high) {
            F r = radial(float(2 * pi) * i / n);
            F p = r * (high ? .012f : .16f) + upAxis * (high ? 10.f : -.63f);
            return vertex(p, r, F(105, 79, 57) * (high ? .92f : .72f), 0.f, 0);
        };
        for (int i = 0; i < n; ++i) {
            face(ring(i, false), ring(i + 1, false), ring(i, true));
            face(ring(i, true), ring(i + 1, false), ring(i + 1, true));
        }
    }

    void distant(F green) {
        // Each of the six half-panels has a kink in plan and narrows
        // towards the leader. The two projections vary around the stem.
        for (int i = 0; i < 6; ++i) {
            F axis = radial(float(i * pi / 3.));
            F side = glm::cross(axis, upAxis);
            float view = (shape + i / 2) % 2 ? .75f : .25f;
            float spread = .91f + .09f * float(unit(107 * i + shape));
            auto strip = [&](int k, bool edge) {
                float v = k == 0 ? .02f : k == 1 ? .5f : 1.f;
                float r = k == 0 ? .97f : k == 1 ? .50f : 0.f;
                float u = view + (edge ? (i % 2 ? .25f : -.25f) * r : 0.f);
                F pos = 10.f * v * upAxis;
                // Curving the outer edge shows the crown even from directly above.
                if (edge)
                    pos += baseRadius * spread * r *
                           (k == 1 ? .8f * axis + .6f * side : .96f * axis - .28f * side);
                return vertex(pos, axis + (.24f + .53f * v) * upAxis + (edge ? .54f : -.37f) * side,
                              green * ((edge ? 1.06f : .77f) + .23f * v), edge ? .8f : .13f, 33, {u, v});
            };
            for (int k = 0; k < 2; ++k) {
                auto p = strip(k, false), q = strip(k, true), r = strip(k + 1, false), s = strip(k + 1, true);
                face(p, q, r);
                if (!k)
                    face(q, s, r);
            }
        }
    }

    void grow() {
        // Independent, clumped needle colours replace the former blue cones.
        constexpr F tones[shapes] = {{67, 97, 51}, {52, 86, 47}, {86, 108, 46}, {57, 90, 58}};
        F green = tones[shape];
        vertices.reserve(lod == 0 ? 2690 : lod == 1 ? 710 : 72);
        if (lod == 2)
            return distant(green);
        trunk();
        // Keep the same stem, shoulders and terminal shoots at the first two
        // detail levels. The close mesh folds each wing into a rib and adds
        // two pendulous sprays. No view-dependent billboarding at either LOD.
        unsigned tiers = 14 + shape % 3;
        for (unsigned tier = 0; tier < tiers; ++tier) {
            // Closer whorls near the leader keep the tapered crown covered.
            float t = float(tier) / (tiers - 1);
            float u = t + .31f * t * (1.f - t);
            float y = 1.04f + .13f * shape + u * (8.63f - .13f * shape);
            int count = 8 - int(3.f * u);
            float pitch = float(2 * pi) / count;
            for (int i = 0; i < count; ++i) {
                auto rnd = [&](unsigned channel) {
                    return float(unit(shape * 11279 + tier * 2317 + i * 47 + channel + 385));
                };
                float angle = tier * 2.39996f + pitch * (i + .48f * (rnd(0) - .5f));
                F axis = radial(angle), side = glm::cross(axis, upAxis);
                float h = y + (.88f - .69f * u) * (rnd(1) - .5f);
                float r = baseRadius * (1.f - .1f * h) * (.72f + .28f * rnd(2));
                float droop = (.33f + .08f * shape + .43f * rnd(3)) * r + .21f - .08f * u;
                float rootY = tier + 1 == tiers ? 10.f : min(9.94f, h + droop);
                float width = (.66f + .18f * rnd(4)) * r;
                F shade = green * (.79f + .29f * rnd(5) + .19f * u);
                F end = axis * r + upAxis * h;
                auto base = vertex(upAxis * rootY, axis + .4f * upAxis, shade * .68f, .08f, 32, {.5f, 0});
                auto tip = vertex(end, axis + .66f * upAxis, shade * 1.24f, 1.f, 32, {.5f, 1});
                F knee = .53f * r * axis + (h + droop * .43f) * upAxis;
                auto rib = vertex(knee, .59f * axis + upAxis, shade * 1.07f, .55f, 32, {.5f, .5f});
                for (unsigned e = 0; e < 2; ++e) {
                    F across = e ? side : -side;
                    F shoulder = .46f * r * axis + (.74f + .22f * rnd(6 + e)) * width * across +
                                 (h + droop * (.17f + .19f * rnd(8 + e))) * upAxis;
                    auto edge = vertex(shoulder, axis + across + .15f * upAxis, shade * .97f, .76f, 32,
                                       {float(e), .5f});
                    if (lod == 1) {
                        face(base, edge, tip);
                        continue;
                    }
                    face(base, edge, rib);
                    face(rib, edge, tip);
                    F lower = glm::mix(end, shoulder, .44f) - (.16f + .28f * rnd(10 + e)) * r * upAxis;
                    auto hanging =
                        vertex(lower, axis + across - .23f * upAxis, shade * .81f, .86f, 32, {.5f, 1});
                    auto roof = vertex(knee, axis + upAxis, shade, .55f, 32, {.5f, 0});
                    auto sideTip = vertex(glm::mix(end, knee, .75f), axis + .38f * upAxis, shade, .63f, 32,
                                          {1.f - e, .5f});
                    face(roof, edge, hanging);
                    face(roof, hanging, sideTip);
                }
            }
        }
    }
};

inline std::vector<QuayVertex> mesh(unsigned shape, unsigned lod) {
    Crown crown{{}, shape, lod};
    crown.grow();
    return std::move(crown.vertices);
}
} // namespace ik::gpu::spruce
