#pragma once
#include <cstdint>

namespace ik::gpu {
// During the first Wayland commits a correct buffer may be followed by the
// previous tiled size. Require agreement across distinct presentations before
// warming the scene. The live checks during a measurement remain immediate.
struct BenchmarkSurface {
    static constexpr unsigned width = 1920, height = 1200;
    unsigned frames = 0;
    uint64_t since = 0;
    bool ready(uint64_t ms, bool fullscreen, unsigned bufferWidth, unsigned bufferHeight, int pixelWidth,
               int pixelHeight) {
        if (!fullscreen || bufferWidth != width || bufferHeight != height || pixelWidth != int(width) ||
            pixelHeight != int(height)) {
            frames = 0;
            return false;
        }
        if (!frames)
            since = ms;
        ++frames;
        return frames >= 3 && ms - since >= 120;
    }
};
} // namespace ik::gpu
