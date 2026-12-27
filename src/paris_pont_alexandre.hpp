#pragma once
// Pont Alexandre III, IKP2 revision checked by the reader. Both banks were
// vertically fitted to ground under the road. Shift each bridge section as a
// unit. Preserve the longitudinal mesh, traffic axes and submerged supports.
namespace ik::alexandre_bridge {
struct Section {
    double station, packed, road;
};

// Local distances from mid-span, in metres. The middle column is the old
// asphalt in the two packed LODs. The corrected grade interpolates the
// medians of deck_* windows (IGN class 17, tools/paris_reperes.json).
constexpr Section profile[]{
    {0, 8.225, 8.960},     {4.98, 8.218, 8.953},   {9.96, 8.205, 8.935},  {14.94, 8.182, 8.903},
    {19.92, 8.155, 8.858}, {24.90, 8.122, 8.803},  {29.88, 8.089, 8.736}, {34.86, 8.057, 8.647},
    {39.84, 8.027, 8.531}, {44.82, 8.004, 8.387},  {49.80, 7.984, 8.235}, {54.78, 7.977, 8.114},
    {57.27, 7.958, 8.052}, {58.515, 7.776, 8.025}, {59.76, 7.420, 8.003}, {61.005, 6.936, 7.982},
    {62.25, 6.585, 7.963}, {64.74, 6.416, 7.932},  {67.23, 6.735, 7.906}, {68.475, 6.995, 7.893},
    {69.72, 7.279, 7.881}, {70.965, 7.521, 7.869}, {72.21, 7.647, 7.858}, {73.455, 7.735, 7.847},
    {74.70, 7.756, 7.836}};

inline double shift(V p) {
    double z = std::abs(.996155733 * (p.z + 742.26371837) - .087599975 * (p.x - 1739.58203856));
    auto b = std::lower_bound(std::begin(profile) + 1, std::end(profile) - 1, z,
                              [](Section q, double z) { return q.station < z; });
    auto a = b - 1;
    double t = std::clamp((z - a->station) / (b->station - a->station), 0., 1.);
    double w = std::clamp((p.y - 1.82) / 3.72, 0., 1.);
    return w * std::lerp(a->road - a->packed, b->road - b->packed, t);
}

} // namespace ik::alexandre_bridge

namespace ik::bridge_mesh {
// Apply once before collision indexing, baking and rendering. Smooth normals
// rotate with each face, including the soffit whose winding can be reversed.
template <class Fit> inline void transform(std::span<QuayVertex> vertices, Fit fit) {
    for (size_t i = 0; i < vertices.size(); i += 3) {
        auto t = vertices.data() + i;
        auto normal = [&] { return glm::cross(V(t[1].p) - V(t[0].p), V(t[2].p) - V(t[0].p)); };
        auto before = normal();
        for (int k = 0; k < 3; ++k)
            t[k].p = F(fit(V(t[k].p)));
        auto after = normal();
        if (glm::dot(before, before) < 1.e-20 || glm::dot(after, after) < 1.e-20)
            continue;
        before = glm::normalize(before);
        after = glm::normalize(after);
        auto axis = glm::cross(before, after);
        double divisor = 1. + glm::dot(before, after);
        if (divisor < 1.e-8)
            continue;
        for (int k = 0; k < 3; ++k) {
            auto &n = t[k].n;
            V old(n[0], n[1], n[2]);
            auto d = glm::cross(axis, old);
            auto result = old + d + glm::cross(axis, d) / divisor;
            for (int j = 0; j < 3; ++j)
                n[j] = int8_t(std::clamp(std::lround(result[j]), -127L, 127L));
        }
    }
}
} // namespace ik::bridge_mesh

namespace ik::alexandre_bridge {
inline void grade(std::span<QuayVertex> vertices) {
    bridge_mesh::transform(vertices, [](V p) {
        p.y = float(p.y) + float(shift(p));
        return p;
    });
}
} // namespace ik::alexandre_bridge
