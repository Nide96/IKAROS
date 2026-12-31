#pragma once
#include "mesh.hpp"
#include "street_motion.hpp"
#include "people_detail.hpp"

namespace ik::paris_walk {
// Elliptical sections, shared side vertices and smooth normals. The axial
// profile is specified in metres for a 1.74 m pedestrian, then scaled once.
struct Figure {
    Mesh &m;
    F origin, x, z, gradient;
    float size;
    int detail;
    F vertical = U;
    F world(F p) const { return origin + size * (x * p.x + vertical * p.y + z * p.z); }

    struct Ring {
        float height, width, depth;
        float offset = 0, lateral = 0;
    };
    // Keep the end faces flat. Sharing the lateral normals across the caps
    // would give contrasting triangles through the shoulders and hair.
    void caps(unsigned first, unsigned top, int step, int sides, F axis, F tint) {
        unsigned begin = m.v.size();
        for (int j = 0; j < sides; ++j) {
            m.add(m.v[first + j * step].p, -axis, tint);
            m.add(m.v[top + j * step].p, axis, tint);
            if (j >= 2) {
                unsigned i = begin + 2 * j;
                m.face(begin, i, i - 2);
                m.face(begin + 1, i - 1, i + 1);
            }
        }
    }
    void shape(F base, F tint, std::initializer_list<Ring> profile, int sides) {
        constexpr float q = .70710678f;
        constexpr F2 circle[]{{1, 0}, {q, q}, {0, 1}, {-q, q}, {-1, 0}, {-q, -q}, {0, -1}, {q, -q}};
        unsigned first = m.v.size();
        for (auto it = profile.begin(); it != profile.end(); ++it) {
            Ring a = it == profile.begin() ? *it : *(it - 1);
            Ring b = it + 1 == profile.end() ? *it : *(it + 1);
            float bevel = .5f * (a.width + a.depth - b.width - b.depth) / (b.height - a.height);
            for (int j = 0; j < sides; ++j) {
                F2 uv = circle[j * (8 / sides)];
                F p = base + F(uv.x * it->width + it->lateral, it->height, it->offset + uv.y * it->depth);
                F n = glm::normalize(x * uv.x + z * (uv.y * it->width / it->depth) + vertical * bevel);
                m.add(world(p), n, tint);
            }
            if (it != profile.begin()) {
                unsigned start = m.v.size() - 2 * sides;
                for (int j = 0; j < sides; ++j) {
                    unsigned k = start + j, l = start + (j + 1) % sides;
                    m.face(k, l, l + sides);
                    m.face(k, l + sides, k + sides);
                }
            }
        }
        caps(first, m.v.size() - sides, 1, sides, vertical, tint);
    }

    // Taper around the joint axis in the moving reference frame. All
    // articulation happens locally before adding kilometre-scale coordinates.
    void limb(F from, F to, float upper, float lower, F tint, float hem = 0.f) {
        F axis = glm::normalize(to - from);
        F normal = glm::normalize(glm::cross(X, axis));
        F lateral = glm::cross(axis, normal);
        // Start the trouser ring just inside the coat opening. Drawing
        // the whole thigh through a rigid coat exposes it on a high step.
        F seam = from;
        if (hem < 0.f) {
            float lean = std::clamp(axis.z / std::max(.25f, -axis.y), -1.f, 1.f);
            seam.y += hem + .002f;
            seam.z += (detail ? .025f : 0.f) - hem * (detail == 2 ? .39f : detail ? .10f : 0.f) * lean;
        }
        from -= .013f * axis;
        to += .013f * axis;
        constexpr float q = .70710678f;
        constexpr F2 circle[]{{1, 0}, {q, q}, {0, 1}, {-q, q}, {-1, 0}, {-q, -q}, {0, -1}, {q, -q}};
        int sides = detail == 2 ? 8 : 4;
        unsigned start = m.v.size();
        for (int j = 0; j < sides; ++j) {
            F2 uv = circle[j * (8 / sides)];
            F d = lateral * uv.x + normal * uv.y;
            F n = x * d.x + U * d.y + z * d.z;
            F top = hem < 0.f ? seam + F(.065f * uv.x, 0, -.060f * uv.y) : from + upper * d;
            m.add(world(top), n, tint);
            m.add(world(to + lower * d), n, tint);
        }
        for (int j = 0; j < sides; ++j) {
            unsigned k = start + j * 2, l = start + (j + 1) % sides * 2;
            m.face(k, l, l + 1);
            m.face(k, l + 1, k + 1);
        }
        caps(start, start + 1, 2, sides, x * axis.x + U * axis.y + z * axis.z, tint);
    }

