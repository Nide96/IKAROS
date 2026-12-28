#pragma once
#include "quais_rambuteau_stores.hpp"

// Eleven occupied, solid ground floors. Everything below the awning stays
// inside the original collision envelope, including the handles (186 mm).
namespace ik::rambuteau {
inline void frontage(Mesh &m, const Store &s, F color, bool close) {
    if (!s.display)
        return;
    const auto frame = s.frame();
    const float w = s.halfWidth;
    const F wood = color * .74f + F(.024f, .021f, .017f);
    constexpr F bronze(.75, .51, .245), slate(.075, .105, .118), china(.89, .78, .60);
    constexpr F pearl(.965, .866, .744), gold(.864, .586, .242), teal(.117, .40, .368);
    const auto box = [&](float x, float y, float z, float dx, float dy, float dz, F pigment) {
        m.box(s.at(x, y, z), {dx, dy, dz}, pigment, 0, frame);
    };
    const auto face = [&](float x, float y, float z, float dx, float dy, F pigment, int finish = 0) {
        const auto corner = [&](float a, float b) { return s.at(x + a * dx, y + b * dy, z); };
        m.quad(corner(-.5, -.5), corner(.5, -.5), corner(.5, .5), corner(-.5, .5), pigment, finish);
    };
    // Exposed front, top and sides. The back is buried inside the wall.
    const auto plinth = [&](float x, float y, float width, float height, float z, F pigment) {
        float a = x - width * .5f, b = x + width * .5f;
        face(x, y - height * .5f, z, width, height, pigment);
        m.quad(s.at(a, y, z), s.at(b, y, z), s.at(b, y, .053), s.at(a, y, .053), pigment * 1.12f);
        for (auto u : {a, b})
            m.quad(s.at(u, y, z), s.at(u, y, .053), s.at(u, y - height, .053), s.at(u, y - height, z),
                   pigment * .74f);
    };
    box(0, 1.53, -.012, 2 * w, 3.76, .07, wood);
    box(0, 3.34, .089, 2 * w + .04, .20, .172, wood);
    const F glass = F(.134, .174, .192) + color * .035f;
    face(0, 1.65, .042, 2 * w - .16, 2.59, glass, 1);
    face(0, 2.72, .089, 2 * w - .23, .42, glass * 1.32f, 1);
    box(0, 2.45, .123, 2 * w, .102, .084, wood);
    const float door = (s.palette % 2 ? .18f : -.21f) * w;
    face(door, 1.08, .069, 1.28, 2.64, .72f * glass, 1);
    for (float side : {-1.f, 1.f}) {
        const float a = door + side * .69f, b = side * (w - .082f);
        box(b, 1.54, .093, .164, 3.76, .157, wood);
        box(a, 1.50, .097, .108, 3.63, .146, wood);
        const float span = std::abs(b - a);
        const int windows = std::max(1, int(std::round(span / 1.53f)));
        const float pitch = span / windows;
        box((a + b) * .5, .34, .105, span, .097, .152, wood);
        if (close) {
            face(a, 1.42, .175, .016, 2.42, bronze);
            box(door + side * .082, 1.10, .128, .025, .48, .114, bronze);
            face((a + b) * .5, .332, .186, span, .021, bronze);
        }
        for (int j = 0; j < windows; ++j) {
            const float x = a + side * (j + .5f) * pitch;
            if (j)
                box(x - .5f * side * pitch, 1.78, .09, .059, 2.83, .116, wood);
            if (!close)
                continue;
            const float wide = pitch - .19f;
            // Keep the glass on the rear plane. Leave the space between the
            // actual shelves and the polished column faces for parallax.
            const float lamp = 2.014f + .065f * ((s.palette + j) % 3);
            face(x, .5f * (lamp + 2.41f), .069, .017, 2.41f - lamp, bronze);
            m.quad(s.at(x - .156f, lamp - .079f, .084), s.at(x + .156f, lamp - .079f, .084),
                   s.at(x + .065f, lamp, .084), s.at(x - .065f, lamp, .084), bronze, 4);
            face(x, lamp - .093f, .079f, .174, .046, F(.99, .733, .401), 8);
            const float lintel = lamp - .108f;
            m.quad(s.at(x - wide * .42f, .42, .048), s.at(x + wide * .42f, .42, .048),
                   s.at(x + .081f, lintel, .048), s.at(x - .081f, lintel, .048), glass * 1.50f, 1);
            if (s.display == 1) {
                // Three or four pieces on shaped shoulders instead of panels.
                constexpr F fabrics[]{{.68, .216, .134},  {.835, .696, .483}, {.22, .42, .47},
                                      {.253, .178, .237}, {.315, .443, .337}, {.832, .526, .232}};
                const int pieces = wide > 1.28f ? 4 : 3;
                const float step = wide / pieces;
                face(x, 1.738, .10, wide, .026, bronze);
                for (int k = 0; k < pieces; ++k) {
                    const float u = x + (k - .5f * (pieces - 1)) * step, z = .102f + .017f * (k % 2);
                    const int cut = (j + k + int(s.palette) + int(side > 0)) % 6;
                    F cloth = fabrics[cut];
                    const float hem = .627f + .136f * (cut % 3), sh = .42f * step;
                    face(u, 1.683, z, .012, .124, china);
                    m.quad(s.at(u - sh, 1.526, z), s.at(u + sh, 1.526, z), s.at(u + sh * .38f, 1.63, z),
                           s.at(u - sh * .38f, 1.63, z), cloth * 1.10f);
                    m.quad(s.at(u - sh * .89f, hem, z), s.at(u + sh * .89f, hem, z), s.at(u + sh, 1.526, z),
                           s.at(u - sh, 1.526, z), cloth);
                    m.tri(s.at(u, 1.477, z + .007), s.at(u + sh * .33f, 1.63, z + .007),
                          s.at(u - sh * .33f, 1.63, z + .007), pearl);
                    face(u, .5f * (1.50f + hem), z + .008, .017, 1.44f - hem, cloth * .67f);
                }
            } else if (s.title == U"LA GALERIE" || s.title == U"CINÉMA") {
                // Each bay has its own print. Number outwards from the door,
                // using disjoint ranges on the two sides of the gallery.
                const bool cinema = s.title == U"CINÉMA";
                const int print = cinema ? (side > 0 ? 5 : 6) : (side > 0 ? 3 : 0) + j;
                const float panel = std::min(.938f, wide * .85f);
                constexpr F vermilion(.91, .262, .135), navy(.078, .164, .25), lagoon(.29, .584, .655);
                constexpr F backgrounds[]{lagoon, navy, pearl, vermilion, teal, slate, navy};
                plinth(x, 1.786, panel, 1.196, .09, bronze);
                face(x, 1.188, .096, panel - .052, 1.144, pearl);
                face(x, 1.188, .102, panel * .815, 1.018, backgrounds[print]);
                const auto disk = [&](float offset, float y, float r, F tint) {
                    const float u = x + offset * panel;
                    auto edge = [&](int i) {
                        const float angle = (i % 12) * (2.f * float(pi) / 12.f);
                        return s.at(u + r * panel * cosf(angle), y + r * panel * sinf(angle), .109);
                    };
                    for (int k = 0; k < 12; ++k)
                        m.tri(s.at(u, y, .109), edge(k), edge(k + 1), tint);
                };
                auto point = [&](float u, float v) { return s.at(x + u * panel, v, .116); };
                if (print == 0 || print == 5) {
                    disk(-.158f, 1.44f, .133f, cinema ? vermilion : gold);
                    m.tri(point(-.40, .739), point(.399, .739), point(.127, 1.366), cinema ? teal : vermilion);
                } else if (print == 1 || print == 6) {
                    // Skyline in moonlight, and a red cinema marquee.
                    disk(.093f, 1.346f, .244f, cinema ? pearl : gold);
                    for (int i = -2; i <= 2; ++i) {
                        const float h = (cinema ? .344f : .223f) + .133f * ((i + 3) % 3);
                        face(x + i * .148f * panel, .747 + .5f * h, .116, .115f * panel, h,
                             cinema ? vermilion : lagoon);
                    }
                } else if (print == 2) {
                    disk(0, 1.37f, .214f, vermilion);
                    m.tri(point(-.38, 1.475), point(.288, .782), point(-.38, .782), navy);
                    m.tri(point(.37, 1.276), point(.37, .82), point(-.06, 1.12), teal);
                } else if (print == 3) {
                    // A sail above a narrow strip of water.
                    m.tri(point(-.33, .994), point(.025, .994), point(.025, 1.61), pearl);
                    m.tri(point(.075, .994), point(.344, .994), point(.075, 1.423), gold);
                    face(x, .858, .116, .79f * panel, .157, navy);
                } else {
                    disk(0, 1.205f, .317f, china);
                    face(x, 1.205, .116, .80f * panel, .113, teal);
                    face(x - .132f * panel, 1.205, .122, .131f * panel, .849, navy);
                }
                face(x, .708, .125, panel * .814, .105, slate);
                for (int k = -1; k <= 1; ++k)
                    face(x + .192f * panel * k, .709, .134, panel * .147, .021, pearl);
            } else if (s.display == 2 && side > 0 && !j) {
                const float board = std::min(.66f, wide * .8f);
                plinth(x, 1.583, board, 1.075, .09, bronze);
                face(x, 1.046, .102, board - .048, 1.025, slate);
                face(x, 1.446, .112, board * .59, .043, gold);
                for (int line = 0; line < 6; ++line) {
                    float y = 1.311f - .119f * line;
                    face(x - .088f * board, y, .115, (.47f + .038f * (line % 3)) * board, .017, china);
                    face(x + .31f * board, y, .115, .09f * board, .015, china);
                }
            } else {
                const bool confection = s.title == U"CONFISERIE", apothecary = s.title == U"PHARMACIE";
                const bool coffee = s.title == U"TORRÉFACTION" || s.title == U"PETIT DÉJEUNER";
                plinth(x, .883, wide, .505, .127, wood * .75f);
                face(x, .811, .134, wide - .036, .022, bronze);
                for (int k = -1; k <= 1; ++k) {
                    float u = x + k * wide * .272f;
                    if (confection) {
                        // Bell jars with alternating layers of pâtes de fruits.
                        constexpr F sweet[]{F(.882, .31, .294), F(.39, .643, .397), F(.94, .646, .287)};
                        float width = std::min(.224f, .222f * wide);
                        float h = k == 0 ? .411f : .312f;
                        face(u, .883f + h * .5f, .081, width, h, F(.516, .645, .669), 1);
                        for (int layer = 0; layer < 4; ++layer)
                            face(u, .923f + layer * h * .194f, .102, width - .036, .163f * h,
                                 sweet[(k + 1 + j + layer) % 3]);
                        face(u, .885f + h, .118, width + .018, .031, bronze);
                        face(u, .908f + h, .116, .048, .035, bronze);
                    } else if (coffee) {
                        face(u, 1.02, .101, .142, .27, k ? china : teal);
                        face(u, 1.019, .111, .095, .073, k ? wood : gold);
                        face(u, 1.146, .117, .153, .022, bronze);
                    } else {
                        float height = apothecary ? .205f : .293f + .045f * k;
                        F tint = apothecary ? (k ? teal : pearl) : (k ? F(.49, .138, .096) : teal);
                        float width = std::min(.144f, .186f * wide);
                        face(u, .883f + height * .5f, .094, width, height, tint, 4);
                        face(u, .931f + height, .09, width * .4f, .104, tint);
                        face(u, .888f + height * .46f, .104, width * .90f, .059, china);
                        face(u, .989f + height, .106, width * .47f, .027, bronze);
                    }
                }
                if (apothecary) {
                    face(x, 1.539, .111, .297, .099, teal, 8);
                    for (float v : {-1.f, 1.f})
                        face(x, 1.539 + .099f * v, .111, .099, .099, teal, 8);
                }
            }
        }
    }
    face(door, 1.175, .105, .049, 2.42, wood);
    face(door, .187, .123, 1.26, .087, bronze);
    face(0, 2.446, .172, 2 * w, .016, bronze);
}
} // namespace ik::rambuteau
