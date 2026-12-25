#pragma once
#include "pedestrian.hpp"

namespace ik::paris_walk {
inline F headAt(F hip, const Manner &pose) {
    float lean = pose.running ? .054f : gesture::stop(pose.moving).w;
    if (pose.seated)
        lean += gesture::chair(pose.sit).y + .021f * pose.gesture + .025f * pose.sip;
    return hip +
           F(.024f * pose.gaze + .022f * pose.lean + .009f * pose.weight,
             .692f - .031f * pose.flinch - (pose.phone ? .037f * pose.gesture : 0.f) + .006f * pose.breath -
                 .012f * pose.nod,
             .07f + lean + (pose.phone ? .052f * pose.gesture : 0.f) + .023f * pose.nod);
}

// Face and lips share one frame, including a glance at the handle before
// lifting the cup. A passing aircraft can interrupt the sip and turn the head.
struct Look {
    F side, up, forward;
    F lips(F head) const { return head - .071f * up + .099f * forward; }
};
inline Look faceAt(const Manner &pose) {
    float down = pose.phone ? pose.gesture : 0.f;
    float yaw = std::lerp(pose.gaze, -.23f, down);
    float tilt = .49f * down - pose.lookUp + .31f * pose.flinch + .18f * pose.nod;
    if (pose.seated) {
        tilt += gesture::chair(pose.sit).z;
        const float reach = float(sm(0., .20, pose.sip) * (1. - sm(.38, .82, pose.sip)));
        yaw = std::lerp(yaw, .26f, reach);
        tilt = std::lerp(tilt, .41f, reach);
    }
    const F ahead(sinf(yaw), 0, cosf(yaw));
    return {{ahead.z, 0, -ahead.x},
            cosf(tilt) * F(0, 1, 0) + sinf(tilt) * ahead,
            cosf(tilt) * ahead - sinf(tilt) * F(0, 1, 0)};
}

struct Cup {
    F center, up, forward, hand;
    F rim() const { return center + .046f * up - .047f * forward; }
};
inline constexpr F saucerCup(.126f, .839f, .483f), cupHandle(.048f, 0, 0);
inline Cup cupAt(F hip, const Manner &pose) {
    const float u = pose.sip;
    const auto key = gesture::sample(gesture::drinking, u);
    // Keep an exact rigid grip across the key compression error at pick-up.
    constexpr float hold = .3125f;
    float angle = u <= hold ? 0.f : key.w;
    float c = cosf(angle), s = sinf(angle);
    Cup cup{saucerCup, {0, c, -s}, {0, s, c}, F(key)};
    if (!pose.bench && u <= hold) {
        cup.hand = glm::mix(cup.hand, cup.center + cupHandle, float(sm(.21875, .25, u)));
        return cup;
    }
    if (pose.bench) {
        // On a park bench there is no saucer. Already holding the cup.
        cup.center = glm::mix(F(.127f, .727f, .414f), F(key) - cupHandle, float(sm(0., .62, u)));
    } else {
        const F correction = saucerCup + cupHandle - F(gesture::drinking[10]);
        cup.center = F(key) - cupHandle + correction * float(1. - sm(hold, .45, u));
    }
    if (u > .74f) {
        const F lips = faceAt(pose).lips(headAt(hip, pose));
        cup.center += (lips - cup.rim()) * float(sm(.74, .96, u));
    }
    cup.hand = cup.center + cupHandle;
    return cup;
}
} // namespace ik::paris_walk
