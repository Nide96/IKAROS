#pragma once
#include "perth.hpp"
#include <glm/gtc/packing.hpp>

// Geometry for the Paris instancing pass. The original, closed IKS3 volumes
// still serve the 480 Hz flight contacts. Never put leaf cards in the BVH.
namespace ik::canopy {
constexpr F U{0, 1, 0};
constexpr unsigned firstSpray = 32;
struct Branches {
    std::vector<QuayVertex> vertices;
    uint32_t seed;
    unsigned type;
    bool near;
    float unit() {
        seed = 1664525u * seed + 1013904223u;
        return float(seed >> 8) * (1.f / 16777216.f);
    }
    float signedUnit() { return 2.f * unit() - 1.f; }
    static F radial(float a) { return {std::cos(a), 0.f, std::sin(a)}; }
    static QuayVertex vertex(F p, F n, F color, float u, float v, unsigned kind, float radius) {
        QuayVertex q{};
        q.p = p;
        for (int i = 0; i < 3; ++i) {
            q.n[i] = int8_t(std::round(127.f * n[i]));
            q.rgb[i] = uint8_t(clamp(color[i], 0.f, 255.f));
        }
        q.uv[0] = glm::packHalf1x16(u);
        q.uv[1] = glm::packHalf1x16(v);
        q.id = uint8_t(kind);
        q.params = uint8_t(std::round(255.f * radius));
        return q;
    }
    void quad(QuayVertex a, QuayVertex b, QuayVertex c, QuayVertex d) {
        vertices.insert(vertices.end(), {a, b, c, c, b, d});
    }

    F bark() const { return type == 0 ? F(133, 123, 102) : type == 1 ? F(95, 78, 62) : F(103, 94, 72); }

    // Buttresses are flutes in the surface of the bole, not separate
    // sticks. The trunk narrows to the reference radius above the flare.
    void trunk(F joint) {
        constexpr int sides = 14;
        auto point = [&](int i, int ring) {
            float u = float(i) / sides;
            float a = u * 6.2831853f;
            F n = radial(a);
            float ridge = .48f + .29f * std::sin(5.f * a + .2f) + .23f * std::cos(3.f * a);
            const F center[] = {F(.01f, -.43f, 0), F(0, .27f, 0), F(-.014f, .66f, .02f),
                                F(.028f, 1.56f, .03f), joint};
            const float radii[] = {.38f + .23f * ridge, .293f + .15f * ridge, .224f + .042f * ridge, .22f,
                                   .184f};
            F p = center[ring] + n * radii[ring];
            // Avoid an abrupt horizontal collar above the roots.
            if (ring == 1 || ring == 2)
                p.y += .18f * (ridge - .48f);
            F color = bark() * ((.86f + .18f * ridge) * (.69f + .31f * clamp(p.y, 0.f, 1.f)));
            return vertex(p, n, color, u, p.y * .41f, type, radii[ring]);
        };
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < sides; ++i)
                quad(point(i, j), point(i + 1, j), point(i, j + 1), point(i + 1, j + 1));
    }

    // The width channel lets a single mesh follow the measured girth of
    // individual trees. A continuous UV along the bark avoids sliding in wind.
    void stem(F a, F b, float r0, float r1, int sides) {
        F axis = glm::normalize(b - a);
        F x = glm::normalize(glm::cross(axis, abs(axis.y) > .89f ? F(0, 0, 1) : U));
        F z = glm::cross(x, axis);
        F wood = bark();
        auto ring = [&](int i, F p, float r) {
            float u = float(i) / float(sides);
            F n = x * std::cos(u * 6.2831853f) + z * std::sin(u * 6.2831853f);
            // Old planes have pale patches. Undersides of branches collect
            // more occlusion than the lit bark along their ridges.
            F tint = wood * (.92f + .12f * n.y + .055f * std::cos(18.84956f * u));
            return vertex(p + n * r, n, tint, u, p.y * .41f, type, r);
        };
        for (int i = 0; i < sides; i++)
            quad(ring(i, a, r0), ring(i + 1, a, r0), ring(i, b, r1), ring(i + 1, b, r1));
    }

