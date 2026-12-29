#pragma once
#include "paris_festival.hpp"

namespace ik::festival {
// Fixed installations in the Paris chart. Heights include the star. The foot
// is surveyed on the collision surface rather than sampled during flight.
struct Sapin {
    F base;
    float height;
};
inline constexpr Sapin sapins[]{
    {{3913, 93.0642f, -3212}, 8}, // Sacré-Cœur, west
    {{3945, 93.3637f, -3215}, 8}, // Sacré-Cœur, east
    {{5797, 11.651f, 476}, 11},  // Bastille
    {{4502, 7.89255f, 67}, 13},    // Hôtel de Ville
    {{4520, 7.691f, -382}, 10},  // Beaubourg
    {{4271, 8.9899f, 392}, 11},  // Notre-Dame, parvis
    {{4022, 30.995f, 1179}, 9},  // Panthéon
    {{3445.47f, 17.847f, 1077.7f}, 11}, // Luxembourg, north lawn
    {{3449, 6.786f, -53}, 9},    // Institut de France
    {{3313, 7.028f, -489}, 11},  // Louvre
    {{3042, 5.980f, -742}, 10},  // Tuileries
    {{2951, 5.596f, -789}, 11},  // Tuileries
    {{2809, 5.369f, -851}, 12},  // Tuileries
    {{2592, 6.774f, -388}, 8},   // Orsay
    {{2354, 28.677f, 1630}, 12}, // Montparnasse
    {{2523, 8.478f, -1383}, 9},  // Madeleine
    {{2269, 5.877f, -933}, 13},  // Concorde
    {{1684, 10.894f, 75}, 12},   // Invalides
    {{1748, 6.272f, -1018}, 10}, // Grand Palais
    {{520, 29.4188f, -1854}, 10}, // Champs-Élysées
    {{361, 6.990f, -104}, 11},   // Tour Eiffel
    {{253, 2.651f, -311}, 9},    // Quai Branly
    {{-121, 34.240f, -610}, 12}, // Trocadéro
    {{-435, 12.728f, -2393}, 9}, // Palais des Congrès
};

namespace sapin_detail {
// Keep the outer tips in the same positions across all three meshes. A
// bough fans out, sags under its own weight and turns up at the end. At
// close range there is a second cross section and a fork on either side.
inline void bough(Mesh &m, int lod, int tier, int index, float y, float radius, int count,
                  bool shoot = false) {
    unsigned seed = 127 * (tier + (shoot ? 9 : 0)) + 9 * index + 1;
    auto noise = [seed](int n) { return float(unit(seed + n)) - .5f; };
    float pitch = float(2 * pi) / count;
    F axis = radial((index + .24f * noise(0)) * pitch + tier * 2.4f + (shoot ? 2.75f : 0.f));
    F side = glm::cross(axis, U);
    float r = radius * (1.01f + .16f * noise(1));
    float width = (shoot ? .23f : .43f) * pitch * r;
    float droop = y + .053f * noise(2);
    F bend = width * .52f * noise(3) * side;
    F green = fir * (1.1f + .41f * noise(4)) + F(.024f, .008f, .02f);
    unsigned root = m.add(.22f * r * axis + min(y + .126f, .877f) * U, axis, .49f * green);
    unsigned tip =
        m.add(r * axis + (droop + .012f) * U + bend, glm::normalize(axis + .63f * U), green * 1.24f);
    F shoulder = .72f * r * axis + (.55f * y + .45f * droop + .042f) * U;
    unsigned left = m.add(shoulder - width * side, glm::normalize(axis - side), green * .81f);
    unsigned right = m.add(shoulder + width * side, glm::normalize(axis + side), green * .81f);
    if (!lod) {
        m.face(root, right, tip);
        m.face(root, tip, left);
        return;
    }
    unsigned top = m.add(shoulder + .041f * U, glm::normalize(.43f * axis + U), green);
    unsigned bottom = m.add(shoulder - .029f * U, glm::normalize(.5f * axis - U), green * .46f);
    for (unsigned edge : {left, right}) {
        auto face = [&](unsigned a, unsigned b, unsigned c) {
            if (edge == left)
                m.face(a, b, c);
            else
                m.face(a, c, b);
        };
        face(root, top, edge);
        face(root, edge, bottom);
        if (lod == 1) {
            face(edge, tip, bottom);
            face(top, tip, edge);
            continue;
        }
        // Short secondary sprays angle away from the stem. Vary their
        // length and height independently to avoid a sawtooth outline.
        float sign = edge == left ? -1.f : 1.f;
        F across = sign * side;
        F normal = glm::normalize(axis + across + .86f * U);
        unsigned end = m.add(.885f * r * axis + .53f * width * across + .69f * bend + (droop + .017f) * U,
                             normal, green * 1.08f);
        unsigned fork = m.add((.925f + .104f * noise(edge == left ? 5 : 6)) * r * axis +
                                  1.08f * width * across + (droop + .04f * noise(edge == left ? 7 : 8)) * U,
                              glm::normalize(axis + across), green * 1.29f);
        unsigned spray = m.add(.845f * r * axis + .74f * width * across +
                                   (droop + .062f + .026f * noise(edge == left ? 6 : 5)) * U,
                               glm::normalize(.63f * axis + across + 1.15f * U), green * 1.21f);
        face(top, tip, end);
        face(top, end, spray);
        face(top, spray, edge);
        face(spray, end, fork);
        face(spray, fork, edge);
        face(bottom, edge, fork);
        face(bottom, fork, end);
        face(bottom, end, tip);
    }
}

// Seven uneven whorls overlap a shaded inner crown. Rings are joined so
// the trunk never shows through the middle when viewed from above.
inline void crown(Mesh &m, int lod) {
    constexpr int segments = 9;
    unsigned base = m.add(.166f * U, -U, fir * .4f);
    unsigned peak = m.add(.935f * U, U, fir * 1.23f);
    for (int tier = 0; tier < 7; ++tier) {
        float y = .127f + .101f * tier, r = .211f - .024f * tier;
        unsigned first = m.v.size();
        for (int i = 0; i < segments; ++i) {
            F axis = radial(i * float(2 * pi) / segments + .21f * tier);
            float t = float(unit(tier * segments + i));
            m.add(axis * (r * (.68f + .09f * t)) + U * (y + .035f + .028f * t),
                  glm::normalize(axis + .26f * U), fir * (.54f + .28f * t));
            unsigned a = first + i, b = first + (i + 1) % segments;
            if (tier == 0)
                m.face(base, a, b);
            else {
                m.face(a - segments, a, b);
                m.face(a - segments, b, b - segments);
            }
            if (tier == 6)
                m.face(peak, b, a);
        }
    }
    for (int tier = 0; tier < 7; ++tier) {
        float y = .127f + .101f * tier, r = .211f - .024f * tier;
        int count = 12 - tier;
        for (int i = 0; i < count; ++i)
            bough(m, lod, tier, i, y, r, count);
        // Younger growth between the main whorls, including around the leader.
        if (lod > 0) {
            int shoots = 8 - tier / 2;
            for (int i = 0; i < shoots; ++i)
                bough(m, lod - 1, tier, i, y + .057f, r - .017f, shoots, true);
        }
    }
}

inline Mesh model(int lod) {
    Mesh m;
    constexpr F velvet(.54f, .025f, .045f);
    m.tubeBetween(-.029f * U, .083f * U, .082f, velvet, 8, 0, .068f);
    m.tubeBetween(.08f * U, .18f * U, .023f, F(.31f, .13f, .048f), 6);
    if (lod > 0) {
        m.disk(.072f * U, .074f, .011f, gold, 8, light);
        for (int i = 0; i < (lod == 2 ? 5 : 2); ++i) {
            F p = radial(1.256637f * i) * .112f;
            float size = .05f + .012f * (i % 3);
            F center = p + U * (.5f * size - .012f);
            m.box(center, F(size, size + .034f, size), i % 2 ? ivory : ruby);
            m.box(center, F(.011f, size + .036f, size + .002f), gold, light);
        }
    }

    crown(m, lod);
    int count = lod == 2 ? 24 : lod == 1 ? 12 : 8;
    for (int tier = 0; tier < 7; ++tier) {
        float y = .127f + .101f * tier, r = .211f - .024f * tier;
        // Scalloped strings follow each tier, just outside the foliage.
        unsigned first = m.v.size();
        for (int i = 0; i < count; ++i) {
            float a = i * float(2 * pi) / count + tier * .51f;
            F side = radial(a);
            float rise = .032f + .016f * cosf(4 * a + tier);
            F p = U * (y + rise) + side * (r - .36f * rise + .009f);
            float w = lod == 2 ? .0022f : lod == 1 ? .0038f : .0065f;
            m.add(p - w * U, side, gold * .83f, light);
            m.add(p + w * U, side, pearl, light);
            unsigned k = first + i * 2, next = first + (i + 1) % count * 2;
            m.face(k, k + 1, next);
            m.face(next, k + 1, next + 1);
        }
        if (lod) {
            for (int i = 0; i < count; i += 2) {
                int slot = i * 12 / count;
                F tint = (slot + tier) % 3 == 0 ? ruby : (slot % 2 ? pearl : gold);
                F p = m.v[first + 2 * i].p;
                bulb(m, p - .01f * U, lod == 2 ? .011f : .014f, tint);
            }
        }
    }
    for (F axis : {X, Z})
        star(m, .943f * U, axis, .057f, gold);
    return m;
}
} // namespace sapin_detail

inline void appendFirs(Mesh &mesh, F eye, double seconds, int quality) {
    for (const auto &tree : sapins) {
        F offset = tree.base + U * (tree.height * .5f) - eye;
        float d2 = glm::dot(offset, offset);
        float range = quality == 0 ? 115.f : quality == 1 ? 195.f : 260.f;
        if (d2 >= range * range)
            continue;
        static const Mesh models[]{sapin_detail::model(0), sapin_detail::model(1), sapin_detail::model(2)};
        int lod = d2 < 58 * 58 && quality > 0 ? 2 : d2 < 122 * 122 ? 1 : 0;
        const Mesh &source = models[lod];
        unsigned first = mesh.v.size();
        float phase = float(fmod(seconds * 1.17, 2 * pi)) + tree.base.x * .21f;
        const auto rotation = turn(.37f * tree.base.x + .21f * tree.base.z);
        for (auto v : source.v) {
            if (v.mat == light)
                v.c *= .935f + .065f * sinf(phase - 8.f * v.p.y);
            v.p = tree.base + tree.height * (rotation * v.p);
            v.n = rotation * v.n;
            mesh.v.push_back(v);
        }
        for (auto i : source.idx)
            mesh.idx.push_back(first + i);
    }
}
} // namespace ik::festival
