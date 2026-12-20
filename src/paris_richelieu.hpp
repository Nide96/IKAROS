#pragma once

// Included by metro.hpp after QuayVertex and Bounds.
namespace ik::Richelieu {
// The IKS3 archive still contains a small, solid building inside the north
// pavilion of the Louvre. Its two transverse walls cut through the vault.
// Limit the repair to those walls, before both collision and rendering.
inline constexpr Bounds pavilion{{3411.6f, 2.4f, -565.9f}, {3430.4f, 47.96f, -547.0f}};

inline void trim(std::vector<QuayVertex> &vertices) {
    constexpr float soffit = 16.56f; // Arch crown at 16.34 m in paris_louvre.py.
    for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
        auto *face = vertices.data() + i;
        if (face->id != 15 || std::abs(face->n[2]) < 110)
            continue;
        Bounds wall;
        for (int j = 0; j < 3; ++j)
            wall.add(face[j].p);
        if (wall.lo.y >= soffit || wall.hi.y < 47.f || glm::any(glm::lessThan(wall.lo, pavilion.lo)) ||
            glm::any(glm::greaterThan(wall.hi, pavilion.hi)))
            continue;
        for (int j = 0; j < 3; ++j)
            face[j].p.y = std::max(soffit, face[j].p.y);
    }
}
} // namespace ik::Richelieu