    float grade(float lateral, float forward) const { return glm::dot(gradient, lateral * x + forward * z); }
    void shadow() { shadow(m); }
    void shadow(Mesh &target) {
        // Keep the contact on the actual local slope even on Montmartre.
        constexpr int edges = 10;
        unsigned start = target.v.size();
        for (int i = 0; i < edges; ++i) {
            float a = i * (2.f * float(pi) / edges);
            // The fan has no centre vertex. Interpolate local coordinates
            // across each triangle to taper the contact before its rim.
            // Keep a unit vector and material 5 for the existing shadow pass.
            const float u = cosf(a), v = sinf(a);
            const float l = .271f * u, f = .397f * v;
            target.add(world({l, .022f + grade(l, f), f}), F(.8f * u, -.6f, .8f * v),
                       F(.036f, .045f, .058f), 5);
            if (i >= 2)
                target.face(start, start + i - 1, start + i);
        }
    }
    void canopy(F handle, F tint) {
        F peak = handle + F(-.11f, .81f, -.145f);
        m.tubeBetween(world(handle - U * .10f), world(peak), .009f * size, ink, 4);
        int count = detail == 2 ? 10 : 7;
        auto edge = [&](int i, float radius, float drop) {
            float a = i * (2.f * float(pi) / count);
            return world(peak + F(cosf(a) * radius, -drop, sinf(a) * radius));
        };
        for (int j = 0; j < count; ++j) {
            F c = (j % 2 ? .87f : 1.f) * tint;
            F l = edge(j, .34f, .074f), r = edge(j + 1, .34f, .074f);
            m.tri(world(peak), l, r, c);
            m.quad(l, edge(j, .526f, .232f), edge(j + 1, .526f, .232f), r, c);
        }
    }

    void draw(unsigned seed, float phase, float stride, int weather, bool covered, Manner pose,
              Mesh *contacts = nullptr) {
        const Outfit suit(seed, weather, pose.seated);
        const bool umbrella = hasUmbrella(seed, weather, covered);
        const F slope(glm::dot(gradient, x), 0.f, glm::dot(gradient, z));
        shadow(contacts ? *contacts : m);
        Dress body{m, origin, x, U, z, size};
        F hand =
            body.draw(seed, suit, hipAt(phase, pose), phase, stride, slope, umbrella, weather, pose, detail);
        if (umbrella)
            canopy(hand, suit.accent);
    }
};
inline int figureDetail(int quality, float d2) {
    return quality && d2 < sq(quality == 2 ? 22.f : 12.f) ? 2 : d2 < sq(51.f) && quality ? 1 : 0;
}
inline void drawWalker(Mesh &m, F eye, const Place &p, float limit, double walk, unsigned seed, int weather,
                       int quality, bool covered, const Aircraft &drone = {}, Mesh *contacts = nullptr) {
    F relative = p.point - eye;
    float d2 = glm::dot(relative, relative);
    if (d2 > limit * limit)
        return;
    int lod = figureDetail(quality, d2);
    float scale = p.manner.seated ? 1.f : scaleFor(seed);
    // The same joints and props anchor the lightweight silhouette.
    Figure person{m, p.point, glm::cross(p.forward, U), p.forward, p.gradient, scale, lod};
    person.draw(seed, phaseFor(walk, seed), strideFor(seed), weather, covered,
                react(p, drone, seed, covered), contacts);
}
inline void visible(F eye, F view, double elapsed, float limit, bool race, ActorRange routes, auto emit) {
    paris_walk::visit(
        eye, elapsed, limit, race,
        [&](const Place &p, double walk, unsigned seed, bool covered) {
            // The water reflection shares only the horizontal cone.
            const F d = p.point - eye;
            if (d.x * view.x + d.z * view.z < -10.f - .70f * glm::length(d))
                return;
            emit(p, walk, seed, covered);
        },
        routes);
}
} // namespace ik::paris_walk

namespace ik {
inline unsigned walkers(Mesh &m, F eye, double elapsed, int weather, int quality, bool race = false,
                        F view = F(0), const paris_walk::Aircraft &drone = {}, ActorRange routes = {}) {
    using namespace paris_walk;
    const float limit = walkRange(quality);
    unsigned count = 0;
    paris_walk::visible(eye, view, elapsed, limit, race, routes,
                        [&](const Place &p, double walk, unsigned seed, bool covered) {
                            drawWalker(m, eye, p, limit, walk, seed, weather, quality, covered, drone);
                            ++count;
                        });
    return count;
}
} // namespace ik
