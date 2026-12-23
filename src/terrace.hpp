#pragma once
#include "street_motion.hpp"
#include "actor_probe.hpp"
#include <span>

namespace ik::cafe {
struct Table {
    F center, axis;
    unsigned seed;
    glm::mat3 basis() const { return {glm::cross(F(up), axis), F(up), axis}; }
};
// Measured ground levels beside the gardens and on the Elizabeth Quay
// promenade. Keep the footprints clear of the pedestrian strips.
constexpr Table rivoli[]{{{2912.4207f, 6.8790f, -819.4031f}, cycles::axis, 2047},
                         {{2915.1025f, 6.8502f, -818.0587f}, cycles::axis, 2184},
                         {{2917.7844f, 6.8165f, -816.7143f}, cycles::axis, 2321}};
constexpr Table quay[]{{{38, 2.4f, -124}, {1, 0, 0}, 3256},
                       {{41, 2.4f, -124}, {1, 0, 0}, 3393},
                       {{44, 2.4f, -124}, {1, 0, 0}, 3530}};
// Both terraces lie on the walkable slabs around the basin. Groups are
// disjoint from the two pedestrian circuits and the fountain's rim.
constexpr Table stravinsky[]{
    {{4498.58109f, 9.52f, -257.75193f}, {-.475032f, 0, .879969f}, 4832},
    {{4497.03724f, 9.52f, -254.89203f}, {-.475032f, 0, .879969f}, 4969},
    {{4495.49338f, 9.52f, -252.03213f}, {-.475032f, 0, .879969f}, 5106},
    {{4496.14557f, 9.52f, -230.88387f}, {.879969f, 0, .475032f}, 5243},
    {{4499.00547f, 9.52f, -229.34002f}, {.879969f, 0, .475032f}, 5380},
    {{4501.86537f, 9.52f, -227.79616f}, {.879969f, 0, .475032f}, 5517},
};
// Two groups outside the walking circuits, east of the Innocents and
// south of the Palmier. Contacts and patrons use the same local datum.
constexpr Table coeur[]{
    {{4278.63282f, 8.46153f, -385.56355f}, {-0.37092047f, 0, 0.92866464f}, 9104},
    {{4277.45330f, 8.47584f, -382.61040f}, {-0.37092047f, 0, 0.92866464f}, 9241},
    {{4276.26635f, 8.49024f, -379.63867f}, {-0.37092047f, 0, 0.92866464f}, 9378},
    {{4201.08567f, 9.25835f, -24.45602f}, {0.99428096f, 0, 0.10679594f}, 9515},
    {{4204.14805f, 9.25089f, -24.12709f}, {0.99428096f, 0, 0.10679594f}, 9652},
    {{4207.21044f, 9.24200f, -23.79815f}, {0.99428096f, 0, 0.10679594f}, 9789},
};
constexpr float seat = .78f, top = .755f, radius = .451f, height = 2.62f, rim = 2.19f;
inline void visit(bool paris, F eye, float range, double time, auto table, auto guest) {
    for (std::span<const Table> tables :
         {std::span<const Table>(paris ? rivoli : quay, std::size(quay)),
          std::span<const Table>(stravinsky, paris ? std::size(stravinsky) : 0),
          std::span<const Table>(coeur, paris ? std::size(coeur) : 0)}) {
        for (auto &t : tables) {
            F delta = t.center - eye;
            if (glm::dot(delta, delta) > range * range)
                continue;
            table(t);
            double turn = time * (.62 + .18 * unit(t.seed)) + 2. * pi * unit(t.seed + 11);
            for (int i = 0; i < 2; ++i) {
                unsigned seed = t.seed + 51 * i;
                F forward = i ? -t.axis : t.axis;
                paris_walk::Place p{t.center - seat * forward, forward, {}};
                auto &m = p.manner;
                m.seated = true;
                m.moving = 0;
                // Each pair alternates talking and listening. A drink interrupts
                // the hand gesture and briefly brings the gaze back to the cup.
                double phase = turn + i * pi;
                m.sip = float(sm(.73, .98, sin(.73 * phase + 6.28 * unit(seed + 13))));
                m.gesture = (1.f - m.sip) * float(sm(-.17, .7, sin(phase)) * (.68 + .32 * sin(4.2 * phase)));
                m.gaze = (1.f - m.sip) * float(.14 * sin(1.7 * phase) + .39 * sm(.68, 1., cos(.57 * phase)));
                m.lookUp = -.13f * m.sip + .065f * float(sin(3.2 * phase));
                guest(p, 0., seed, true);
            }
        }
    }
}

// Use the same dimensions, chair supports and canopy facets in both passes.
// Local +Z points along the seats, +Y up, the table is at the origin.
inline void legs(auto line) {
    for (float s : {-1.f, 1.f})
        for (float x : {-.179f, .179f})
            for (float z : {-.16f, .16f})
                line(F(x, -.034f, s * (seat + z)), F(x, z < 0 ? .43f : .91f, s * (seat + z)), .017f);
}
inline void awning(auto panel) {
    constexpr int n = 16;
    auto edge = [](int i) {
        float a = float(2. * pi / n) * float(i % n);
        return F(1.218f * cosf(a), rim, 1.218f * sinf(a));
    };
    for (int i = 0; i < n; ++i)
        panel(F(0, height, 0), edge(i + 1), edge(i), i % 2);
}
inline ActorHit contact(const Table &t, V point, V reach) {
    glm::dmat3 basis(t.basis());
    ActorProbe probe{glm::transpose(basis) * (point - V(t.center)), reach};
    auto disk = [&](float y, float r, float half) {
        V d = probe.point * V(1, 0, 1);
        d *= std::min(1., r / std::max(.0001, glm::length(d)));
        d.y = std::clamp(probe.point.y, double(y - half), double(y + half));
        return probe.resolve((probe.point - d) / reach, reach);
    };
    bool hit = probe.capsule(V(0), double(height) * up, .026) || disk(top, radius, .022f) ||
               disk(.034f, .237f, .034f);
    for (float s : {-1.f, 1.f})
        hit = hit || probe.box({0, .433, s * seat}, {.218, .022, .196}) ||
              probe.box({0, .802, s * (seat + .16f)}, {.21, .11, .018});
    legs([&](F a, F b, float r) { hit = hit || probe.capsule(V(a), V(b), r); });
    if (!hit && probe.point.y + reach.y > rim - .09)
        awning([&](F a, F b, F c, bool) {
            V low = .09 * up;
            hit = hit || probe.triangle(V(a), V(b), V(c)) || probe.triangle(V(b), V(c), V(c) - low) ||
                  probe.triangle(V(b), V(c) - low, V(b) - low);
        });
    if (hit)
        return {"Impact avec la terrasse", basis * probe.normal, V(0)};
    return {};
}
} // namespace ik::cafe
