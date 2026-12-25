#pragma once
#include "actor_probe.hpp"
#include <array>

namespace ik::funicular {
// Same frame as tools/paris_funiculaire.py. The independent winches use
// the flight clock, so a pause and a replay preserve both crossing times.
constexpr double low = 2.92, high = 104., grade = .35477840319, base = 51.153104663;
constexpr double gaugeOffset = 2.82, deck = 1.91;
inline const V bottom{3895.125, base, -3064.81};
inline const V downhill = glm::normalize(V(7.135, 0., 107.41));
inline const V right = glm::cross(up, downhill);
inline const V ramp = grade * up - downhill;
inline V point(double s, double x, double height = 0.) {
    return bottom + s * ramp + x * right + height * up;
}

struct Cabin {
    V center, velocity;
    double track;
    V at(double x, double y, double z) const { return center + x * right + y * up + z * downhill; }
};

inline Cabin cabin(unsigned track, double seconds) {
    // Smooth acceleration and symmetric braking. Each half-trip includes
    // a separate passenger stop. The two cabins need not depart in unison.
    constexpr double run = 38., easing = 6.5;
    constexpr double speed = (high - low) / (run - easing);
    const double half = track ? 55. : 52.;
    double t = std::fmod(seconds + (track ? half + 6. : 4.), 2. * half);
    if (t < 0.)
        t += 2. * half;
    const bool returning = t >= half;
    if (returning)
        t -= half;
    t = std::min(t, run);
    const double u = std::min(t, run - t);
    double travel = u - .5 * easing, v = 1.;
    if (u < easing) {
        const double a = u * pi / easing;
        travel = .5 * (u - easing / pi * std::sin(a));
        v = .5 * (1. - std::cos(a));
    }
    const double s = (t > .5 * run) != returning ? high - travel * speed : low + travel * speed;
    return {point(s, track ? gaugeOffset : -gaugeOffset, deck), ramp * (returning ? -v : v) * speed, s};
}

// Horizontal passenger floor above a wedge following the rails. Each band is
// traversed in the same order for rendering and propeller contact. Positive
// local Z faces the lower station, positive X faces the garden.
struct Ring {
    double width, front, rear, frontY, rearY;
};
constexpr Ring rings[]{
    {1.19, 3.38, -3.35, -deck - 3.38 * grade + .143, -deck + 3.35 * grade + .143},
    {1.19, 3.34, -3.35, -2.13, -.34},
    {1.32, 3.15, -3.35, -1.60, -.16},
    {1.32, 3.42, -3.40, .42, .42},
    {1.19, 2.91, -3.13, 2.37, 2.37},
    {1.13, 2.79, -3.01, 2.55, 2.55},
};
inline std::array<V, 4> corners(const Cabin &car, const Ring &r) {
    return {car.at(-r.width, r.frontY, r.front), car.at(r.width, r.frontY, r.front),
            car.at(r.width, r.rearY, r.rear), car.at(-r.width, r.rearY, r.rear)};
}
inline void shell(const Cabin &car, auto quad) {
    auto lo = corners(car, rings[0]);
    quad(lo[3], lo[2], lo[1], lo[0], 0, 0);
    for (unsigned j = 1; j < std::size(rings); ++j) {
        auto hi = corners(car, rings[j]);
        for (unsigned i = 0; i < 4; i++) {
            const unsigned k = (i + 1) % 4;
            quad(lo[i], lo[k], hi[k], hi[i], j, i);
        }
        lo = hi;
    }
    quad(lo[0], lo[1], lo[2], lo[3], std::size(rings), 0);
}
inline ActorHit contact(V p, V radius, double seconds) {
    V d = glm::abs(p - bottom);
    if (d.x > 13. + radius.x || d.z > 109. + radius.z || p.y < base - radius.y || p.y > 93. + radius.y)
        return {};
    for (unsigned i = 0; i < 2; ++i) {
        auto car = cabin(i, seconds);
        const V v = p - car.center;
        if (std::abs(v.y) > 3.04 + radius.y ||
            std::abs(glm::dot(v, right)) > 1.34 + std::max(radius.x, radius.z) ||
            std::abs(glm::dot(v, downhill)) > 3.44 + std::max(radius.x, radius.z))
            continue;
        ActorProbe probe{p, radius};
        bool hit = false;
        shell(car, [&](V a, V b, V c, V d, unsigned, unsigned) {
            hit = hit || probe.triangle(a, b, c) || probe.triangle(a, c, d);
        });
        if (hit)
            return {"Cabine du funiculaire", probe.normal, car.velocity};
    }
    return {};
}

inline void append(auto &mesh, F eye, double seconds) {
    const F offset = F(bottom) - eye;
    if (std::abs(offset.x) > 442.f || std::abs(offset.z) > 538.f)
        return;
    constexpr F metal{.721f, .767f, .78f}, graphite{.113f, .14f, .164f}, glass{.129f, .215f, .242f},
        steel{.468f, .517f, .521f}, trim{.827f, .865f, .879f};
    for (unsigned i = 0; i < 2; ++i) {
        const auto car = cabin(i, seconds);
        const F delta = F(car.center) - eye;
        const float d2 = glm::dot(delta, delta);
        if (d2 > 430.f * 430.f)
            continue;
        const bool detail = d2 < 120.f * 120.f;
        shell(car, [&](V a, V b, V c, V d, unsigned band, unsigned side) {
            const bool pane = band == 4 || band == 6;
            F color = band <= 1 ? graphite : band == 2 ? steel : pane ? glass : metal;
            // The silver skirt and the tinted cabin use the same material
            // response as painted vehicles and glass. A lighter upper edge
            // keeps the sloping windscreen legible even under the trees.
            if (band == 4) {
                const F n = F(glm::normalize(glm::cross(b - a, d - a)));
                const F shade{.043f, .067f, .076f}, sky{.253f, .433f, .512f};
                unsigned first = mesh.add(F(a), n, shade, 1.f);
                mesh.add(F(b), n, shade, 1.f);
                mesh.add(F(c), n, sky, 1.f);
                mesh.add(F(d), n, sky, 1.f);
                mesh.face(first, first + 1, first + 2);
                mesh.face(first, first + 2, first + 3);
            } else {
                mesh.quad(F(a), F(b), F(c), F(d), color, pane ? 1.f : band > 1 ? 4.f : 0.f);
            }
            if (!detail || !pane)
                return;
            const V n = glm::normalize(glm::cross(b - a, d - a));
            auto at = [&](double u, double v, double depth = .012) {
                return F(glm::mix(glm::mix(a, b, u), glm::mix(d, c, u), v) + depth * n);
            };
            auto strip = [&](double l, double r, double low, double top, F tint) {
                mesh.quad(at(l, low), at(r, low), at(r, top), at(l, top), tint);
            };
            double frame = side % 2 ? .014 : .064;
            strip(0., frame, 0., 1., metal);
            strip(1. - frame, 1., 0., 1., metal);
            if (band == 6) {
                for (double v : {.20, .4, .6, .8})
                    strip(frame, 1. - frame, v - .009, v + .009, steel);
            } else if (side % 2) {
                for (double u : {.14, .28, .50, .72, .86}) {
                    strip(u - .008, u + .008, 0., 1., steel);
                    strip(u - .012, u - .008, 0., 1., graphite);
                }
                strip(frame, 1. - frame, .019, .054, graphite);
                strip(frame, 1. - frame, .957, .979, trim);
            } else {
                strip(frame, 1. - frame, 0., .078, graphite);
                strip(frame, 1. - frame, .947, 1., metal);
                strip(frame, frame + .016, .078, .947, graphite);
                strip(1. - frame - .016, 1. - frame, .078, .947, graphite);
                strip(frame, 1. - frame, .927, .947, graphite);
                strip(frame, 1. - frame, .006, .021, trim);
                if (d2 < 48.f * 48.f) {
                    // Thin rubber blade and hinge sit proud of the glass.
                    mesh.quad(at(.61, .068, .024), at(.63, .068, .024), at(.32, .195, .024),
                              at(.32, .177, .024), graphite);
                    mesh.quad(at(.208, .196, .037), at(.625, .13, .037), at(.625, .15, .037),
                              at(.208, .216, .037), graphite);
                }
            }
        });
        if (!detail)
            continue;
        // Pairs of narrow recessed joints and highlights run across the
        // downhill end panel. The slope follows the same ring as contact.
        for (int j = 1; j <= 5; ++j) {
            const double t = j / 6.;
            const double y = std::lerp(-1.6, .42, t);
            const double z = std::lerp(3.15, 3.42, t) + .018;
            mesh.quad(F(car.at(-1.21, y, z)), F(car.at(1.21, y, z)), F(car.at(1.21, y + .023, z)),
                      F(car.at(-1.21, y + .023, z)), steel, 4.f);
            mesh.quad(F(car.at(-1.21, y + .023, z)), F(car.at(1.21, y + .023, z)),
                      F(car.at(1.21, y + .058, z + .016)), F(car.at(-1.21, y + .058, z + .016)), trim, 4.f);
        }
        for (double s : {-1., 1.}) {
            double x = s * 1.336;
            auto edge = [&](double left, double high, double right, double bottom, F paint) {
                mesh.quad(F(car.at(x, bottom, left)), F(car.at(x, bottom, right)), F(car.at(x, high, right)),
                          F(car.at(x, high, left)), paint);
            };
            edge(-3.34, .403, 3.29, .318, graphite);
            edge(-3.34, .317, 3.29, .274, trim);
            for (double u : {-1.473, .01, 1.468})
                edge(u - .023, .26, u + .023, -.123, steel);
        }
    }
}
} // namespace ik::funicular
