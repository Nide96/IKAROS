#pragma once
#include "cadet_walks.hpp"

namespace ik::montorgueil_walks {
using cadet_walks::way;
using city_walks::Person;
using city_walks::Role;
#include "montorgueil_walks.inc"

inline bool within(F eye, float r) {
    return eye.x >= 3800.f - r && eye.x <= 4410.f + r && eye.z >= -1585.f - r && eye.z <= -625.f + r &&
           eye.y >= 3.f - r && eye.y <= 22.f + r;
}
inline bool near(bool paris, F eye, float r) {
    if (paris && within(eye, r))
        for (const auto &w : ways)
            if (cadet_walks::nearStreet(w.route, eye, r))
                return true;
    return false;
}

inline constexpr unsigned firstSeed = 2921003, interval = 1193, step = 37;
inline Person pedestrian(const cadet_walks::Way &w, const paris_walk::Place &place, double walk,
                         unsigned seed, unsigned j, const paris_walk::Aircraft &drone) {
    const auto &c = w.route;
    // Keep companions on the same conversation clock, including short stops.
    const bool second = j % 5 == 1;
    const bool pair = c.radius >= .75f && (second || (j % 5 == 0 && j + 1 < c.parties));
    const bool family = pair && unit(seed - (second ? step : 0u) + 145) < .27;
    const bool courier = !pair && unit(seed + 162) < .11;
    const bool market = w.windows[0].x != 0.f;
    const bool bag = !courier && !pair && c.radius > .85f && unit(seed + 164) < (market ? .48 : .19);
    const Role role = family && second ? Role::Youth
                      : courier        ? Role::Courier
                      : market || bag  ? Role::Shopper
                                       : Role::Tourist;
    float stature =
        role == Role::Youth ? (.756f + .076f * float(unit(seed + 165))) / paris_walk::scaleFor(seed) : 1.f;
    Person person{place, seed, role, walk / stature, walk, false, j, stature, bag};
    auto &p = person.place;
    auto &m = p.manner;
    if (bag || courier)
        m.phone = false;
    if (family) {
        m.lookUp += (second ? .34f : -.25f) * (.27f + .73f * std::abs(m.gaze));
        m.gaze = std::lerp(m.gaze, second ? -.87f : .87f, .43f * (1.f - m.moving));
    } else if (!pair && !courier && !m.phone)
        cadet_walks::browse(w, person);
    m = paris_walk::react(p, drone, seed, false, person.scale());
    if (bag) {
        m.gestureSide = -1;
        m.shield = -std::abs(m.shield);
        m.swing *= .54f;
    }
    return person;
}

inline void visit(bool paris, F eye, double seconds, float r, const paris_walk::Aircraft &drone,
                  auto callback) {
    if (!paris || !within(eye, r))
        return;
    for (unsigned i = 0; i < std::size(ways); ++i) {
        const auto &w = ways[i];
        const auto &c = w.route;
        if (!cadet_walks::nearStreet(c, eye, r))
            continue;
        unsigned first = firstSeed + i * interval;
        double pace = (w.windows[0].x != 0.f ? .94 : 1.06) + .27 * unit(first + 1);
        // Only the broad pedestrian streets have room for pairs abreast.
        float room = c.radius >= 1.2f ? .77f : c.radius >= .75f ? .68f : .1f;
        paris_walk::circuit(
            eye, seconds, r, c.length, c.radius, room, int(c.parties), first, step, unit(first), pace, false,
            [&](paris_walk::Track path) { return city_walks::ground(c, path, grades); },
            [&](const paris_walk::Place &place, double walk, unsigned seed, bool) {
                callback(pedestrian(w, place, walk, seed, (seed - first) / step, drone));
            },
            2.7f);
    }
}
} // namespace ik::montorgueil_walks
