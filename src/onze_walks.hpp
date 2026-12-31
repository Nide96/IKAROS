#pragma once
#include "montorgueil_walks.hpp"

namespace ik::onze_walks {
using cadet_walks::way;
#include "onze_walks.inc"

namespace douze {
#include "douze_walks.inc"
}

namespace vingt {
#include "vingt_walks.inc"
}

namespace poteau {
#include "poteau_walks.inc"
}
inline bool northern(F eye, float r) {
    return eye.x >= 2730.f - r && eye.x <= 5250.f + r && eye.z >= -4096.f - r && eye.z <= -3050.f + r &&
           eye.y >= 10.f - r && eye.y <= 100.f + r;
}
inline bool eastern(F eye, float r) {
    return eye.x >= 6350.f - r && eye.x <= 8400.f + r && eye.z >= -1900.f - r && eye.z <= 1050.f + r &&
           eye.y >= 15.f - r && eye.y <= 99.f + r;
}
inline bool within(F eye, float r) {
    return eye.x >= 5620.f - r && eye.x <= 8100.f + r && eye.z >= -1010.f - r && eye.z <= 1940.f + r &&
           eye.y >= 2.f - r && eye.y <= 32.f + r;
}
inline bool near(bool paris, F eye, float r) {
    if (!paris || (!within(eye, r) && !eastern(eye, r) && !northern(eye, r)))
        return false;
    auto close = [&](const auto &routes) {
        for (const auto &w : routes)
            if (cadet_walks::nearStreet(w.route, eye, r))
                return true;
        return false;
    };
    return (northern(eye, r) && close(poteau::ways)) ||
           (eastern(eye, r) && close(vingt::ways)) ||
           (within(eye, r) && ((eye.z <= 680.f + r && close(ways)) || (eye.z >= 550.f - r && close(douze::ways))));
}

inline constexpr unsigned firstSeed = 3471011, interval = 1193;
using montorgueil_walks::pedestrian;
using montorgueil_walks::step;

inline void visit(bool paris, F eye, double seconds, float r, const paris_walk::Aircraft &drone,
                  auto callback) {
    if (!paris || (!within(eye, r) && !eastern(eye, r) && !northern(eye, r)))
        return;
    auto walk = [&](const auto &routes, const auto &levels, unsigned base, float datum = 0.f) {
        for (unsigned i = 0; i < std::size(routes); ++i) {
            const auto &w = routes[i];
            const auto &c = w.route;
            if (!cadet_walks::nearStreet(c, eye, r))
                continue;
            unsigned first = base + i * interval;
            double pace = (w.windows[0].x != 0.f ? .94 : 1.06) + .27 * unit(first + 1);
            // Only the broad pavements have room for pairs abreast.
            float room = c.radius >= 1.2f ? .77f : c.radius >= .75f ? .68f : .1f;
            paris_walk::circuit(
                eye, seconds, r, c.length, c.radius, room, int(c.parties), first, step, unit(first), pace, false,
                [&](paris_walk::Track path) {
                    auto p = city_walks::ground(c, path, levels);
                    p.point.y += datum;
                    return p;
                },
                [&](const paris_walk::Place &place, double walk, unsigned seed, bool) {
                    callback(pedestrian(w, place, walk, seed, (seed - first) / step, drone));
                },
                2.7f);
        }
    };
    if (northern(eye, r))
        walk(poteau::ways, poteau::grades, 5911031, 46.f);
    if (eastern(eye, r))
        walk(vingt::ways, vingt::grades, 4911031, 48.f);
    if (!within(eye, r))
        return;
    if (eye.z <= 680.f + r)
        walk(ways, grades, firstSeed);
    if (eye.z >= 550.f - r)
        walk(douze::ways, douze::grades, 3911023);
}
} // namespace ik::onze_walks
