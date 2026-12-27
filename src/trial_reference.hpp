#pragma once
#include "sim.hpp"
#include "verrieres_reference.hpp"
#include "ventre_reference.hpp"
#include "sentier_reference.hpp"

// Stick inputs only for unranked inspections and CPU calibration. Turning
// under the rotunda requires braking while the target is still ahead.
namespace ik {
inline Sticks referenceCircuit(const Flight &f, double pitch) {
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
