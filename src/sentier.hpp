#pragma once
#include "i18n.hpp"
#include "perth.hpp"

// Eastbound under the Grand-Cerf and Bourg-l'Abbé roofs, then westbound
// along the Passage du Caire. Heights are relative to the Seine.
namespace ik::sentier {
inline constexpr std::array nodes{
    // Rue Dussoubs to the Grand-Cerf catwalks
    V(4311.37, 9.69, -865.31),
    V(4325.11, 9.55, -860.84),
    V(4339.0, 9.42, -857.0),
    V(4352.0, 9.35, -853.41),
    V(4365.0, 9.45, -849.82),
    V(4378.0, 9.58, -846.22),
    V(4391.0, 9.18, -842.63),
    V(4404.0, 9.05, -839.04),
    V(4415.0, 9.08, -836.0),
    V(4424.0, 9.27, -833.51),
    // Staggered crossing on rue Saint-Denis
    V(4427.8, 9.74, -832.46),
    V(4429.8, 9.92, -831.5),
    V(4430.5, 9.78, -827.25),
    V(4432.75, 9.41, -826.17),
    // Bourg-l’Abbé towards rue de Palestro
    V(4435.6, 9.23, -825.73),
    V(4445.5, 9.21, -824.21),
    V(4456.5, 9.49, -822.53),
    V(4466.0, 9.58, -821.07),
    V(4472.75, 9.62, -820.04),
    V(4479.0, 9.71, -817.51),
    V(4483.55, 10.02, -815.66),
    V(4486.3, 10.39, -814.54),
    // Climb above the trees along rue de Palestro
    V(4488.15, 10.62, -813.78),
    V(4490.81, 11.3, -820.81),
    V(4515.85, 18.0, -885.14),
    V(4541.18, 18.0, -953.27),
    V(4552.72, 18.0, -985.37),
    V(4560.36, 14.5, -1009.5),
    // Turn west onto rue Réaumur
    V(4561.5, 14.3, -1016.7),
    V(4555.83, 14.2, -1020.24),
    V(4525.83, 13.5, -1030.44),
    V(4504.29, 13.0, -1037.75),
    // Return to rue Saint-Denis and dive towards the entrance
    V(4500.39, 12.5, -1039.42),
    V(4502.04, 12.0, -1046.25),
    V(4513.34, 11.9, -1073.71),
    V(4520.0, 11.6, -1094.18),
    V(4531.43, 11.3, -1131.31),
    V(4536.68, 10.5, -1151.07),
    V(4537.08, 10.4, -1155.87),
    // Follow the glazed arcade from east to west
    V(4531.09, 10.2, -1158.14),
    V(4523.64, 10.46, -1160.18),
    V(4513.89, 10.44, -1163.75),
    V(4471.08, 12.74, -1179.61),
    V(4413.3, 12.25, -1200.98),
    V(4386.84, 12.63, -1210.66),
    V(4360.78, 13.21, -1220.21),
    // Bend left under the portal onto place du Caire
    V(4353.38, 13.3, -1223.14),
    V(4349.71, 13.28, -1221.65),
    V(4330.22, 13.42, -1213.59),
    V(4326.9, 13.41, -1212.215),
};
inline constexpr std::array marks{0, 5, 9, 16, 30, 40, 43, 49};
inline constexpr std::array timing{0, 2, 5, 7};
inline constexpr std::array names{"Grand-Cerf", "Passerelles", "Saint-Denis", "Bourg-l’Abbé",
                                  "Réaumur", "Passage du Caire", "Galerie du Caire", "Place du Caire"};
inline const char *name(int i) {
    return i == 1 ? tr(names[i], "Catwalks") : names.at(i);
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
        return lateral2 > halfWidth * halfWidth || std::abs(height) > 3.6;
    }
};
inline Projection project(V p) {
    Projection best{0., 1.e30, 0.};
    for (size_t i = 1; i < nodes.size(); ++i) {
        const auto a = nodes[i - 1], b = nodes[i], axis = flat(b - a);
        // Extend beyond the terminal markers for the launch and the last
        // physical step. Use horizontal projection even on the climb.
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
    // Reveal the chicane one turn at a time without aiming through walls.
    for (size_t i = 1; i < nodes.size(); ++i)
        if (distance[i] > s + 1.5 && distance[i] < target)
            return nodes[i];
    return mark(markIndex);
}
} // namespace ik::sentier
