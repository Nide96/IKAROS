#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <zlib.h>

namespace ik::paris_streets {
// IKR1 samples signed distance to the kerb at the centres of metre cells.
// The IGN road centre lines also include the two covered walkways. Resolve
// just their junctions here, before uploading the tile to either renderer.
inline void junctions(int column, int row, uint8_t *tile) {
    // Tuileries exit. The old kerb follows the wall centreline for a few
    // metres. Ease the pavement around the toe. Restrict changes to the
    // signed road distance in this survey, preserving the lane axes, paint
    // confidence, traffic paths and the quay above it.
    if (column == 22 && row == 15 && crc32(0, tile, 256 * 256 * 4) == 0x163714c5u) {
        for (int x = 3686; x <= 3695; ++x) {
            const float dx = x + .5f - 3690.8f;
            const float shift = std::max(0.f, .48f - .021f * dx * dx);
            for (int z = -192; z <= -182; ++z) {
                if (std::abs(z + .5f + 187.5f - .56f * (x + .5f - 3690.f)) > 2.4f)
                    continue;
                auto &r = tile[4 * ((z + 256) * 256 + x - 3584)];
                const float edge = (float(r) - 64.f) / 16.f;
                const float falloff = std::clamp(1.7f - std::abs(edge - .28f), 0.f, 1.f);
                if (r >= 44)
                    r = uint8_t(std::max(44, int(r) - int(std::lround(16.f * shift * falloff))));
            }
        }
        return;
    }
    if (column < 24 || column > 25 || (row != 12 && row != 13))
        return;
    auto strip = [&](int x0, int z0, int x1, int z1, auto distance) {
        const int west = (column - 8) * 256, north = (row - 16) * 256;
        for (int z = std::max(north, z0); z < std::min(north + 256, z1); ++z)
            for (int x = std::max(west, x0); x < std::min(west + 256, x1); ++x) {
                auto *p = tile + 4 * (256 * (z - north) + x - west);
                const float edge = distance(x + .5f, z + .5f);
                if (edge > 8.f)
                    continue;
                // Keep the entire sidewalk band on the approaches, without
                // introducing false wall/tree shadows in the GB channels.
                const int code = std::clamp(int(64 + edge * 16), 44, 255);
                p[0] = uint8_t(code);
                p[1] = p[2] = 128;
                p[3] = 0;
            }
    };
    if (row == 12) {
        // Dussoubs to the tiled entrance of Grand-Cerf.
        strip(4305, -872, 4315, -860, [](float x, float z) {
            float u = x - 4305.3f, v = z + 867.5f;
            return std::abs(v - .2874f * u) < 3.65f ? -1.f : 10.f;
        });
        // Keep the five metre service lane on Saint-Denis, including
        // the change of heading between the staggered gallery portals.
        strip(4420, -839, 4440, -820, [](float x, float z) {
            const float u = x - 4430.2f, v = z + 831.6f;
            const float t = std::clamp(v, 0.f, 5.f);
            const float centre = -.10f * t - .155f * std::min(v, 0.f) - .1254f * std::max(v - 5.f, 0.f);
            const float side = u - centre;
            if (std::abs(v - .2874f * u) > 3.9f && std::abs(v - 5.f - .175f * (u + .5f)) > 3.9f)
                return 10.f;
            return 2.5f - .992f * std::abs(side);
        });
        // Rue de Palestro. The tiled floor of Bourg-l'Abbé stops at
        // (4483.2, -815.8). Preserve the narrow street beyond the kerb.
        strip(4480, -821, 4494, -807, [](float x, float z) {
            const float u = x - 4489.8f, v = z + 813.5f;
            if (std::abs(v - .302f * u) > 3.8f)
                return 10.f;
            return 1.8f - std::abs(.935f * u + .354f * v);
        });
    } else {
        // Sébastopol. Reconstruct the envelope of the main carriageway and
        // the parallel western lane, omitting the now pedestrian cross street.
        strip(4409, -546, 4439, -527, [](float x, float z) {
            const float u = x - 4424.6f, v = z + 535.3f;
            if (std::abs(v - .36f * u) > 5.2f)
                return 10.f;
            const float main = .934f * u + .358f * v;
            const float west = .938f * (u + 5.8f) + .347f * (v + 2.1f);
            return std::max(4.5f - std::abs(main), 2.5f - std::abs(west));
        });
    }
}
} // namespace ik::paris_streets
