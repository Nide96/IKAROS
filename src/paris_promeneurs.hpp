#pragma once
#include "paris_walk.hpp"

namespace ik::promenade {
inline void append(Mesh &mesh, F eye, double elapsed, int weather, int quality) {
    const float limit = quality == 2 ? 110.f : quality ? 82.f : 49.f;
    visit(eye, elapsed, limit, [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
        paris_walk::drawWalker(mesh, eye, p, limit, walk, seed, weather, quality, covered);
    });
}
} // namespace ik::promenade
