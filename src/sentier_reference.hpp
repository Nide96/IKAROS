#pragma once
#include "sim.hpp"

namespace ik {
// Follow the centreline with Sport sticks. Brake for each door, turn
// across rue Saint-Denis at walking speed, then accelerate on rue de Palestro.
inline Sticks referenceSentier(const Flight &f, double pitch) {
    const auto &b = f.a;
    const auto s = sentier::project(b.p).station;
    double speed = 5. + pitch * 10.;
    auto limit = [&](int start, int end, double maximum) {
        const double left = sentier::distance[start] - s;
        const double past = s - sentier::distance[end];
        if (left > 0.)
            speed = std::min(speed, std::sqrt(maximum * maximum + left * 10.));
        else
            speed = std::min(speed, maximum + std::max(0., past) * .9);
    };
    limit(8, 9, 5.);
    limit(10, 13, 2.);
    limit(14, 15, 5.);
    limit(18, 19, 6.);
    limit(20, 23, 3.);
    limit(27, 29, 5.);
    limit(31, 33, 5.);
    limit(37, 39, 3.);
    limit(40, 41, 5.);
    limit(45, 47, 3.);
    const V center = sentier::point(s);
    const V direction =
        glm::normalize(sentier::flat(sentier::point(s + std::max(.45, speed * .18)) - center));
    const V offset = sentier::flat(center - b.p);
    const V drift = sentier::flat(b.v) - direction * glm::dot(b.v, direction);
    const V look = f.flatForward(b.q), side = glm::cross(look, up);
    const V aim = glm::normalize(sentier::flat(sentier::point(s + 4.) - b.p));
    const double y = sentier::point(s + .48 * std::max(horiz(b.v), 1.)).y;
    const V target = (speed * direction + 2.5 * offset - .46 * drift) / f.sportSpeed();
    return {clamp(.38 * (y - b.p.y) - .077 * b.v.y, -.75, .75), clamp(1.1 * glm::dot(aim, side), -.65, .65),
            glm::dot(target, side), glm::dot(target, look)};
}
} // namespace ik
