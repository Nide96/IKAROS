#pragma once
#include "world.hpp"

namespace ik::paris_walk::gesture {
#include "gesture_curves.inc"

// Uniform time samples from the offline rig. Near and distant walkers,
// reflections and collision probes all read the same immutable controls.
template <size_t N> inline glm::vec4 sample(const glm::vec4 (&keys)[N], float phase) {
    const float p = std::clamp(phase, 0.f, 1.f) * (N - 1);
    const auto i = std::min(size_t(p), N - 2);
    return glm::mix(keys[i], keys[i + 1], p - float(i));
}
inline glm::vec4 stop(float moving) {
    // Residual arm swing, head turn, nod, forward head shift.
    if (moving >= 1.f)
        return braking[0];
    if (moving <= 0.f)
        return braking[std::size(braking) - 1];
    return sample(braking, 1.f - moving);
}
inline glm::vec4 chair(float sit) {
    // Weight on the seat, forward head shift, head pitch and elbow flexion.
    if (sit <= 0.f)
        return sitting[0];
    if (sit >= 1.f)
        return sitting[std::size(sitting) - 1];
    return sample(sitting, sit);
}
inline constexpr float standOffset = .14f;
inline constexpr float footRest(float sign) {
    return .158f + .026f * sign;
}
// Two side steps. The leading foot moves first, the trailing foot joins it.
// Offsets are relative to the moving pelvis. Reversing the clock exchanges
// the leading foot on the way out and preserves the same support patches.
inline F lateralFoot(float sign, float distance, float progress) {
    float start = progress < .5f ? 0.f : .5f;
    float t = clamp(4.f * (progress - start) - (sign * distance < 0.f ? 1.f : 0.f), 0.f, 1.f);
    float place = start + .5f * float(sm(0., 1., t));
    float height = .064f * float(sq(4.f * t * (1.f - t)));
    // Step clear of the seat before crossing the first front chair leg.
    float ahead = float(sm(0., .45, place)) - progress;
    return {.118f * sign + (place - progress) * distance, height, footRest(sign) + ahead * standOffset};
}
inline constexpr float stance = .57f;
inline glm::vec4 swing(float phase) {
    // Stride fraction, height above pavement, sole pitch and lateral clearance.
    if (phase <= stance)
        return {};
    return sample(freeFoot, (phase - stance) / (1.f - stance));
}
} // namespace ik::paris_walk::gesture
