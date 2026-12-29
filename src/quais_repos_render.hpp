#pragma once
#include "quais_repos.hpp"
#include "city_walks_render.hpp"
#include "furniture_text.hpp"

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

// Dark green zinc, two hinged wings and paperbacks in front of old prints.
inline void bouquiniste(Mesh &mesh, const Stop &s, const glm::mat3 &frame, int detail) {
    const auto &a = s.seat;
    constexpr F lacquer{.082, .235, .179}, trim{.172, .36, .262}, brass{.815, .661, .333};
    constexpr F pages{.895, .806, .618}, ink{.113, .145, .177}, shadow{.104, .145, .121};
    constexpr F jackets[]{{.614, .165, .112}, {.186, .322, .495}, {.783, .579, .219},
                          {.545, .301, .198}, {.177, .441, .356}, {.534, .235, .312}};
    auto box = [&](F p, F dims, F colour) { mesh.box(a.at(p.x, p.y, p.z), dims, colour, 0, frame); };
    auto block = [&](int i, F colour) { box(bookcase[i].center, 2.f * bookcase[i].extent, colour); };
    block(0, lacquer);
    block(2, shadow);
    block(3, lacquer);
    box({0, .893, 0}, {2.36, .174, .81}, trim);
    for (float k : {-1.f, 1.f}) {
        box({k * .59, 1.681, .013}, {1.157, .041, .88}, trim);
        box({k * .553, .435, .331}, {.88, .59, .025}, .8f * lacquer);
        if (detail) {
            box({k * .113, .573, .361}, {.068, .022, .038}, brass);
            mesh.tubeBetween(a.at(k * 1.142, 1.10, -.32), a.at(k * 1.142, 1.67, .337), .014f, brass, 5);
        }
    }
    const auto title = s.seed % 2 ? U"LIVRES ANCIENS" : U"ESTAMPES DE PARIS";
    if (detail == 2)
        furniture::type::write(mesh, title, {0, .889, .408}, .093f, 1.98f, pages, &a, 0);
    for (int j = 0; j < 6; ++j) {
        float x = (j - 2.5f) * .38f;
        F color = jackets[(s.seed + j) % 6];
        box({x, 1.343, -.317}, {.344, .496, .047}, pages);
        box({x, 1.356, -.289}, {.290, .386, .011}, color);
        box({x, 1.061, .012}, {.353, .162, .70}, detail ? shadow : pages * .71f);
        if (!detail)
            continue;
        // A rotating collection of small travel prints on cream card.
        auto point = [&](float dx, float y) { return a.at(x + dx, y, -.274f); };
        switch ((s.seed + j) % 3) {
        case 0:
            mesh.quad(point(-.104, 1.193), point(.104, 1.193), point(.010, 1.46), point(-.010, 1.46), ink);
            mesh.quad(a.at(x - .056, 1.193, -.271), a.at(x + .056, 1.193, -.271),
                      a.at(x + .015, 1.267, -.271), a.at(x - .015, 1.267, -.271), color);
            box({x, 1.318, -.270}, {.124, .016, .009}, ink);
            box({x, 1.487, -.274}, {.014, .061, .012}, ink);
            break;
        case 1:
            mesh.quad(point(-.086, 1.239), point(.077, 1.239), point(.114, 1.279), point(-.12, 1.279), ink);
            mesh.quad(point(-.104, 1.297), point(-.012, 1.297), point(-.012, 1.488), point(-.016, 1.488),
                      pages);
            mesh.quad(point(.006, 1.297), point(.087, 1.297), point(.012, 1.441), point(.006, 1.441), pages);
            break;
        default:
            box({x, 1.254, -.274}, {.214, .132, .011}, ink);
            for (float dx : {-.075f, .075f}) {
                box({x + dx, 1.367, -.274}, {.064, .095, .011}, ink);
                box({x + dx, 1.362, -.267}, {.014, .045, .009}, pages);
            }
            box({x, 1.278, -.267}, {.034, .034, .009}, pages);
            break;
        }
        box({x + .078, 1.459, -.282}, {.072, .066, .013}, pages);
        box({x, 1.125, -.289}, {.22, .012, .014}, ink);
        for (int k = 0; k < 5; ++k) {
            float y = 1.139f + .064f * float(unit(s.seed + 31 * j + k));
            float z = .302f - .137f * k;
            F cover = jackets[(s.seed + 3 * j + k) % 6];
            box({x, y, z}, {.307, .109, .063}, cover);
            if (detail == 2) {
                box({x, y + .055f, z}, {.284, .009, .052}, pages);
                box({x, y + .023f, z + .033f}, {.175, .016, .006}, pages);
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
            if (s.books)
                bouquiniste(mesh, s, frame, detail);
            else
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
