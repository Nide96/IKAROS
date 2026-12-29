#pragma once
#include <span>

// West steps of Notre-Dame. Keep the two survey tiles continuous at
// z=384. The paved apron drains gently towards the cathedral, from
// roughly 9.0 m at the west end to just below the stone thresholds.
// This is the common source of render vertices and landing triangles.
namespace ik::parvis_notre_dame {
inline void fit(unsigned block, std::span<QuayVertex> vertices) {
    if (!((block == 2225 && vertices.size() == 712 * 3) || (block == 2289 && vertices.size() == 2738 * 3)))
        return;
    constexpr float alongX = .8905166f, alongZ = .45495075f;
    constexpr float grade = .01315f;
    const F normal = glm::normalize(F(grade * alongX, 1.f, grade * alongZ));
    for (auto &v : vertices) {
        if (v.id != 5 || v.p.x <= 4224.f || v.p.x >= 4352.f || v.p.y < 7.f || v.p.y > 9.7f)
            continue;
        const float dx = v.p.x - 4340.3076f, dz = v.p.z - 433.8851f;
        const float across = dz * alongX - dx * alongZ;
        const float back = -dx * alongX - dz * alongZ;
        // Leave the carriageway, the bank and the crypt approach at
        // their original grade. The portal masonry is a separate mesh.
        if (back < 0.f || back >= 96.f || across <= -24.f || across >= 32.f)
            continue;
        const float verge = std::lerp(-21.7f, -16.9f, glm::smoothstep(39.f, 63.f, back));
        const float weight = glm::smoothstep(-24.f, verge, across) *
                             (1.f - glm::smoothstep(22.5f, 32.f, across)) *
                             (1.f - glm::smoothstep(82.f, 96.f, back));
        v.p.y = std::lerp(v.p.y, 7.937f + grade * back, weight);
        const F old(v.n[0], v.n[1], v.n[2]);
        const F n = 127.f * glm::normalize(glm::mix(old, normal * 127.f, weight));
        for (int j = 0; j < 3; ++j)
            v.n[j] = int8_t(std::round(n[j]));
    }
}
} // namespace ik::parvis_notre_dame
