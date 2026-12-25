#pragma once
#include "launch_settings.hpp"
#include <SDL3/SDL_timer.h>

namespace ik {
// Include input, drawing and presentation in this frame's time. A slow
// frame never creates a backlog or makes us skip a physics step.
constexpr Uint64 frameDelayNs(int maxFps, Uint64 start, Uint64 now) {
    if (!maxFps || !LaunchSettings::validMaxFps(maxFps) || now < start)
        return 0;
    const Uint64 period = (1'000'000'000ULL + maxFps - 1) / maxFps;
    const Uint64 elapsed = now - start;
    return elapsed < period ? period - elapsed : 0;
}

// Only interactive launcher sessions call this, after presenting the frame.
// The next input poll and physics update see the actual elapsed time.
inline Uint64 limitFrame(int maxFps, Uint64 start) {
    if (!maxFps)
        return 0;
    const Uint64 wait = frameDelayNs(maxFps, start, SDL_GetTicksNS());
    if (wait)
        SDL_DelayPrecise(wait);
    return wait;
}
} // namespace ik
