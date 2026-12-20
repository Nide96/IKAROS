#pragma once
#include "world.hpp"

namespace ik {
struct ActorHit {
    const char *cause = nullptr;
    V normal{0}, velocity{0};
    double depth = 0.;
};

// The airframe has a wide propeller disc and a much shorter vertical reach.
// Scale the local test to a unit sphere, then transform the normal back.
// No allocation, mesh construction, GPU readback or camera state here.
struct ActorProbe {
    V point, radius, normal{0};
    static V closestEdge(V a, V b) {
        V ab = b - a;
        return a + ab * sat(-glm::dot(a, ab) / max(1e-22, glm::dot(ab, ab)));
    }
    static bool inside(V a, V b, V c, V n) {
        return glm::dot(glm::cross(a, b), n) >= 0 && glm::dot(glm::cross(b, c), n) >= 0 &&
               glm::dot(glm::cross(c, a), n) >= 0;
    }
    static V closestFace(V a, V b, V c, V n) {
        double nn = glm::dot(n, n);
        if (nn > 1.e-18 && inside(a, b, c, n))
            return n * (glm::dot(n, a) / nn);
        V q = closestEdge(a, b);
        for (V t : {closestEdge(b, c), closestEdge(c, a)})
            if (glm::dot(t, t) < glm::dot(q, q))
                q = t;
        return q;
    }
    bool resolve(V delta, V reach, V fallback = up) {
        double d2 = glm::dot(delta, delta);
        if (d2 > 1.)
            return false;
        normal = d2 > 1.e-18 ? glm::normalize(delta / reach) : fallback;
        return true;
    }
    bool capsule(V a, V b, double r) {
        V reach = radius + V(r);
        return resolve(closestEdge((point - a) / reach, (point - b) / reach), reach);
    }
    bool box(V center, V halfExtents) {
        V p = point - center;
        V d = p - glm::clamp(p, -halfExtents, halfExtents);
        if (glm::dot(d, d) > 0.)
            return resolve(d / radius, radius);
        V gap = halfExtents - glm::abs(p);
        int i = gap.x < gap.y ? 0 : 1;
        if (gap.z < gap[i])
            i = 2;
        normal = V(0);
        normal[i] = p[i] < 0. ? -1. : 1.;
        return true;
    }
    bool triangle(V a, V b, V c) {
        a = (a - point) / radius;
        b = (b - point) / radius;
        c = (c - point) / radius;
        V n = glm::cross(b - a, c - a);
        V q = closestFace(a, b, c, n);
        if (glm::dot(q, q) < 1.e-18 && glm::dot(n, n) > 1.e-18)
            return resolve(-q, radius, glm::normalize(n / radius));
        return resolve(-q, radius);
    }
};
} // namespace ik
