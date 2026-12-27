#pragma once
#include "sim.hpp"

namespace ik {
// Sport control using only sticks. Brake early around the patio pillars,
// then recover speed on the longer garden and Ferronnerie straights.
inline Sticks referenceVentre(const Flight &f, double pitch) {
    const auto &b = f.a;
    const auto s = ventre::project(b.p).station;
    double speed = 5. + pitch * 10.;
    auto limit = [&](int start, int end, double maximum) {
        const double left = ventre::distance[start] - s;
        const double past = s - ventre::distance[end];
        if (left > 0.)
            speed = std::min(speed, std::sqrt(maximum * maximum + left * 10.));
        else
            speed = std::min(speed, maximum + std::max(0., past) * .9);
    };
    limit(2, 3, 5.);
    limit(4, 6, 8.);
    limit(8, 12, 4.);
    limit(13, 16, 5.);
    limit(16, 19, 3.);
    limit(22, 22, 3.);
    limit(24, 25, 7.);
    limit(26, 30, 5.);
    limit(34, 37, 4.);
    limit(38, 40, 8.);
    limit(42, 43, 7.);
    const V center = ventre::point(s);
    const V direction =
        glm::normalize(ventre::flat(ventre::point(s + std::max(.45, speed * .18)) - center));
    const V offset = ventre::flat(center - b.p);
    const V drift = ventre::flat(b.v) - direction * glm::dot(b.v, direction);
    const V look = f.flatForward(b.q), side = glm::cross(look, up);
    const V aim = glm::normalize(ventre::flat(ventre::point(s + 4.) - b.p));
    const double y = ventre::point(s + .48 * std::max(horiz(b.v), 1.)).y;
    const V target = (speed * direction + 2.5 * offset - .46 * drift) / f.sportSpeed();
    return {clamp(.38 * (y - b.p.y) - .077 * b.v.y, -.75, .75), clamp(1.1 * glm::dot(aim, side), -.65, .65),
            glm::dot(target, side), glm::dot(target, look)};
}
} // namespace ik
