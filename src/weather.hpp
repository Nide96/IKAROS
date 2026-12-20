#pragma once
#include "world.hpp"

namespace ik {
// Both cameras and the physics thread evaluate the same timeline. Regenerate
// from the current instant so rewinding a flight requires no particle history.
inline F2 parisForecast(int preset, double seconds) {
    if (preset != 3)
        return F2(preset == 1, preset == 2);
    double t = fmod(seconds, 180.);
    return F2(sm(18., 36., t) - sm(64., 83., t), sm(87., 110., t) - sm(142., 176., t));
}

// Both alpine and Paris flights can transition to snow. Perth gets a
// second, lighter shower in that part of the summer weather cycle.
inline F2 worldForecast(bool paris, bool alpine, int preset, double seconds) {
    const F2 sky = parisForecast(preset, seconds);
    if (paris || alpine)
        return sky;
    return F2(sky.x + (preset == 3 ? .68f * sky.y : 0.f), 0.f);
}

} // namespace ik
