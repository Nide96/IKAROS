#pragma once
#include "i18n.hpp"
#include "perth.hpp"

// One-way Sport circuit. The markers sit on the outbound centreline of
// the Boulevards tour. Travel distance includes the two stair landings,
// the change in height over the road and the elbow on rue du Faubourg.
namespace ik::verrieres {
inline constexpr std::array nodes{
    V(3797.01, 11.98, -1473.41), // Panoramas
    V(3801.14, 12.15, -1498.36), V(3820.53, 12.85, -1596.86),
    V(3821.50, 13.16, -1601.77), // boulevard Montmartre
    V(3823.07, 14.70, -1609.10), V(3825.05, 14.95, -1618.40),
    V(3827.27, 14.66, -1628.79), V(3828.79, 12.97, -1635.93), // Jouffroy
    V(3830.22, 12.45, -1641.24), V(3851.94, 12.05, -1721.68), // left at the hotel
    V(3848.67, 11.81, -1722.39), V(3846.91, 11.18, -1722.77), // over the handrail
    V(3845.15, 10.48, -1723.15), V(3841.86, 10.27, -1723.86), // right towards the second nave
    V(3847.97, 9.75, -1749.03),  V(3850.47, 9.74, -1759.32),
    V(3852.00, 10.20, -1765.64),                              // rue de la Grange-Batelière
    V(3853.07, 11.18, -1771.34), V(3854.15, 10.07, -1777.05), // Verdeau
    V(3855.10, 9.11, -1783.88),  V(3863.83, 8.28, -1846.86),  // elbow
    V(3871.52, 8.12, -1852.49),                               // rue du Faubourg-Montmartre
};
inline constexpr std::array marks{0, 3, 7, 11, 16, 18, 20, 21};
inline constexpr std::array timing{0, 2, 5, 7};
inline constexpr std::array names{"Panoramas", "Boulevard Montmartre", "Jouffroy",
                                  "Escalier",  "Grange-Batelière",     "Verdeau",
                                  "Coude",     "Faubourg-Montmartre"};
inline const char *name(int i) {
    return i == 3 ? tr("Escalier", "Stairs") : i == 6 ? tr("Coude", "Bend") : names.at(i);
}
inline V mark(int i) {
    return nodes[marks.at(i)];
}
inline V flat(V v) {
    return {v.x, 0., v.z};
}
inline V normal(int i) {
    const auto node = marks.at(i);
    if (!node)
        return glm::normalize(flat(nodes[1] - nodes[0]));
    V incoming = glm::normalize(flat(nodes[node] - nodes[node - 1]));
    if (node == int(nodes.size()) - 1)
        return incoming;
    return glm::normalize(incoming + glm::normalize(flat(nodes[node + 1] - nodes[node])));
}
inline const auto distance = [] {
    std::array<double, nodes.size()> d{};
    for (size_t i = 1; i < d.size(); ++i)
        d[i] = d[i - 1] + glm::distance(nodes[i], nodes[i - 1]);
    return d;
}();
inline double station(int i) {
    return distance[marks.at(i)];
}
struct Projection {
    double station, lateral2, height;
    bool outside(double halfWidth) const {
        return lateral2 > halfWidth * halfWidth || std::abs(height) > 2.4;
    }
};
inline Projection project(V p) {
    Projection best{0., 1.e30, 0.};
    for (size_t i = 1; i < nodes.size(); ++i) {
        const auto a = nodes[i - 1], b = nodes[i], axis = flat(b - a);
        // Extend beyond the terminal markers for the launch and the last
        // physical step. Keep the two separate naves distinct at the bend.
        const double t = clamp(glm::dot(p - a, axis) / glm::dot(axis, axis), i == 1 ? -1. : 0.,
                               i + 1 == nodes.size() ? 2. : 1.);
        const V delta = p - glm::mix(a, b, t);
        const double lateral2 = delta.x * delta.x + delta.z * delta.z;
        if (lateral2 < best.lateral2)
            best = {std::lerp(distance[i - 1], distance[i], t), lateral2, delta.y};
    }
    return best;
}
inline V point(double station) {
    const auto end = distance.end() - 1;
    auto stop = std::lower_bound(distance.begin() + 1, end, station);
    const auto i = size_t(stop - distance.begin());
    const double t = (station - distance[i - 1]) / (distance[i] - distance[i - 1]);
    return glm::mix(nodes[i - 1], nodes[i], t);
}
inline V guidance(V p, int markIndex) {
    const double s = project(p).station, target = station(markIndex);
    // Give the pilot a visible target above traffic and at each blind turn. Never point
    // through the wall at the next nave or past an unchecked marker.
    for (int corner : {5, 9, 13, 17})
        if (distance[corner] > s + 1.25 && distance[corner] < target)
            return nodes[corner];
    return mark(markIndex);
}
} // namespace ik::verrieres
