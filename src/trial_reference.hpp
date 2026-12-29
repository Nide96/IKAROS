#pragma once
#include "sim.hpp"
#include "verrieres_reference.hpp"
#include "ventre_reference.hpp"
#include "sentier_reference.hpp"

// Stick inputs only for unranked inspections and CPU calibration. Turning
// under the rotunda requires braking while the target is still ahead.
namespace ik {
inline Sticks referenceTunnel(const Flight &f, double pitch) {
    const auto &b = f.a;
    const auto &track = f.rush.route();
    const double s = track.station(b.p);
    const auto center = track.circuitPoint(s);
    const V look = f.flatForward(b.q), side = glm::cross(look, up);
    double speed = pitch * f.sportSpeed();
    if (track.cathedral()) {
        // Brake before the two reversals on the water and before the climb.
        auto slow = [&](int first, int last, double limit) {
            double remaining = cathedrale::distance[first] - s;
            double past = s - cathedrale::distance[last];
            speed = std::min(speed, remaining > 0. ? std::sqrt(limit * limit + remaining * 10.)
                                                    : limit + std::max(0., past) * .8);
        };
        slow(106, 115, 9.);
        slow(118, 125, 9.);
        slow(143, 150, 8.);
    }
    const V direction = glm::normalize(tuileries_trial::flat(track.circuitPoint(s + .35 * speed) - center));
    const V offset = tuileries_trial::flat(center - b.p);
    const V drift = tuileries_trial::flat(b.v) - direction * glm::dot(b.v, direction);
    const V target = (speed * direction + 2.5 * offset - .46 * drift) / f.sportSpeed();
    const double y = track.circuitPoint(s + .48 * std::max(horiz(b.v), 1.)).y;
    return {clamp(.38 * (y - b.p.y) - .077 * b.v.y, -.75, .75), clamp(1.1 * glm::dot(direction, side), -.65, .65),
            glm::dot(target, side), glm::dot(target, look)};
}
inline Sticks referenceCircuit(const Flight &f, double pitch) {
    if (f.rush.route().tunnel() || f.rush.route().cathedral()) return referenceTunnel(f, pitch);
    if (f.rush.route().sentier()) return referenceSentier(f, pitch);
    return f.rush.route().ventre() ? referenceVentre(f, pitch) : referenceVerrieres(f, pitch);
}
inline Sticks referenceTurn(const Flight &f, double pitch) {
    const auto &track = f.rush.route();
    const auto &body = f.a;
    const V delta = track.gates[f.rush.next] - body.p;
    const V look = f.flatForward(body.q), right = glm::cross(look, up);
    const V aim = track.normal(f.rush.next);
    const double toCorner = glm::dot(track.corner - body.p, track.forward);
    const bool approach = f.rush.next < 2;
    const double drive =
        approach ? std::min(pitch, .034 * toCorner)
                 : pitch * clamp(.19 + .034 * glm::dot(body.p - track.corner, track.exitAxis), .17, 1.);
    const V side = track.right(f.rush.next);
    double roll = .13 * glm::dot(delta, side) - .035 * glm::dot(body.v, side);
    const V input = drive * aim + clamp(roll, -.65, .65) * side;
    return {clamp(.38 * delta.y - .077 * body.v.y, -.75, .75), clamp(1.1 * glm::dot(aim, right), -.65, .65),
            glm::dot(input, right), glm::dot(input, look)};
}
} // namespace ik
