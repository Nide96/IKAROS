#pragma once
#include "quais_repos.hpp"
#include "city_walks_render.hpp"

namespace ik::quais_repos {
// Low, staggered layers of squared timber inspired by the modular benches
// on the left bank. The upper course meets the ordinary seat at 46 cm.
inline void timber(Mesh &mesh, const Stop &s, const glm::mat3 &frame, int detail) {
    const auto &a = s.seat;
    for (const auto &tier : tiers) {
        unsigned n = detail ? tier.beams : 1;
        float pitch = 2.f * tier.extent.z / n;
        for (unsigned k = 0; k < n; ++k) {
            float t = float(unit(s.seed + k * 233u + tier.beams));
            F color = glm::mix(F(.50, .291, .162), F(.742, .473, .256), t);
            float z = tier.center.z + (k + .5f) * pitch - tier.extent.z;
            float dx = detail ? .035f * (t - .5f) : 0.f;
            auto start = mesh.v.size();
            mesh.box(a.at(tier.center.x + dx, tier.center.y, z),
                     {2.f * tier.extent.x, 2.f * tier.extent.y - .004f, pitch - .005f},
                     color * (.64f + tier.center.y), 0, frame);
            // Tint the end grain on the existing faces. No offset plates.
            for (auto v = start; v < mesh.v.size(); ++v)
                if (std::abs(glm::dot(mesh.v[v].n, a.right())) > .9f)
                    mesh.v[v].c *= .79f;
        }
    }
}

inline void planter(Mesh &mesh, const Stop &s, const glm::mat3 &frame, int detail) {
    const auto &a = s.seat;
    auto box = [&](F p, F dims, F tint) { mesh.box(a.at(p.x, p.y, p.z), dims, tint, 0, frame); };
    constexpr F enamel{.739, .729, .646}, dark{.185, .199, .156}, soil{.213, .154, .107};
    box({0, .077, 0}, {1.09, .27, .87}, dark);
    box({0, .401, 0}, {1.19, .603, .966}, enamel);
    box({0, .718, 0}, {1.206, .062, .987}, .85f * enamel);
    box({0, .753, 0}, {1.08, .015, .87}, soil);
    if (detail)
        for (float k : {-1.f, 1.f}) {
            box({0, .760, k * .465}, {1.213, .023, .059}, 1.06f * enamel);
            box({k * .571, .760, 0}, {.060, .023, .929}, 1.06f * enamel);
            for (float x : {-.522f, .522f})
                box({x, .400, k * .485}, {.033, .601, .015}, .77f * enamel);
        }
    // A dense centre with lighter, arching blades and a few seed heads.
    // Flexible foliage is outside the rigid collision volume of the tub.
    paris_walk::Dress plant{mesh, a.at(0, .745f, 0), a.right(), U, a.axis, 1.f};
    constexpr F leaves[]{F(.166, .295, .183), F(.268, .362, .158), F(.357, .432, .221)};
    for (unsigned j = 0; j < 5; ++j) {
        float angle = 2.f * float(pi) * (.25f * j + .17f);
        float h = (j ? .21f : .45f) + .21f * float(unit(s.seed + j * 19));
        F start = j ? F(.36f * cosf(angle), 0, .278f * sinf(angle)) : F(0);
        F tint = leaves[(s.seed + j) % 3];
        F top = start + h * U;
        plant.loft({{start, .165, .141, .57f * tint},
                    {start + .29f * h * U, .224, .198, tint},
                    {start + .58f * h * U, .125, .117, 1.22f * tint}},
                   6);
        if (!detail)
            continue;
        for (unsigned k = 0; k < 12; ++k) {
            float tilt = .527f * k + angle + .21f * float(unit(s.seed + k));
            F dir = radial(tilt), side = glm::cross(U, dir);
            float reach = .23f + .16f * float(unit(s.seed + 197 * k + 23 * j));
            F mid = start + .89f * h * U + .48f * reach * dir;
            F tip = start + h * (.62f + .24f * float(k % 3)) * U + reach * dir;
            F root = start + .18f * h * U;
            F c = (k % 3 ? 1.16f : .88f) * tint;
            plant.panel(root - .016f * side, root + .016f * side, mid + .028f * side, mid - .028f * side, c);
            plant.panel(mid - .028f * side, mid + .028f * side, tip + .002f * side, tip - .002f * side,
                        1.16f * c);
            if (detail == 2 && !(k % 4)) {
                F stem = start + .17f * dir;
                F end = top + .27f * dir + .12f * U;
                mesh.tubeBetween(plant.at(stem), plant.at(end), .007f, tint, 3);
                plant.loft({{end, .012, .012, {.532, .404, .22}},
                            {end + .063f * U, .028, .026, {.713, .609, .349}},
                            {end + .15f * U, .005, .005, {.87, .724, .512}}},
                           4);
            }
        }
    }
}

inline unsigned append(Mesh &mesh, F eye, double time, int weather, int quality,
                       const paris_walk::Aircraft &drone, bool people) {
    float r = quality == 2 ? 103.f : quality ? 76.f : 48.f;
    if (!nearby(eye, r))
        return 0;
    unsigned count = 0;
    for (const auto &s : sites) {
        const auto &a = s.seat;
        F d = a.position - eye;
        float d2 = glm::dot(d, d);
        if (d2 > r * r)
            continue;
        int detail = paris_walk::figureDetail(quality, d2);
        glm::mat3 frame(a.right(), U, a.axis);
        if (!s.guests) {
            planter(mesh, s, frame, detail);
            continue;
        }
        timber(mesh, s, frame, detail);
        if (people)
            visit(s, time, drone, [&](const city_walks::Person &p) {
                city_walks::draw(mesh, {}, p, weather, detail);
                ++count;
            });
    }
    return count;
}
} // namespace ik::quais_repos