    // Anchor each spray at the actual end of a twig. Its normals describe
    // the crown volume, never the plane of the cutout. The silhouettes stay
    // fixed in object space, including in the Seine and in the shadow pass.
    void spray(F origin, F out, F side, float spread, float length, F green) {
        F tip = origin + out * length;
        F across = side * spread;
        auto point = [&](float u, float v) {
            F p = glm::mix(origin, tip, v) + across * (u * 2.f - 1.f);
            F n = glm::normalize(p - F(0, 6.17f, 0) + out * .85f);
            float light = .63f + .31f * v + .048f * (p.y - 5.f);
            return vertex(p, n, green * light, u, v, firstSpray + type, 0.f);
        };
        quad(point(0, 0), point(1, 0), point(0, 1), point(1, 1));
    }

    void grow() {
        // Platanus: flared, spreading forks. Aesculus: low and domed.
        // Tilia: narrower, ascending branches with a distinct central leader.
        const F green = type == 0 ? F(106, 138, 61) : type == 1 ? F(80, 115, 49) : F(118, 147, 67);
        const float width = type == 0 ? 1.f : type == 1 ? .98f : .81f;
        const float fork = type == 0 ? 3.21f : type == 1 ? 2.75f : 2.68f;
        const F joint(.025f, fork, -.048f), leader(-.13f, 5.6f, .06f);
        if (near)
            trunk(joint);
        else
            stem(F(0, -.43f, 0), joint, .25f, .186f, 5);
        stem(joint, leader, .181f, .09f, near ? 7 : 4);
        const int count = 10;
        for (int j = 0; j < count; ++j) {
            float a = 2.399963f * j + signedUnit() * .26f;
            F d = radial(a), side(-d.z, 0, d.x);
            bool top = j == count - 1;
            float t = float(j) / (count - 1);
            F base = glm::mix(joint, leader, .5f * (t + t * t));
            float reach = (top ? .24f : width * (1.93f + .27f * signedUnit()) * std::sqrt(1.f - t * t));
            float height = top ? 7.89f : fork + 1.25f + (7.37f - fork - 1.25f) * t + .36f * signedUnit();
            F end = d * reach + height * U;
            F bend = glm::mix(base, end, .49f) + side * (.36f * signedUnit()) +
                     d * (type == 0 ? .27f : -.16f) + U * (.21f * std::sin(a * 3.4f));
            if (near) {
                stem(base, bend, .116f, .081f, 6);
                stem(bend, end, .083f, .043f, 5);
            } else {
                stem(base, bend, .115f, .081f, 3);
                stem(bend, end, .082f, .047f, 3);
            }
            // Both levels use the same origins, colours and axes. No card
            // pops and no change of random sequence when the wood simplifies.
            for (int k = 0; k < 4; ++k) {
                float turn = (k - 1.5f) * .94f + signedUnit() * .24f;
                F lateral = radial(a + turn);
                F anchor = k == 3 ? bend : end;
                float rise = top ? .90f : (k == 3 ? .74f : k == 0 ? .25f : k == 1 ? .38f : 1.04f) + .40f * t;
                F direction =
                    glm::normalize(lateral * (top ? .63f : width) + U * (rise + .18f * signedUnit()));
                F start = anchor + direction * (top ? .34f : .42f + .29f * unit());
                if (near)
                    stem(anchor, start, .051f, .022f, 4);
                else {
                    // A triangular rib is enough at subpixel diameters.
                    F r = glm::normalize(glm::cross(direction, side)) * .051f;
                    F wood(105, 92, 76);
                    F n = glm::normalize(r);
                    vertices.push_back(vertex(anchor - r, -n, wood, 0, 0, type, .051f));
                    vertices.push_back(vertex(anchor + r, n, wood, 1, 0, type, .051f));
                    vertices.push_back(vertex(start, n, wood, .5f, 1, type, .02f));
                }
                float tilt = signedUnit() * 1.45f;
                F x = glm::normalize(glm::cross(direction, U)), y = glm::cross(direction, x);
                float size = top ? 1.90f + .15f * signedUnit() : 1.68f + .28f * signedUnit();
                F tint = green * (.95f + .16f * signedUnit());
                spray(start, direction, x * std::cos(tilt) + y * std::sin(tilt), size * .63f, size, tint);
                F axis = glm::normalize(direction + .38f * x + .31f * U);
                F across = glm::normalize(glm::cross(axis, x * std::cos(tilt) + y * std::sin(tilt)));
                spray(start, axis, across, size * .58f, size * .94f, tint * 1.07f);
            }
        }
    }
};
inline std::vector<QuayVertex> tree(unsigned type, bool detailed) {
    Branches model{{}, 29357u + type * 337u, type, detailed};
    model.grow();
    return std::move(model.vertices);
}
} // namespace ik::canopy
