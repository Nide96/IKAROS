#pragma once
#include "mesh.hpp"
#include "street_motion.hpp"

namespace ik::paris_walk {
// Elliptical sections, shared side vertices and smooth normals. The axial
// profile is specified in metres for a 1.74 m pedestrian, then scaled once.
struct Figure {
    Mesh &m;
    F origin, x, z, gradient;
    float size;
    int detail;
    F world(F p) const { return origin + size * (x * p.x + U * p.y + z * p.z); }

    struct Ring {
        float height, width, depth;
        float offset = 0;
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
                F p = base + F(uv.x * it->width, it->height, it->offset + uv.y * it->depth);
                F n = glm::normalize(x * uv.x + z * (uv.y * it->width / it->depth) + U * bevel);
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
        caps(first, m.v.size() - sides, 1, sides, U, tint);
    }

    // Taper around the joint axis in the moving reference frame. All
    // articulation happens locally before adding kilometre-scale coordinates.
    void limb(F from, F to, float upper, float lower, F tint) {
        F axis = glm::normalize(to - from);
        F normal = glm::normalize(glm::cross(X, axis));
        F lateral = glm::cross(axis, normal);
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
            m.add(world(from + upper * d), n, tint);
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
    void shadow() {
        // Keep the contact on the actual local slope even on Montmartre.
        constexpr int edges = 10;
        unsigned start = m.v.size();
        for (int i = 0; i < edges; ++i) {
            float a = i * (2.f * float(pi) / edges);
            float l = .288f * cosf(a), f = .459f * sinf(a);
            m.add(world({l, .027f + grade(l, f), f}), U, F(.036f, .045f, .058f), 5);
            if (i >= 2)
                m.face(start, start + i - 1, start + i);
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

    void draw(unsigned seed, float phase, float stride, int weather, bool covered) {
        constexpr F jackets[]{{.09, .18, .27}, {.76, .29, .145}, {.23, .33, .31}, {.81, .68, .49},
                              {.24, .27, .39}, {.18, .42, .52},  {.45, .14, .18}, {.22, .21, .23},
                              {.78, .53, .17}, {.57, .49, .42},  {.80, .77, .71}, {.26, .34, .23}};
        constexpr F trousers[]{
            {.10, .14, .20}, {.18, .25, .35}, {.23, .22, .21}, {.35, .38, .42}, {.46, .39, .31}};
        constexpr F complexions[]{
            {.84, .59, .42}, {.48, .29, .20}, {.73, .46, .32}, {.92, .70, .54}, {.34, .20, .14}};
        constexpr F hair[]{
            {.18, .13, .10}, {.12, .09, .08}, {.71, .56, .35}, {.38, .22, .13}, {.56, .54, .50}};
        F coat = jackets[unsigned(unit(seed + 1) * 12)], jeans = trousers[unsigned(unit(seed + 2) * 5)];
        F skin = complexions[unsigned(unit(seed + 3) * 5)], crown = hair[unsigned(unit(seed + 4) * 5)];
        bool umbrella = hasUmbrella(seed, weather, covered);
        bool bag = unit(seed + 6) < .39;
        bool cap = weather == 2 || unit(seed + 7) < .18;
        F accent = jackets[unsigned(unit(seed + 8) * 12)];
        F shoe = unit(seed + 9) < .48 ? F(.81, .8, .76) : F(.12, .115, .115);
        float hem = unit(seed + 10) < (weather == 2 ? .59 : .25) ? -.25f : -.112f;
        F hip = hipAt(phase);
        int sides = detail == 2 ? 8 : 4;
        shadow();
        // Heel strike, planted sole, toe-off, lifted swing. The planted
        // foot moves backwards at walking speed in the moving body frame.
        for (int i = 0; i < 2; ++i) {
            const F slope(glm::dot(gradient, x), 0.f, glm::dot(gradient, z));
            auto [socket, knee, ankle, shoulder, elbow, hand] = limbs(i, hip, phase, stride, slope, umbrella);
            if (detail) {
                limb(socket, knee, .094f, .074f, jeans);
                limb(knee, ankle, .073f, .049f, jeans);
                shape(
                    ankle, shoe,
                    {{-.078f, .062f, .135f, .069f}, {-.018f, .063f, .132f, .069f}, {.032f, .054f, .065f, 0}},
                    sides);
            } else {
                limb(socket, ankle, .09f, .055f, jeans);
                shape(ankle, shoe, {{-.078f, .061f, .13f, .06f}, {.015f, .058f, .11f, .05f}}, 4);
            }
            if (umbrella && i) {
                canopy(hand, accent);
            }
            if (detail || (umbrella && i)) {
                limb(shoulder, elbow, .089f, .072f, coat);
                limb(elbow, hand, .072f, .053f, coat);
            } else
                limb(shoulder, hand, .096f, .056f, coat);
            if (detail) {
                F glove = weather == 2 ? ink : skin;
                shape(hand, glove, {{-.085f, .036f, .041f}, {-.01f, .048f, .056f}, {.042f, .035f, .04f}}, 4);
            }
        }
        if (detail) {
            shape(hip, coat,
                  {{hem, .196f, .148f},
                   {.187f, .165f, .126f, .015f},
                   {.437f, .216f, .141f, .04f},
                   {.514f, .225f, .122f, .045f},
                   {.571f, .119f, .084f, .05f}},
                  sides);
        } else {
            shape(hip, coat, {{hem, .212f, .15f}, {.498f, .25f, .144f, .045f}, {.565f, .11f, .091f, .048f}},
                  4);
        }
        F head = hip + F(0, .692f, .07f);
        shape(head, skin, {{-.14f, .062f, .065f}, {-.041f, .097f, .101f, .017f}, {.054f, .093f, .093f}},
              sides);
        F hairColor = cap ? accent : crown;
        shape(head, hairColor,
              {{.018f, .105f, .118f, -.015f},
               {.086f, .095f, .108f, -.008f},
               {cap ? .15f : .126f, .048f, .052f, -.002f}},
              sides);
        if (detail) {
            if (bag) {
                F pack = hip + F(0, .215f, -.128f);
                shape(pack, .8f * accent,
                      {{-.124f, .12f, .064f},
                       {-.069f, .15f, .087f},
                       {.231f, .148f, .079f},
                       {.292f, .109f, .052f}},
                      sides);
                if (detail == 2) {
                    for (float sign : {-1.f, 1.f})
                        limb(hip + F(.13f * sign, .533f, .081f), hip + F(.138f * sign, .233f, .121f), .022f,
                             .016f, ink);
                    shape(pack, .66f * accent,
                          {{-.075f, .119f, .035f, -.063f}, {.068f, .125f, .042f, -.072f}}, 8);
                }
            }
            F scarf = weather == 2 ? accent : .80f * coat;
            shape(head, scarf, {{-.161f, .126f, .126f}, {-.084f, .108f, .109f}}, sides);
            if (detail == 2) {
                shape(head, skin, {{-.055f, .022f, .031f, .112f}, {.005f, .018f, .017f, .10f}}, 4);
                for (float s : {-1.f, 1.f})
                    shape(head + F(s * .043f, 0, .104f), ink,
                          {{-.015f, .013f, .009f}, {-.002f, .013f, .009f}}, 4);
                if (cap)
                    shape(head, .77f * accent, {{.017f, .11f, .123f, -.012f}, {.051f, .11f, .122f, -.013f}},
                          8);
            }
        }
    }
};
inline void drawWalker(Mesh &m, F eye, const Place &p, float limit, double walk, unsigned seed, int weather,
                       int quality, bool covered) {
    F relative = p.point - eye;
    float d2 = glm::dot(relative, relative);
    if (d2 > limit * limit)
        return;
    int lod = d2 < sq(22.f) && quality == 2 ? 2 : d2 < sq(51.f) && quality ? 1 : 0;
    Figure person{m, p.point, glm::cross(p.forward, U), p.forward, p.gradient, scaleFor(seed), lod};
    person.draw(seed, phaseFor(walk, seed), strideFor(seed), weather, covered);
}
} // namespace ik::paris_walk

namespace ik {
inline void walkers(Mesh &m, F eye, double elapsed, int weather, int quality, bool race = false) {
    using namespace paris_walk;
    const float limit = quality == 2 ? 138.f : quality == 1 ? 93.f : 57.f;
    paris_walk::visit(eye, elapsed, limit, race,
                      [&](const Place &p, double walk, unsigned seed, bool covered) {
                          drawWalker(m, eye, p, limit, walk, seed, weather, quality, covered);
                      });
}
} // namespace ik
