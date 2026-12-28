#pragma once
#include "paris_walk.hpp"
#include "city_walks_render.hpp"
#include "quais_pietons_motion.inc"

namespace ik::quais_pietons {
inline unsigned append(Mesh &mesh, F eye, double elapsed, int weather, int quality,
                       const paris_walk::Aircraft &drone) {
    const float range = quality == 2 ? 110.f : quality ? 78.f : 48.f;
    unsigned count = 0;
    visit(true, eye, elapsed, range, drone, [&](const Person &p) {
        const auto &c = ways[(p.seed - firstSeed) / interval].route;
        F d = p.place.point - eye;
        city_walks::draw(mesh, c, p, weather, paris_walk::figureDetail(quality, glm::dot(d, d)));
        ++count;
    });
    return count;
}
} // namespace ik::quais_pietons
