#pragma once
#include "paris_walk.hpp"

namespace ik::promenade {
inline unsigned append(Mesh &mesh, F eye, double elapsed, int weather, int quality,
                       const paris_walk::Aircraft &drone = {}) {
    const float limit = quality == 2 ? 110.f : quality ? 82.f : 49.f;
    unsigned count = 0;
    visit(eye, elapsed, limit, [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
        ++count;
        paris_walk::drawWalker(mesh, eye, p, limit, walk, seed, weather, quality, covered, drone);
    });
    return count;
}
} // namespace ik::promenade
