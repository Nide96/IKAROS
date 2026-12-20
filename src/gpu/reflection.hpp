#pragma once
#include "perth.hpp"

namespace ik::gpu {
// Paris is triangulated on a continuous 128 m grid. A complete tile whose
// vertices are all above the river is dry. Unknown, incomplete or submerged
// tiles must always be treated as potential water, including at the map edge.
class Shoreline {
    std::array<bool, 64 * 64> dry{};
    static int index(int x, int z) {
        return x >= -16 && x < 48 && z >= -32 && z < 32 ? (z + 32) * 64 + x + 16 : -1;
    }

  public:
    explicit Shoreline(const Metro &metro) {
        if (!metro.paris)
            return;
        for (const auto &b : metro.blocks) {
            if (b.layer || b.lo.y <= .01f || b.hi.x - b.lo.x != 128 || b.hi.z - b.lo.z != 128)
                continue;
            int x = int(b.lo.x / 128), z = int(b.lo.z / 128), i = index(x, z);
            if (i >= 0 && b.lo.x == x * 128 && b.lo.z == z * 128)
                dry[i] = true;
        }
    }
    float distance(F eye) const {
        const int x = int(floor(eye.x / 128)), z = int(floor(eye.z / 128));
        if (index(x, z) < 0 || !dry[index(x, z)])
            return 0.f;
        F2 pos(eye.x, eye.z);
        float nearest = 512.f * 512.f;
        for (int j = z - 4; j <= z + 4; ++j)
            for (int i = x - 4; i <= x + 4; ++i) {
                int k = index(i, j);
                if (k >= 0 && dry[k])
                    continue;
                F2 lo(i * 128, j * 128);
                F2 d = pos - glm::clamp(pos, lo, lo + 128.f);
                nearest = min(nearest, glm::dot(d, d));
            }
        return max(0.f, sqrtf(nearest) - 1.f);
    }
};

struct ReflectionBand {
    int start, end;
    static constexpr unsigned levels = 4;

    // At a given row the Y component of a view ray is linear in screen X.
    // Keep every ray that could hit the river beyond the nearest possible
    // shore. Include both edges for banked flight and pad for the maximum
    // refraction in river.frag, bilinear filtering and MSAA sample offsets.
    static ReflectionBand visible(const M &rays, float altitude, float distance, int height) {
        const float slope = rays[1].y, extent = abs(rays[0].y);
        if (altitude <= 0 || abs(slope) < 1.e-5f)
            return {0, height};
        float longest = 0;
        for (float x : {-1.f, 1.f})
            for (float y : {-1.f, 1.f})
                longest = max(longest, glm::length(F(rays * glm::vec4(x, y, 0, 1))));
        const float limit = distance > 0 ? min(longest, altitude * longest / distance) : longest;
        const float low = (-limit - extent - rays[3].y) / slope;
        const float high = (extent - rays[3].y) / slope;
        // The distorted lookup is bounded to 3.1% of the image. Include
        // bilinear taps and the blit footprint of the coarsest mirror mip.
        int pad = int(ceilf(.031f * height)) + (1 << levels) + 2;
        auto row = [height](float ndc) { return int(clamp(.5f - .5f * ndc, 0.f, 1.f) * height); };
        return {max(0, row(max(low, high)) - pad), min(height, row(min(low, high)) + pad)};
    }
    M frustum(const M &vp, int height) const {
        // Clip the CPU visibility test to the same rows, without changing
        // the GPU projection or the sampling coordinates of the water.
        M clip(1);
        clip[1][1] = float(height) / (end - start);
        clip[3][1] = float(start + end - height) / (end - start);
        return clip * vp;
    }
};
} // namespace ik::gpu
