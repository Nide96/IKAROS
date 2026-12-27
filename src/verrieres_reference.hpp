#pragma once
#include "sim.hpp"

namespace ik {
// Deterministic Sport inspection, sticks only. Brake before the two
// right-angle turns and before crossing the narrow street into Verdeau.
inline Sticks referenceVerrieres(const Flight &f, double pitch) {
    const auto &b = f.a;
    const auto s = verrieres::project(b.p).station;
    double speed = 5. + pitch * 10.;
    for (int bend : {9, 13, 20}) {
        const double left = verrieres::distance[bend] - s;
        if (left > 0.)
            speed = std::min(speed, std::sqrt(1.8 * 1.8 + left * 10.));
        else
            speed = std::min(speed, 2.4 - left * 1.25);
    }
    const double stairs = verrieres::distance[9], lower = verrieres::distance[13];
    if (s >= stairs && s <= lower)
        speed = std::min(speed, 3.);
    // Look ahead through each crossing but cap speed before the descent.
    const double crossing = verrieres::distance[16] - s;
    if (crossing > -21.)
        speed = std::min(speed, 5. + .45 * std::max(0., crossing));
    const double hotel = verrieres::distance[7] - s;
    if (hotel > -16.)
        speed = std::min(speed, 8.5 + .6 * std::max({0., hotel - 3., -4. - hotel}));
    const V center = verrieres::point(s);
    const V direction =
        glm::normalize(verrieres::flat(verrieres::point(s + std::max(.45, speed * .18)) - center));
    const V offset = verrieres::flat(center - b.p);
    const V drift = verrieres::flat(b.v) - direction * glm::dot(b.v, direction);
    const V look = f.flatForward(b.q), side = glm::cross(look, up);
    const V aim = glm::normalize(verrieres::flat(verrieres::point(s + 4.) - b.p));
    const double y = verrieres::point(s + .48 * std::max(horiz(b.v), 1.)).y;
    const V target = (speed * direction + 2.5 * offset - .46 * drift) / f.sportSpeed();
    return {clamp(.38 * (y - b.p.y) - .077 * b.v.y, -.75, .75), clamp(1.1 * glm::dot(aim, side), -.65, .65),
            glm::dot(target, side), glm::dot(target, look)};
}
} // namespace ik
