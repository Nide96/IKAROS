#pragma once
#include "perth.hpp"
#include "quais_neuf_mur.hpp"

// IKS3 picks an orthophoto (5) or masonry (20) for each terrain triangle.
// Near the quays that cuts bright teeth into retaining walls. On the drawing
// copy only, feather the two finishes at vertices on the shoulders of the bank.
// No extra texture, topology, collision change or per-frame CPU pass.
namespace ik::quais_terrain {
// Outer waterline Z envelopes in metres, sampled from the IKS3 submerged
// edges at 256 m X intervals. Include both arms around the Paris islands.
inline constexpr F2 channel[] = {
    {2458, 2727}, {2088, 2350}, {1677, 2004}, {1284, 1569}, {889, 1191}, {609, 913},
    {329, 643},   {47, 375},    {-259, -49},  {-567, -348}, {-710, -571}, {-784, -666},
    {-789, -677}, {-796, -682}, {-800, -681}, {-800, -691}, {-823, -693}, {-734, -573},
    {-605, -471}, {-476, -325}, {-350, -210}, {-263, -123}, {-202, -12}, {-134, 257},
    {-27, 414},   {81, 570},    {246, 682},   {400, 813},   {543, 985},   {1022, 1274},
    {1320, 1563}, {1607, 1846}, {1898, 2163}};

inline float mask(F p) {
    const float s = (p.x + 2048.f) / 256.f;
    if (s < 0.f || s > 32.f || p.y < .45f || p.y > 12.f)
        return 0.f;
    const int i = std::min(int(s), 31);
    const F2 span = glm::mix(channel[i], channel[i + 1], s - float(i));
    const float outside = std::max(span.x - p.z, p.z - span.y);
    return (1.f - glm::smoothstep(50.f, 82.f, outside)) * (1.f - glm::smoothstep(10.f, 12.f, p.y));
}

inline void dress(const District &b, std::span<QuayVertex> vertices) {
    if (b.layer || b.lo.y > 12.f || b.hi.y < .45f || b.hi.z < -905.f || b.lo.z > 2809.f)
        return;
    dressNeufWall(b, vertices);
    // The survey stores slope-dependent normals separately on the two
    // materials. Extend the stone across the curved shoulder, leaving flat
    // pavement, road markings and the 201..209 Champs-Elysees tags intact.
    for (auto &v : vertices) {
        if (v.id != 5 || v.params || v.n[1] >= 126)
            continue;
        const float amount = mask(v.p) * (1.f - glm::smoothstep(110.f, 126.f, float(v.n[1])));
        v.params = uint8_t(192.f * amount + .5f);
    }
}

// The two tower-side lamp bases follow the surveyed bank *under* the
// bridge. Seat them inside its raised footways only on the drawing copy.
// Never move the IKL1 bulbs, their festive fittings or collision geometry.
inline bool seatIenaLamps(unsigned block, std::span<QuayVertex> vertices) {
    if (block != 46110 || vertices.size() != 720 ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) != 0x44ed8218u)
        return false;
    // The block packs five lamps by part. Only two have any vertices
    // below y=7. Both stand at s=146.6..146.9, pavement y=9.583.
    for (auto &v : vertices)
        if (v.p.y < 7.f) {
            float height = v.p.y - (v.p.x > 210.f ? 4.901f : 3.363f);
            v.p.y = height < .1f ? 9.54f : (height < .3f ? 9.56f : 10.10f);
        }
    return true;
}
// The stock four-sided IKL1 lanterns have no texture coordinates. Fit a
// separate unit square on each glass pane of the drawing copy. The bronze
// posts, bespoke bridge lamps (14), pivots and contact boxes stay intact.
inline void dressLamps(unsigned block, std::span<QuayVertex> vertices) {
    if (block == 46110)
        seatIenaLamps(block, vertices);
    for (size_t j = 0; j + 2 < vertices.size(); j += 3) {
        const auto &v = vertices[j];
        if (v.id != 7 || v.params)
            continue;
        const int u = v.n[0] ? 2 : 0, t = v.n[1] ? 2 : 1;
        const F lo = glm::min(v.p, glm::min(vertices[j + 1].p, vertices[j + 2].p));
        const F hi = glm::max(v.p, glm::max(vertices[j + 1].p, vertices[j + 2].p));
        if (std::abs(hi[u] - lo[u] - .395f) > .002f ||
            std::abs(hi[t] - lo[t] - (t == 1 ? .48f : .395f)) > .002f)
            continue;
        for (auto &q : vertices.subspan(j, 3)) {
            q.params = 234;
            q.uv[0] = q.p[u] == hi[u] ? 0x3c00 : 0; // Half float 1 or 0
            q.uv[1] = q.p[t] == hi[t] ? 0x3c00 : 0;
        }
    }
}
} // namespace ik::quais_terrain
