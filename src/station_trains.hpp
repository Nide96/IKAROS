#pragma once
#include "rail.hpp"
#include <string_view>

// Included after QuayVertex. Old IKH station models contain a few coarse
// trains bonded to the architecture. Retire only those exact coach faces,
// before any rendering, collision, picking or indirect lighting is prepared.
namespace ik::rail {
inline bool oldCoach(const QuayVertex *v, Site site) {
    // Five materials in paris_quais.bed. Structural steel and glazing use
    // this palette too, hence the independent track and coach bounds below.
    const auto &c = *v;
    const auto rgb = unsigned(c.rgb[0]) << 16 | unsigned(c.rgb[1]) << 8 | c.rgb[2];
    if (!((c.id == 43 && (rgb == 0xb9bfbf || rgb == 0x727e85 || rgb == 0x8f2a4c)) ||
          (c.id == 34 && c.params == 5 && rgb == 0x3d5f6f) || (c.id == 4 && rgb == 0x606b7b)))
        return false;
    for (const auto &s : parked()) {
        if (s.site != site)
            continue;
        const V side = glm::cross(up, s.direction);
        int coach = -1;
        for (int j = 0; j < 3; ++j) {
            V d = V(v[j].p) - s.origin;
            if (d.y < .21 || d.y > 3.57 || std::abs(glm::dot(side, d)) > 1.47)
                break;
            double along = glm::dot(d, s.direction);
            if (!j)
                coach = int(std::floor((along + .06) / 21.));
            if (coach < 0 || coach >= s.count || along < 21. * coach - .06 || along > 21. * coach + 20.44)
                break;
            if (j == 2)
                return true;
        }
    }
    return false;
}

// tools/rail_canopies.py already clears the disconnected mansard from
// est.ikh. A later roof overlay restores another 19 faces in block 13520.
// Keep its eight adjoining building faces. No extra reads at startup.
inline bool detachedRoof(const QuayVertex *triangle) {
    for (unsigned j = 0; j < 3; ++j) {
        const auto &v = triangle[j];
        if ((v.id != 10 && v.id != 16) || v.rgb[0] != 122 || v.rgb[1] != 131 || v.rgb[2] != 138 ||
            (abs(v.p.y - 27.50413f) > .001f && abs(v.p.y - 29.52013f) > .001f))
            return false;
    }
    return true;
}

inline void trimStation(std::vector<QuayVertex> &mesh, std::string_view overlay, unsigned block) {
    constexpr std::string_view stations[]{"nord.ikh", "est.ikh", "lazare.ikh", "montpar.ikh", "auster.ikh"};
    auto it = std::find(std::begin(stations), std::end(stations), overlay);
    if (it == std::end(stations))
        return;
    auto site = Site(it - std::begin(stations));
    const bool remnant = site == Site::Est && block == 13520 && mesh.size() == 27 * 3;
    size_t kept = 0;
    for (size_t j = 0; j < mesh.size(); j += 3) {
        if (oldCoach(mesh.data() + j, site) || (remnant && detachedRoof(mesh.data() + j)))
            continue;
        if (kept != j)
            std::copy_n(mesh.data() + j, 3, mesh.data() + kept);
        kept += 3;
    }
    mesh.resize(kept);
}
} // namespace ik::rail
