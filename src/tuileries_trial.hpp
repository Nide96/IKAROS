#pragma once
#include "i18n.hpp"
#include "perth.hpp"
#include "tuileries_path.hpp"

namespace ik::tuileries_trial {
// The start leaves three metres for the flying launch between the murals.
// Keep a gate at each portal and sample the bends for the chart and HUD.
inline constexpr std::array marks{0, 3, 23, 43, 63, 83, 103, 106};
inline constexpr std::array timing{0, 2, 5, 7};
inline constexpr auto nodes = [] {
    constexpr double entrance = tuileries::entrance;
    std::array<V, marks.back() + 1> result{};
    for (int i = 0; i <= marks.back(); ++i) {
        double u = i < marks[1] ? std::lerp(8., entrance, i / 3.)
                   : i > marks[6] ? tuileries::end + 28. * (i - marks[6]) / 3.
                                   : std::lerp(entrance, tuileries::end, (i - marks[1]) / 100.);
        result[i] = tuileries::point(u);
    }
    return result;
}();
inline const char *name(int i) {
    constexpr std::array fr{"Fresques", "Entrée", "Louvre", "Galerie", "Méandre", "Dernier virage", "Sortie", "Plein air"};
    constexpr std::array en{"Murals", "Entrance", "Louvre", "Gallery", "Bend", "Final turn", "Exit", "Daylight"};
    return tr(fr.at(i), en.at(i));
}
inline V mark(int i) { return nodes[marks.at(i)]; }
inline V flat(V v) { return {v.x, 0., v.z}; }
inline V normal(int i) {
    const int n = marks.at(i);
    return glm::normalize(flat(nodes[std::min(n + 1, marks.back())] - nodes[std::max(n - 1, 0)]));
}
template<size_t N>
inline auto lengths(const std::array<V, N> &path) {
    std::array<double, N> d{};
    for (size_t i = 1; i < d.size(); ++i)
        d[i] = d[i - 1] + glm::distance(path[i], path[i - 1]);
    return d;
}
inline const auto distance = lengths(nodes);
inline double station(int i) { return distance[marks.at(i)]; }
struct Projection {
    double station, lateral2, height;
    bool outside(double halfWidth) const {
        return lateral2 > halfWidth * halfWidth || std::abs(height) > 2.;
    }
};
inline Projection projectOn(V p, const auto &path, const auto &lengths) {
    Projection best{0., 1.e30, 0.};
    for (size_t i = 1; i < path.size(); ++i) {
        const auto a = path[i - 1], b = path[i], axis = flat(b - a);
        const double t = clamp(glm::dot(p - a, axis) / glm::dot(axis, axis), i == 1 ? -1. : 0.,
                               i + 1 == path.size() ? 2. : 1.);
        const V delta = p - glm::mix(a, b, t);
        const double lateral2 = delta.x * delta.x + delta.z * delta.z;
        if (lateral2 < best.lateral2)
            best = {std::lerp(lengths[i - 1], lengths[i], t), lateral2, delta.y};
    }
    return best;
}
inline V sample(double s, const auto &path, const auto &lengths) {
    const auto stop = std::lower_bound(lengths.begin() + 1, lengths.end() - 1, s);
    const auto i = size_t(stop - lengths.begin());
    return glm::mix(path[i - 1], path[i], (s - lengths[i - 1]) / (lengths[i] - lengths[i - 1]));
}
inline Projection project(V p) { return projectOn(p, nodes, distance); }
inline V point(double s) { return sample(s, nodes, distance); }
inline V guidance(V p, int i) {
    // Don't aim straight at a gate hidden around the bend.
    const double s = project(p).station;
    return s + 22. < station(i) ? point(s + 22.) : mark(i);
}
} // namespace ik::tuileries_trial
