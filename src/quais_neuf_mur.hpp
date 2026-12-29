#pragma once
#include "perth.hpp"
#include <map>
#include <span>

namespace ik::quais_terrain {
// South entrance to the Pont Neuf towpath. The cut in traversees.ikh
// crosses the wall at a transverse offset of 3.04 m. It left flat normals
// on either side, with the wall split between terrain, quay and arch.
// Repair only the render copy of that survey. Keep the towpath and arch.
inline bool dressNeufWall(const District &b, std::span<QuayVertex> vertices) {
    if (b.overlayArea != 134 || b.layer || b.count != 9415 || vertices.size() != 9415 * 3 ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) != 0xcda3946au)
        return false;

    // Half-open triangle ranges in block 2093. The lower edge follows the
    // 2.32 m kerb. Stop where the bank rolls away into the upper pavement.
    constexpr std::pair<unsigned, unsigned> wall[] = {
        {215, 216},   {571, 572},   {809, 810},   {811, 812},   {6929, 6937}, {6968, 6976},
        {7017, 7027}, {7077, 7099}, {7150, 7159}, {7202, 7209}, {7264, 7275}, {7311, 7319},
        {7371, 7384}, {7436, 7449}, {7498, 7514}, {7561, 7571}, {7614, 7615}, {8523, 8524},
        {8533, 8535}, {8671, 8672}, {8673, 8698}, {8699, 8701}, {8725, 8726}, {8740, 8744},
        {8851, 8852}};
    // Coincident corners share a direction independent of their old finish.
    // Weight by corner angle so long, narrow cuts do not bias the join.
    std::map<std::array<float, 3>, F> normals;
    for (auto [first, end] : wall)
        for (unsigned i = first; i < end; ++i) {
            auto *face = vertices.data() + 3 * i;
            F n(face->n[0], face->n[1], face->n[2]);
            for (unsigned j = 0; j < 3; ++j) {
                F p = face[j].p, a = face[(j + 1) % 3].p - p, c = face[(j + 2) % 3].p - p;
                float angle = std::atan2(glm::length(glm::cross(a, c)), glm::dot(a, c));
                normals.try_emplace({p.x, p.y, p.z}, F(0)).first->second += n * angle;
            }
        }
    for (auto [first, end] : wall)
        for (auto &v : vertices.subspan(3 * first, 3 * (end - first))) {
            F n = glm::normalize(normals.at({v.p.x, v.p.y, v.p.z}));
            // Stay in the XY limestone projection throughout the battered
            // face, including the bevel where the original slope crossed
            // the material's horizontal and dominant-axis thresholds.
            float ratio = std::clamp(n.x / n.z, -.87f, 0.f);
            float y = std::min(n.y, .62f);
            float z = std::sqrt((1.f - y * y) / (1.f + ratio * ratio));
            F direction(ratio * z, y, z);
            for (unsigned j = 0; j < 3; ++j)
                v.n[j] = int8_t(std::lround(127.f * direction[j]));
            v.id = 20;
            v.params = 233; // Smooth the oblique road light on this wall only.
            v.rgb[0] = 175;
            v.rgb[1] = 170;
            v.rgb[2] = 155;
        }
    return true;
}
} // namespace ik::quais_terrain
