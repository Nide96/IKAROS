#pragma once
#include "actor_probe.hpp"

namespace ik::cabaret {
// The hub on boulevard de Clichy is in the same frame as paris_montmartre.py.
// Drawing and contact both use the flight's street clock, including pauses.
constexpr double heading = .373, height = 50.96, reach = 6.27, period = 19.2;
constexpr double omega = 2. * pi / period;
inline const V along{std::cos(heading), 0., std::sin(heading)};
inline const V normal = glm::cross(along, up);
inline const V hub = V(3133.27, height, -3010.42) + normal * 4.65;
enum class Part { Spar, Edge, Lattice };

// The spars, taper and diagonals use one geometric description. No hidden
// collision disc across the gaps between the moving sails.
inline void frame(double t, bool fine, auto piece) {
    double phase = pi * .208 + std::remainder(t, period) * omega;
    V ray = along * std::cos(phase) + up * std::sin(phase);
    V tangent = glm::cross(normal, ray);
    for (int i = 0; i != 4; ++i) {
        auto edge = [&](double r, double side) {
            return hub + ray * r + tangent * (side * (.122 + r * .081));
        };
        piece(hub, edge(reach, 0), .091, Part::Spar);
        for (double s : {-1., 1.}) {
            piece(edge(.48, s), edge(reach, s), .077, Part::Edge);
            piece(hub, edge(.48, s), .077, Part::Edge);
        }
        piece(edge(reach, -1), edge(reach, 1), .061, Part::Edge);
        if (fine) {
            constexpr int sections = 9;
            double a = .62;
            for (int j = 0; j < sections; ++j) {
                double b = .62 + (reach - .62) * (j + 1) / sections;
                double sign = j % 2 ? 1. : -1.;
                piece(edge(a, sign), edge(b, -sign), .047, Part::Lattice);
                piece(edge(a, -sign), edge(b, sign), .047, Part::Lattice);
                a = b;
            }
        }
        V previous = ray;
        ray = tangent;
        tangent = -previous;
    }
}

inline ActorHit contact(V point, V radius, double seconds) {
    V p = point - hub;
    if (std::abs(p.x) > 8. || std::abs(p.z) > 4. || std::abs(p.y) > 8. ||
        std::abs(glm::dot(normal, p)) > std::max(radius.x, radius.z) + .17)
        return {};
    ActorProbe probe{point, radius};
    ActorHit result;
    frame(seconds, true, [&](V a, V b, double r, Part) {
        if (!result.cause && probe.capsule(a, b, r))
            result = {"Aile du Moulin Rouge", probe.normal, omega * glm::cross(normal, p)};
    });
    return result;
}

inline void append(auto &mesh, F eye, double seconds) {
    F delta = F(hub) - eye;
    float d2 = glm::dot(delta, delta);
    if (d2 > 1350.f * 1350.f)
        return;
    bool near = d2 < 158.f * 158.f;
    frame(seconds, d2 < 390.f * 390.f, [&](V a, V b, double r, Part part) {
        bool wire = part == Part::Lattice;
        F color = wire ? F(.985f, .792f, .492f) : F(.935f, .062f, .052f);
        mesh.tubeBetween(F(a), F(b), float(r), color, near ? 6 : 4, wire ? 8.f : 0.f);
        if (part == Part::Edge && glm::length(b - a) > 4.) {
            if (near) {
                for (int j = 0; j <= 16; ++j) {
                    V center = glm::mix(a, b, j / 16.) + .073 * normal;
                    mesh.tubeBetween(F(center), F(center + .046 * normal), .049f, F(1.f, .72f, .427f), 5,
                                     8.f);
                }
            } else {
                mesh.tubeBetween(F(a + .078 * normal), F(b + .078 * normal), .022f, F(.99f, .49f, .199f), 4,
                                 8.f);
            }
        }
    });
}
} // namespace ik::cabaret
