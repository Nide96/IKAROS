#pragma once
#include "tuileries_trial.hpp"

namespace ik::cathedrale {
// The tunnel and its flying start are identical to the short trial. After
// the Louvre ramp, round the tip of the island to enter the southern arm.
inline constexpr auto nodes = [] {
    constexpr std::array river{
        // Louvre exit and right turn onto the river
        V(3711, 4.5, -173),
        V(3717, 4.8, -168),
        V(3721, 5, -161),
        V(3723, 5, -153),
        V(3722, 4.9, -144),
        V(3719, 4.6, -136),
        V(3714, 4.3, -129),
        V(3707, 4, -124),
        V(3698, 3.7, -121),
        V(3680, 3.2, -118),
        // Round the Square du Vert-Galant
        V(3635, 2.8, -112),
        V(3617, 2.6, -108),
        V(3607, 2.6, -104),
        V(3598, 2.6, -98),
        V(3592, 2.6, -90),
        V(3589, 2.6, -80),
        V(3589, 2.6, -69),
        V(3593, 2.6, -59),
        V(3600, 2.6, -50),
        V(3622, 2.6, -33),
        // Align with the masonry arch at Pont Neuf
        V(3665, 2.6, 6),
        V(3718, 2.6, 60),
        V(3739, 2.6, 75),
        V(3759, 2.6, 90),
        V(3780, 2.6, 110),
        // Quai des Orfèvres
        V(3810, 2.6, 148),
        V(3867, 2.6, 218),
        V(3890, 2.6, 244),
        V(3920, 2.6, 271),
        V(3950, 2.6, 297),
        V(3981, 2.6, 321),
        // Central span of Pont Saint-Michel
        V(4010, 2.6, 341.5),
        V(4036, 2.6, 359),
        V(4063, 2.6, 371),
        V(4110, 2.6, 392),
        V(4158, 2.6, 420),
        // Petit-Pont, then climb above the embankment towards the west front
        V(4181, 2.6, 430),
        V(4195, 3.2, 436),
        V(4203, 5.9, 439),
        V(4212, 9.3, 440),
        V(4220, 12.9, 439),
        V(4229, 16.3, 436),
        V(4238, 18.3, 432),
        V(4247, 19.5, 427),
        V(4256, 20, 422),
        V(4265, 20.3, 419),
        V(4275, 20.5, 419),
        V(4284, 21, 421),
    };
    constexpr auto &tunnel = tuileries_trial::nodes;
    std::array<V, tunnel.size() + river.size()> path{};
    std::copy(tunnel.begin(), tunnel.end(), path.begin());
    std::copy(river.begin(), river.end(), path.begin() + tunnel.size());
    return path;
}();
inline constexpr std::array marks{0, 3, 43, 83, 103, 112, 122, 129, 133, 138, 143, 154};
inline constexpr std::array timing{0, 3, 7, 11};
static_assert(std::size_t(marks.back() + 1) == nodes.size());
inline const char *name(int i) {
    constexpr std::array fr{"Fresques", "Tunnel", "Galerie", "Méandre", "Louvre", "La Seine",
                            "Vert-Galant", "Pont Neuf", "Orfèvres", "Saint-Michel", "Petit-Pont", "Notre-Dame"};
    constexpr std::array en{"Murals", "Tunnel", "Gallery", "Bend", "Louvre", "Seine",
                            "Vert-Galant", "Pont Neuf", "Orfèvres", "Saint-Michel", "Petit-Pont", "Notre-Dame"};
    return tr(fr.at(i), en.at(i));
}
inline V mark(int i) { return nodes[marks.at(i)]; }
inline V normal(int i) {
    const int n = marks.at(i);
    return glm::normalize(tuileries_trial::flat(nodes[std::min(n + 1, marks.back())] - nodes[std::max(n - 1, 0)]));
}
inline const auto distance = tuileries_trial::lengths(nodes);
inline double station(int i) { return distance[marks.at(i)]; }
inline V point(double s) { return tuileries_trial::sample(s, nodes, distance); }
inline auto project(V p) { return tuileries_trial::projectOn(p, nodes, distance); }
inline V guidance(V p, int i) {
    const double s = project(p).station;
    double look = s > station(4) && s < station(6) + 35. ? 12. : 24.;
    return s + look < station(i) ? point(s + look) : mark(i);
}
} // namespace ik::cathedrale
