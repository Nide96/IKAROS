#pragma once
#include "i18n.hpp"
#include "perth.hpp"

// Saint-Eustache to Châtelet. Heights use IKAROS's Seine datum. The first
// descent cuts below both bridges of the Forum before banking back to the
// Pierre-Lescot exit. The remainder follows the streets around the Innocents.
namespace ik::ventre {
inline constexpr std::array nodes{
    // South side of Saint-Eustache and the Nelson Mandela garden
    V(3992.945, 25.0, -673.188),
    V(4014.678, 23.0, -668.64),
    V(4035.949, 18.0, -656.827),
    V(4043.966, 14.7, -646.545),
    V(4035.775, 12.8, -622.924),
    V(4040.837, 12.4, -592.997),
    V(4063.902, 12.35, -571.311),
    V(4111.282, 13.1, -552.332),
    // Drop along the stairs, then under the west bridge
    V(4140.025, 12.21, -546.607),
    V(4148.421, 10.77, -546.337),
    V(4155.753, 7.08, -546.064),
    V(4160.967, 5.52, -545.801),
    V(4166.08, 4.9, -545.256),
    V(4176.24, 4.8, -542.49),
    V(4183.342, 4.7, -538.584),
    // Pass below the east deck, climb in the open part of the patio
    V(4185.436, 4.71, -531.045),
    V(4183.052, 4.7, -522.553),
    V(4182.05, 7.3, -516.754),
    V(4186.467, 11.9, -513.059),
    V(4196.559, 13.0, -511.592),
    V(4215.864, 13.0, -512.154),
    // Rue Pierre-Lescot and the east side of the Fontaine des Innocents
    V(4245.0, 12.3, -503.0),
    V(4258.0, 13.0, -496.0),
    V(4255.0, 17.0, -471.0),
    V(4248.0, 16.0, -436.0),
    V(4260.0, 16.0, -405.0),
    V(4259.0, 14.0, -391.0),
    V(4263.0, 16.0, -378.0),
    V(4280.0, 20.0, -374.0),
    V(4291.0, 16.0, -356.0),
    V(4286.0, 13.0, -338.0),
    // Rue de la Ferronnerie
    V(4273.0, 12.5, -337.8),
    V(4227.0, 12.0, -346.0),
    V(4185.0, 12.1, -353.4),
    V(4166.0, 11.6, -355.4),
    V(4157.9705, 11.3, -354.8611),
    V(4154.5796, 11.2, -352.8375),
    // Sainte-Opportune
    V(4152.0, 13.2, -335.0),
    V(4157.0, 13.4, -311.0),
    V(4181.0, 12.5, -273.0),
    V(4193.0, 11.9, -259.0),
    // Rue de Rivoli
    V(4204.0, 12.5, -230.0),
    V(4218.0, 12.0, -196.0),
    V(4221.0, 12.5, -178.0),
    V(4213.0, 13.5, -137.0),
    V(4204.0, 14.0, -92.0),
    // Place du Châtelet
    V(4198.0, 15.0, -70.0),
    V(4189.0, 16.0, -47.0),
    V(4184.0, 15.0, -23.0),
};
inline constexpr std::array marks{0, 5, 8, 15, 21, 31, 41, 48};
inline constexpr std::array timing{0, 2, 5, 7};
inline constexpr std::array names{"Saint-Eustache", "Jardin Mandela", "Canopée", "Sous la passerelle",
                                  "Pierre-Lescot", "Ferronnerie", "Rivoli", "Châtelet"};
inline const char *name(int i) {
    return i == 1 ? tr(names[i], "Mandela Garden") : i == 3 ? tr(names[i], "Under the bridge") : names.at(i);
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
        // physical step. Use horizontal projection on the stairway too.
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
    // Aim through the turns in order. Even a short corner cut in the patio
    // can hit a railing, so guide the pilot down each change of slope.
    for (size_t i = 1; i < nodes.size(); ++i)
        if (distance[i] > s + 1.5 && distance[i] < target)
            return nodes[i];
    return mark(markIndex);
}
} // namespace ik::ventre
