#pragma once
#include "paris_walk.hpp"
#include "furniture_text.hpp"

// Surface details on the existing Paris collision mesh. Dimensions in metres.
// LiDAR sets the exposed bank heights. Hidden surfaces are modelled from photographs.
namespace ik::quais_passages {
struct Frame {
    F origin, axis;
    F bank() const { return glm::cross(axis, U); }
    F at(float u, float v, float y) const { return origin + axis * u + bank() * v + y * U; }
    glm::mat3 rotation() const { return {axis, U, bank()}; }
};

inline const Frame royal{{2950.877f, 0, -405.022f}, glm::normalize(F(29.130f, 0, 15.248f))},
    carrousel{{3182, 0, -318}, glm::normalize(F(147, 0, 56))},
    arts{{3516.027f, 0, -222.036f}, glm::normalize(F(11.862f, 0, 3.747f))},
    tuileries{{2846.3987f, 0, -490.0371f}, glm::normalize(F(336.62f, 0, 170.56f))};

// The colour gradient follows the stones, not the viewer or the time of day.
inline void wash(Mesh &m, F a, F b, F c, F d, F lower, F upper) {
    auto first = m.v.size();
    m.quad(a, b, c, d, lower);
    m.v[first + 2].c = m.v[first + 3].c = upper;
}
inline constexpr F bed{.316f, .277f, .224f}, limestone{.57f, .489f, .36f}, iron{.065f, .087f, .089f};

#include "quais_passages_louvre.inc"

inline void pontRoyal(Mesh &m, bool close) {
    // The resident bridge and the path are not parallel. Use the two exposed
    // faces of the actual abutment rather than the recessed bank wall.
    for (auto [a, b] : {std::pair(.45f, 8.39f), std::pair(25.15f, 30.33f)}) {
        auto wall = [](float u, float h, float inset = .018f) {
            return royal.at(u, -.299f - u * .0182f + inset, h);
        };
        wash(m, wall(a, 1.52f), wall(b, 1.52f), wall(b, 1.91f), wall(a, 1.91f), bed, limestone * .68f);
        louvre::royalName(m, .5f * (a + b), close);
        int row = 0;
        for (float h = 1.91f; h < 5.68f; h += .463f, ++row) {
            m.quad(wall(a, h), wall(b, h), wall(b, h + .012f), wall(a, h + .012f), bed);
            if (!close)
                continue;
            for (float u = a + ((row & 1) ? .58f : 1.13f); u < b - .04f; u += 1.13f)
                m.quad(wall(u, h + .012f), wall(u + .012f, h + .012f), wall(u + .012f, h + .463f),
                       wall(u, h + .463f), bed);
        }
    }

    // Intrados of the first arch, at both ends of the barrel. The inner
    // profile is the coarser of the two overlapping resident surfaces.
    struct Course {
        F left, right;
        int cuts;
    };
    constexpr Course profile[]{{{8.430f, .109f, 1.509f}, {25.127f, -.195f, 1.509f}, 2},
                               {{8.442f, .783f, 2.625f}, {25.137f, .480f, 2.626f}, 2},
                               {{8.458f, 1.679f, 3.589f}, {25.155f, 1.376f, 3.592f}, 3},
                               {{8.489f, 3.380f, 4.773f}, {25.186f, 3.076f, 4.778f}, 5},
                               {{8.548f, 6.579f, 6.283f}, {25.245f, 6.276f, 6.290f}, 0}};
    int row = 0;
    for (int k = 0; k < 4; ++k) {
        auto point = [&](float along, float f) {
            const auto &a = profile[k], &b = profile[k + 1];
            F p = glm::mix(glm::mix(a.left, a.right, along), glm::mix(b.left, b.right, along), f);
            return royal.at(p.x, p.y + .017f, p.z - .017f);
        };
        for (int j = 0; j < profile[k].cuts; ++j, ++row) {
            float a = float(j) / profile[k].cuts, b = float(j + 1) / profile[k].cuts;
            m.quad(point(.012f, a), point(.988f, a), point(.988f, a + .019f), point(.012f, a + .019f), bed);
            if (close) {
                for (int i = 1; i < 14; ++i) {
                    float t = (i - .5f * (row & 1)) / 14.f;
                    m.quad(point(t, a + .019f), point(t + .00093f, a + .019f), point(t + .00093f, b),
                           point(t, b), bed);
                }
            }
        }
    }
}

inline void pontCarrousel(Mesh &m, bool close) {
    const Frame &g = carrousel;
    const auto rot = g.rotation();
    // Bed moulding below the springing, a damp plinth on the two piers.
    constexpr float crown = 6.446786f;
    for (float side : {-1.f, 1.f}) {
        float v = 7.75f + 3.75f * side;
        float y = side < 0 ? 2.13f : .04f;
        float skin = v - side * .018f;
        wash(m, g.at(-16.35f, skin, y), g.at(16.35f, skin, y), g.at(16.35f, skin, y + .35f),
             g.at(-16.35f, skin, y + .35f), bed * .72f, limestone * .68f);
        m.box(g.at(0, v - side * .023f, 5.295f), {32.72f, .125f, .055f}, limestone, 0, rot);
        m.box(g.at(0, v - side * .011f, 5.196f), {32.72f, .072f, .033f}, bed, 0, rot);
        if (close) {
            m.box(g.at(0, v - side * .016f, y + .397f), {32.72f, .089f, .046f}, limestone * .91f, 0, rot);
            // Return the base course around each exposed corner.
            for (float end : {-1.f, 1.f}) {
                float across = v + side * (side > 0 ? 2.23f : 2.19f);
                m.box(g.at(end * 16.391f, across, 5.295f), {.05f, .125f, side > 0 ? 4.46f : 4.38f}, limestone,
                      0, rot);
                m.box(g.at(end * 16.39f, across, y + .397f), {.05f, .089f, side > 0 ? 4.46f : 4.38f},
                      limestone * .91f, 0, rot);
            }
        }
    }
    // Shallow dressed transverse courses. Follow the actual tessellation
    // of the barrel including the extra station at 7 m on the deck.
    constexpr float stations[]{4,       4.057f,  4.226f,  4.502f,  4.877f,  5.340f, 5.875f,
                               6.467f,  7,       7.099f,  7.75f,   8.401f,  9.033f, 9.625f,
                               10.160f, 10.623f, 10.998f, 11.274f, 11.443f, 11.5f};
    constexpr float radius = (3.75f * 3.75f + 1.08f * 1.08f) / 2.16f;
    auto vault = [&](float x, float v, float relief) {
        float z = v - 7.75f;
        return g.at(x, v, crown - radius + sqrtf(radius * radius - z * z) - relief);
    };
    for (int i = -3; i <= 3; ++i) {
        float u = 5.13f * i;
        constexpr float width = .186f;
        for (int j = 1; j < int(std::size(stations)); ++j) {
            float a = stations[j - 1], b = stations[j];
            F c = limestone * (.78f + .044f * ((j * 7 + 21 + i) % 6));
            m.quad(vault(u - width, a, .04f), vault(u + width, a, .04f), vault(u + width, b, .04f),
                   vault(u - width, b, .04f), c);
            if (close)
                for (float s : {-width, width})
                    m.quad(vault(u + s, a, -.004f), vault(u + s, b, -.004f), vault(u + s, b, .04f),
                           vault(u + s, a, .04f), bed);
        }
        for (float side : {-1.f, 1.f}) {
            float v = 7.75f + side * 3.75f;
            float y = side < 0 ? 2.58f : .49f;
            m.box(g.at(u, v - side * .011f, (5.154f + y) * .5f), {width * 2, 5.154f - y, .051f},
                  limestone * .85f, 0, rot);
        }
    }
    // Sealed ceiling strips. Surface 8 is the steady light shared by Paris
    // actors in both renderers. No moving light, particles or animated glow.
    m.box(g.at(0, 7.75f, crown - .016f), {31.18f, .048f, .047f}, iron, 0, rot);
    for (int i = -3; i < 3; ++i) {
        louvre::carousel(m, i + 3, close);
        float u = 5.13f * (i + .5f);
        m.box(g.at(u, 7.75f, crown - .053f), {1.38f, .06f, .204f}, iron, 0, rot);
        m.box(g.at(u, 7.75f, crown - .092f), {1.31f, .032f, .154f}, {.93f, .781f, .509f}, 8, rot);
        if (close)
            for (float sign : {-1.f, 1.f})
                m.box(g.at(u + sign * .561f, 7.75f, crown - .076f), {.035f, .09f, .221f}, iron * .86f, 0,
                      rot);
    }
}

inline void pontArts(Mesh &m, bool close) {
    const auto &g = arts;
    int picture = 0;
    // The five bearings step towards the water. Use the foundations moved
    // by portlouvre.ikh, not the former feet of the ironwork.
    for (auto [u, v] : {std::pair(.865f, -1.670f), std::pair(3.354f, -1.598f), std::pair(5.966f, -1.522f),
                        std::pair(8.578f, -1.446f), std::pair(11.068f, -1.374f)}) {
        louvre::artsSun(m, u, v, picture++, close);
        auto front = [&](float x, float h, float depth = .015f) { return g.at(u + x, v + depth, h); };
        wash(m, front(-.459f, 2.34f), front(.459f, 2.34f), front(.459f, 2.62f), front(-.459f, 2.62f), bed,
             limestone * .86f);
        m.box(front(0, 2.763f, .007f), {.919f, .026f, .024f}, bed, 0, g.rotation());
        m.box(front(0, 3.201f, .063f), {.99f, .036f, .056f}, bed, 0, g.rotation());
        if (!close)
            continue;
        // Front edges of the steel shoes, with paired anchor heads.
        m.box(front(0, 3.501f, .154f), {.562f, .048f, .041f}, iron * .54f, 0, g.rotation());
        for (float s : {-1.f, 1.f}) {
            m.box(front(s * .212f, 3.559f, .16f), {.088f, .094f, .042f}, iron, 0, g.rotation());
            F center = front(s * .212f, 3.559f, .18f);
            auto ring = [&](int i) {
                float angle = i * float(pi) / 3.f;
                return center + .032f * (cosf(angle) * g.axis + sinf(angle) * U);
            };
            for (int i = 0; i < 6; ++i) {
                F a = ring(i), b = ring(i + 1), tip = .022f * g.bank();
                m.quad(a, b, b + tip, a + tip, iron);
                m.tri(center + tip, a + tip, b + tip, {.23f, .222f, .17f});
            }
        }
    }
}

#include "quais_passages_mur.inc"

// These are rigid additions. Reuse the two levels of each bridge instead
// of rebuilding lettering, disks and barrel joints on every actor frame.
template <void (*make)(Mesh &, bool)> inline void bridgeDetail(Mesh &mesh, bool close) {
    static const auto levels = [] {
        std::array<Mesh, 2> result;
        make(result[0], false);
        make(result[1], true);
        return result;
    }();
    const auto &part = levels[close];
    unsigned base = mesh.v.size();
    mesh.v.insert(mesh.v.end(), part.v.begin(), part.v.end());
    for (auto index : part.idx)
        mesh.idx.push_back(base + index);
}

inline unsigned append(Mesh &mesh, F eye, double, int, int quality, const paris_walk::Aircraft &) {
    auto visible = [&](F p, float d) {
        F v = eye - p;
        return glm::dot(v, v) < d * d;
    };
    auto detail = [&](F p) { return quality > 0 && visible(p, quality == 2 ? 49.f : 34.f); };
    F r = royal.at(17, 2, 4), c = carrousel.at(0, 7.75f, 4), a = arts.at(6, 0, 4), t = tuileries.at(15, 5, 6);
    if (visible(r, 60.f))
        bridgeDetail<pontRoyal>(mesh, detail(r));
    else if (visible(c, 87.f))
        bridgeDetail<pontCarrousel>(mesh, detail(c));
    else if (visible(a, 61.f))
        bridgeDetail<pontArts>(mesh, detail(a));
    else if (visible(t, 61.f))
        ramp(mesh, detail(t));
    else
        return 0;
    return 1;
}
} // namespace ik::quais_passages
