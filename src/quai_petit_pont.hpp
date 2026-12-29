#pragma once
#include <algorithm>
#include <array>
#include <span>

// Included after QuayVertex, before Metro. The ramp passes from cut stone
// (ID 20) to terrain (ID 5) and back. Its two surfaces already have matching
// positions, but the survey smoothed the lighting normals per material.
namespace ik::quai_petit_pont {
inline bool fit(unsigned block, std::span<QuayVertex> vertices) {
    if ((block != 2288 && block != 2289) ||
        vertices.size() != (block == 2288 ? 3379u : 2738u) * 3u ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) !=
            (block == 2288 ? 0x3f2a2d6au : 0x0113596du))
        return false;

    // The survey sampled the coping, deck and riverbed as one height field.
    // Rectify the rim in the local bank frame. Retain 7% of the cross-section
    // spread to keep the narrowest triangles open. Both tiles share x = 4224.
    const auto sat = [](float t) { return std::clamp(t, 0.f, 1.f); };
    for (size_t j = 0; j < vertices.size(); j += 3) {
        const bool wall = vertices[j].p.y < 0.f || vertices[j+1].p.y < 0.f || vertices[j+2].p.y < 0.f;
        auto triangle = vertices.subspan(j, 3);
        bool paved = !wall;
        for (auto &v : triangle) {
            const float x = v.p.x;
            const float r = v.p.z - 428.156f - .714f * (x - 4210.f);
            const float w = sat((x - 4205.f) * .4f) * sat((4277.f - x) * .25f);
            if (w == 0.f || r < -4.3f || r > 2.1f) {
                paved = false;
                continue;
            }
            const float deck = w * sat((r + 4.3f) / 1.9f) * sat((.84f - r) * 10.f);
            const float shift = deck * sat((r + 1.65f) / .77f) * (.1f - r) * .93f;
            if (v.p.y > 0.f) {
                if (x != 4224.f)
                    v.p.x -= .655f * shift;
                v.p.z += shift + .714f * (v.p.x - x);
            }

            // The ramp joins a gently drained walk. Never move the riverbed.
            const float ramp = 4210.7f - v.p.x - .3f * (r + shift);
            const float grade = 3.04f + .0015f * (v.p.x - 4210.f) - .022f * (r + shift);
            if (v.p.y > 0.f)
                v.p.y += deck * (grade + .41f * std::max(ramp, 0.f) - v.p.y);

            // Material cuts straddle the lip. Separate the normals by the
            // actual adjoining face, not by the material of its three vertices.
            const float t = wall ? w : deck;
            if (t <= 0.f) {
                paved = false;
                continue;
            }
            const float slope = .41f * sat(ramp + .5f);
            const float dz = .022f + .3f * slope;
            const F target = wall ? F(-.714f, .14f, 1.f) : F(slope - .0015f - .714f * dz, 1.f, dz);
            const F old(v.n[0], v.n[1], v.n[2]);
            const F n = glm::normalize(glm::mix(old, 127.f * glm::normalize(target), t));
            for (int k = 0; k < 3; ++k)
                v.n[k] = int8_t(std::lround(127.f * n[k]));
            paved = paved && v.n[1] >= 114 && (v.id == 5 || v.id == 20) && !v.params;
        }
        // Keep one flat material and one paving flag per triangle.
        if (paved)
            for (auto &v : triangle) {
                v.id = 5;
                v.params = 210;
            }
    }
    if (block == 2289)
        return true;

    // One elevation per metre-grid point, verified on this block. Only weld
    // the two material normals. Preserve the hard lip of the lower walkway,
    // the flat promenade and off-grid cuts in this pass.
    struct Joint {
        F stone{0.f}, slope{0.f};
    };
    std::array<Joint, 28 * 18> joints{};
    auto key = [](const QuayVertex &v) {
        const float x = v.p.x - 4196.f, z = v.p.z - 416.f;
        if (v.params || x < 0.f || x > 27.f || z < 0.f || z > 17.f || v.p.y < 3.45f ||
            x != int(x) || z != int(z) || (v.id != 20 && v.id != 5))
            return -1;
        return int(x) + 28 * int(z);
    };
    for (const auto &v : vertices) {
        int i = key(v);
        if (i < 0)
            continue;
        auto &slot = joints[i];
        (v.id == 20 ? slot.stone : slot.slope) = F(v.n[0], v.n[1], v.n[2]);
    }
    for (auto &v : vertices) {
        int i = key(v);
        if (i < 0)
            continue;
        const auto &j = joints[i];
        // Both signed-byte directions must exist and differ by less than 36 degrees.
        if (j.stone.y < 40.f || j.slope.y > 110.f || j.slope.z < 45.f ||
            glm::dot(j.stone, j.slope) < 13000.f)
            continue;
        // Equal contributions avoid bias from the triangulation density.
        F n = glm::normalize(j.stone + j.slope);
        for (int k = 0; k < 3; ++k)
            v.n[k] = int8_t(std::lround(127.f * n[k]));
    }
    return true;
}
} // namespace ik::quai_petit_pont
