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

// The roof overlay preserves eleven faces from the former Saint-Lazare
// building over the open tracks. The current glazed sheds use other materials.
// Match all corners so adjacent roofs in these two mixed blocks survive.
inline bool detachedLazareRoof(const QuayVertex *triangle) {
    for (unsigned j = 0; j < 3; ++j) {
        const auto &v = triangle[j];
        if ((v.id != 10 && v.id != 16) || v.rgb[0] != 122 || v.rgb[1] != 121 || v.rgb[2] != 118 ||
            v.p.x < 2520.f || v.p.x > 2612.f || v.p.z < -2406.f || v.p.z > -2315.f ||
            (abs(v.p.y - 23.817f) > .001f && abs(v.p.y - 26.499f) > .001f))
            return false;
    }
    return true;
}

// Adjust the existing concrete, sides and warning strips together. The
// oblique Saint-Lazare tracks are spaced along the front of the hall.
struct PlatformGrid {
    V origin, across;
    double spacing, halfWidth, extension;
    explicit PlatformGrid(const yards::Yard &yard) {
        const auto track = yard.line(0, 1, Stock::Express, 1, 0.);
        across = glm::cross(track.direction, up);
        const bool fan = yard.site == Site::Lazare;
        const double projection = fan ? .91825 / std::hypot(.396, .91825) : 1.;
        spacing = yard.spacing * projection;
        halfWidth = fan ? 2. : .146 * spacing;
        const double offset = fan ? 4.63 * projection : .315 * spacing;
        origin = track.origin - across * offset;
        extension = offset - halfWidth - yards::edge;
    }

    void adjust(QuayVertex &v, Site site) const {
        const auto rgb = unsigned(v.rgb[0]) << 16 | unsigned(v.rgb[1]) << 8 | v.rgb[2];
        const double y = v.p.y - origin.y;
        const bool strip = v.id == 0 && rgb == 0xe4dabf && abs(y - .607) < .002;
        const bool wall = v.id == 21 && rgb == 0xb7a68b && (abs(y + .34) < .002 || abs(y - .59) < .002);
        const bool top = v.id == 4 && rgb == 0xaeaaa0 && abs(y - .59) < .002;
        if (strip || wall || top) {
            const double x = std::remainder(glm::dot(V(v.p) - origin, across), spacing);
            const double inset = halfWidth - abs(x);
            if (strip ? abs(abs(inset - .32) - .085) < .002 : abs(inset) < .002)
                v.p += F(across * std::copysign(extension, x));
        }
        // The two rows of viaduct columns in paris_auster.auster have a
        // different pitch from the tracks. Centre their posts and braces
        // on the islands so even an empty track remains unobstructed.
        if (site == Site::Austerlitz && v.id == 43 && rgb == 0x335974 && v.p.y < 16.f) {
            const V delta = V(v.p) - origin;
            const double along = glm::dot(delta, glm::cross(up, across));
            if (std::min(abs(along - 71.66), abs(along - 81.25)) > .41)
                return;
            const double z = glm::dot(delta, across);
            const int i = int(std::round((z - 6.19) / 13.39));
            if (i >= 0 && i < 3 && abs(z - (6.19 + i * 13.39)) < 4.81)
                v.p += F(across * (i * spacing - (6.19 + i * 13.39)));
        }
    }
};

inline constexpr std::string_view stations[]{"nord.ikh", "est.ikh", "lazare.ikh", "montpar.ikh", "auster.ikh"};
static_assert(std::size(stations) == yards::all.size());

// Cover the new edges and moved supports when culling and loading contacts.
inline void expandStationBounds(Bounds &box, std::string_view overlay) {
    if (std::find(std::begin(stations), std::end(stations), overlay) == std::end(stations))
        return;
    const float pad = overlay == "auster.ikh" ? 6.2f : .85f;
    box.lo -= F(pad, 0, pad);
    box.hi += F(pad, 0, pad);
}

inline void trimStation(std::vector<QuayVertex> &mesh, std::string_view overlay, unsigned block) {
    // Lowering the base of the Pont-Cardinet canopy exposed seven reversed
    // LiDAR roof triangles. Keep the concrete soffit below them facing down.
    if (overlay == "porches.ikh" && (block == 16761 || block == 16762)) {
        const size_t first = block == 16761 ? 1492 : 1104;
        const size_t end = first + (block == 16761 ? 6 : 1);
        for (size_t j = first; j < end && j < mesh.size() / 3; ++j) {
            auto *v = mesh.data() + 3 * j;
            if (!std::all_of(v, v + 3, [](const QuayVertex &p) {
                    return p.id == 10 && (p.params & 128) && p.n[1] < -125 &&
                           p.p.y > 15.f && p.p.y < 15.26f;
                }))
                continue;
            std::swap(v[1], v[2]);
            for (int k = 0; k < 3; ++k)
                for (int axis = 0; axis < 3; ++axis)
                    v[k].n[axis] = -v[k].n[axis];
        }
        return;
    }
    auto it = std::find(std::begin(stations), std::end(stations), overlay);
    if (it == std::end(stations))
        return;
    auto site = Site(it - std::begin(stations));
    const bool remnant = site == Site::Est && block == 13520 && mesh.size() == 27 * 3;
    const bool lazareRoof = site == Site::Lazare &&
                            ((block == 14754 && mesh.size() == 12 * 3) ||
                             (block == 14804 && mesh.size() == 663 * 3));
    const PlatformGrid grid(yards::all[size_t(site)]);
    size_t kept = 0;
    for (size_t j = 0; j < mesh.size(); j += 3) {
        // Relocate the two buffer stops now facing the open line.
        const auto &v = mesh[j];
        if (site == Site::Montparnasse && v.id == 43 && v.rgb[0] == 64 && v.rgb[1] == 81 && v.rgb[2] == 87) {
            const auto buffer = [&](const Service &s) {
                for (int k = 0; k < 3; ++k) {
                    const V d = V(mesh[j + k].p) - s.point(s.junction() - .635);
                    if (abs(glm::dot(d, s.direction)) > .28 || abs(glm::dot(d, grid.across)) > 1.22 ||
                        d.y < -.23 || d.y > .82)
                        return false;
                }
                return true;
            };
            if (buffer(services()[8]) || buffer(services()[9]))
                continue;
        }
        if (oldCoach(mesh.data() + j, site) || (remnant && detachedRoof(mesh.data() + j)) ||
            (lazareRoof && detachedLazareRoof(mesh.data() + j)))
            continue;
        for (size_t k = j; k < j + 3; ++k)
            grid.adjust(mesh[k], site);
        if (kept != j)
            std::copy_n(mesh.data() + j, 3, mesh.data() + kept);
        kept += 3;
    }
    mesh.resize(kept);
}
} // namespace ik::rail
