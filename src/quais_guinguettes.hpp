#pragma once
#include "quais_ports.hpp"
#include "furniture_text.hpp"
#include "paris_walk.hpp"

namespace ik::quais_ports {
inline constexpr F tar{.048, .060, .069}, chalk{.89, .84, .71}, brass{.78, .53, .216}, oak{.566, .349, .193},
    mahogany{.289, .149, .081}, petrol{.048, .216, .224}, rouge{.664, .117, .075}, leaf{.127, .329, .163},
    orange{.91, .222, .056}, glass{.197, .341, .38};
struct Builder {
    Mesh m;
    const Site &s;
    const unsigned id, detail;
    F paint;
    float a = s.half, b = s.beam, h = s.deck, t = s.roof;
    Builder(unsigned i, unsigned lod)
        : s(sites[i]), id(i), detail(lod), paint(i == 0   ? petrol
                                                 : i == 1 ? chalk
                                                 : i == 2 ? F(.115, .159, .217)
                                                          : i == 4 ? F(.096, .232, .349)
                                                 : i == 5 ? F(.31,.088,.115)
                                                 : i == 6 ? F(.087,.305,.247)
                                                 : i == 7 ? F(.826,.647,.296) : rouge) {}
    void box(F p, F size, F col, float surface = 0) { m.box(p, size, col, surface); }
    void rod(F u, F v, float r, F c = tar, int n = 5, float material = 0) {
        // A berth has hundreds of constant-radius rods. Close the final
        // segment onto vertex zero instead of copying a 2π end station
        // and emitting two zero-area cap triangles per rod.
        const F axis = glm::normalize(v - u);
        const F x = glm::normalize(glm::cross(axis, std::abs(axis.x) < .85f ? X : Z));
        const F y = glm::cross(axis, x);
        const unsigned start = m.v.size();
        for (int j = 0; j < n; ++j) {
            const float angle = j * 2 * pi / n;
            const F d = x * cosf(angle) + y * sinf(angle);
            const unsigned k = m.add(u + r * d, d, c, material);
            m.add(v + r * d, d, c, material);
            m.add(u + r * d, -axis, c, material);
            m.add(v + r * d, axis, c, material);
            unsigned next = j + 1 == n ? start : k + 4;
            m.face(k, next, next + 1);
            m.face(k, next + 1, k + 1);
            if (j >= 2) {
                m.face(start + 2, k + 2, k - 2);
                m.face(start + 3, k - 1, k + 3);
            }
        }
    }
    void label(F center, float face, std::u32string_view line, float cap, float length, F color = chalk) {
        furniture::Item panel{center, Z * face, furniture::Kind::Kiosk};
        furniture::type::write(m, line, F(0), cap, length, color, &panel);
    }
    void plank(F p, float length, float width, int n) {
        if (detail < 2)
            return;
        for (int i = 0; i < n; ++i) {
            float w = width / n;
            F q = p + Z * ((i + .5f) * w - width * .5f);
            // Clip each long edge of a plank to the same chines as the hull.
            auto limit = [&](float z) {
                if (s.kiosk())
                    return length * .5f;
                const float f = std::abs(z) / b;
                for (unsigned j = 2; j < ribs.size(); ++j)
                    if (f >= breadth[j])
                        return a * glm::mix(ribs[j - 1], ribs[j],
                                            (1 - (f - breadth[j]) / (breadth[j - 1] - breadth[j])));
                return a;
            };
            F v = Z * (.5f * w - .005f);
            float l = limit(q.z - v.z) - .017f, r = limit(q.z + v.z) - .017f;
            float cut = length * (-.27f + .54f * float(unit(849 + i)));
            for (float side : {-1.f, 1.f}) {
                F start = q + X * (cut + .006f * side);
                m.quad(start - v, start + v, q + v + X * (r * side), q - v + X * (l * side),
                       oak * (.81f + .25f * float(unit(i * 7 + int(side + 1)))));
            }
        }
    }
    void festoon(F p, F q, float sag, int n) {
        if (!detail)
            return;
        F last = p;
        for (int j = 1; j <= n; ++j) {
            float u = float(j) / n;
            F v = glm::mix(p, q, u) - U * (4 * sag * u * (1 - u));
            rod(last, v, .012f, tar, 4);
            if (j < n) {
                F tip = v - U * .086f;
                rod(v, tip, .026f, tar, 5);
                m.tubeBetween(tip, tip - U * .111f, .041f, {1.f, .82f, .47f}, 7, 8.25f, .066f);
            }
            last = v;
        }
    }
    void plants(F center, float length, unsigned seed) {
        box(center + U * .235f, {length, .47, .54}, mahogany);
        box(center + U * .46f, {length + .04f, .068, .59}, oak);
        box(center + U * .501f, {length - .11f, .026, .45}, tar);
        if (!detail) {
            box(center + U * .637f, {length - .09f, .285f, .51f}, leaf);
            return;
        }
        for (int j = 0; j < int(length * 13); j++) {
            float r = float(6.283 * unit(seed + j)), d = .32f + .4f * float(unit(seed + 2 * j));
            F p =
                center + F((unit(seed + 11 * j) - .5) * (length - .18), .51, .3 * (unit(seed + 7 * j) - .5));
            F color = leaf * (.61f + .59f * float(unit(j + seed * 3)));
            for (int k = 0; k < 4; k++) {
                F dir = radial(r + 1.57f * k), stem = p + dir * .123f + U * (d * .49f),
                  v = glm::cross(dir, U) * .086f;
                m.tri(p, stem + v, stem - v, color);
                m.tri(stem - v, stem + v, p + dir * .32f + U * (d * (k % 2 ? .86f : 1.04f)), color * 1.14f);
            }
            if (detail == 2 && j % 3 == 0)
                m.disk(p + U * d * .9f, .07, .07, j % 2 ? rouge : chalk, 5);
        }
    }
    void ring(F o, float face) {
        for (int i = 0; i < 16; ++i) {
            float r = i * float(pi / 8);
            auto at = [&](float v) { return o + .286f * (X * cosf(v) + U * sinf(v)); };
            rod(at(r), at(r + float(pi / 8)), .067f, i % 4 == 0 ? chalk : orange, 6);
        }
        rod(o + U * .28f, o + Z * (-face * .13f) + U * .28f, .029f);
    }
#include "quais_bordage.inc"
    void boat() {
        const bool small = s.launch();
        const float k = s.cabin(), cx = s.cabinX(), w = s.width(), front = cx + k, step = small ? .44f : .64f;
        const F steel = id == 1 ? petrol : tar, trim = id == 1 ? rouge : brass;
        // The rubbing strake and cap rail meet the top of the flared plating.
        auto band = [&](F p, F q) {
            auto strip = [&](float y0, float y1, F c) {
                m.quad(p + U * y0, q + U * y0, q + U * y1, p + U * y1, c);
            };
            strip(h - .33f, h - .244f, trim);
            strip(h - .244f, h - .084f, steel);
            strip(h - .084f, h, oak);
            m.tri(U * h, p + U * h, q + U * h, oak * .81f);
            if (detail)
                rod(p + U * (h - .17f), q + U * (h - .17f), .074f, tar);
        };
        for (float side : {-1.f, 1.f}) {
            for (float end : {-1.f, 1.f}) {
                for (unsigned j = 1; j < ribs.size(); j++)
                    band({a * end * ribs[j - 1], 0, side * b * breadth[j - 1]},
                         {a * end * ribs[j], 0, side * b * breadth[j]});
            }
            band({side * a, 0, -b * .38f}, {side * a, 0, b * .38f});
        }
        plank({0, h + .009f, 0}, 2.f * a, 2 * b - .08f, small ? 19 : 36);
        box({cx, h + step * .5f, 0}, {k * 2, step, 2 * w}, paint);
        for (float side : {-1.f, 1.f}) {
            box({cx, h + step, side * w}, {2 * k + .08f, .106, .12}, trim, 4);
            box({cx, t - .302f, side * (w + .098f)}, {2 * k + .37f, .43, .333}, steel);
            box({cx, t - .502f, side * (w + .24f)}, {2 * k + .41f, .031, .071}, trim);
            // Sliding bays open onto the deck. Actual openings avoid alpha sorting in planar mirrors.
            if (!small) {
                box({cx, h + 1.02f, side * w}, {2 * k, .057, .093}, trim);
                for (int j = 0; j < 5; ++j) {
                    float x = cx + (j - 2) * 2.85f, z = side * (w - 1.11f);
                    box({x, h + .79f, z}, {1.41, .295, .82}, id ? rouge : petrol);
                    box({x, h + .973f, z}, {1.45, .078, .86}, chalk);
                    if (detail) {
                        box({x, h + 1.18f, z}, {.094, .359, .094}, brass);
                        box({x, h + 1.379f, z}, {1.17, .068, .71}, oak);
                        for (float end : {-1.f, 1.f}) {
                            box({x + end * .751f, h + 1.079f, z}, {.242, .854, .809}, mahogany);
                            m.disk({x + end * .325f, h + 1.431f, z}, .149, .028, chalk, 9);
                        }
                        float y = t - .914f - .13f * float(unit(93 + j));
                        rod({x, t, z}, {x, y, z}, .013f);
                        m.tubeBetween({x, y, z}, {x, y - .144f, z}, .055f, trim, 8, 0, .187f);
                        m.disk({x, y - .163f, z}, .137, .076, {1, .737, .393}, 9, 8);
                    }
                }
            }
            const int bays = small ? 5 : 12;
            for (int j = 0; j < bays; ++j) {
                float dx = 2 * k / bays, x = cx - k + (j + .5f) * dx, y0 = h + step, y1 = t - .4f;
                float yGlass = small || j == 0 || j == bays - 1 || j == 5 ? y0 : y1 - .41f;
                box({x, .5f * (yGlass + y1), side * (w - .036f)}, {dx - .004f, y1 - yGlass, .063},
                    glass * (.91f + .17f * float(unit(327 + j))), 1);
                if (!small)
                    box({x, yGlass, side * w}, {dx, .053, .088}, trim);
                box({x - dx * .5f, (y0 + y1) * .5f, side * w}, {.075, y1 - y0, .121}, steel, 4);
            }
            if (detail) {
                label({cx, t - .297f, side * (w + .273f)}, side,
                      id == 4   ? U"LE PONTON    BISTROT"
                      : id == 5 ? U"LES HIRONDELLES    BRASSERIE"
                      : id == 6 ? U"LA RIVE DROITE    JAZZ"
                      : id == 7 ? U"LA LIBELLULE"
                      : small   ? U"LA MOUETTE"
                      : id == 0 ? U"LE SILLAGE    RESTAURANT"
                                : U"L'ESCALE    CAFÉ CONCERT",
                      small ? .194f : .245f, 2 * k - .8f);
                if (detail > 1)
                    for (float x : {-a * .56f, -a * .26f, 0.f, a * .29f, a * .54f}) {
                        F o{x, h - .08f, side * (b + .197f)};
                        rod(o - U * .22f, o + Z * (-side * .29f), .021f, chalk);
                        rod(o - U * .27f, o - U * (small ? .74f : .91f), .136f, tar, 9);
                        rod(o - U * .34f, o - U * .47f, .14f, slate, 9);
                    }
            }
            F p{cx + k * side, .5f * (t + h + step), 0};
            for (int j = -2; j < 2; ++j) {
                float dz = w * .494f, height = (j == -2 || j == 1 || small) ? t - h - step : .856f;
                box({p.x, t - height * .5f, (j + .5f) * dz}, {.114f, height, dz - .01f}, glass, 1);
            }
            box({p.x, h + step, 0}, {.175, .107f, 2 * w}, trim);
            for (int j = -2; j <= 2; ++j)
                box(p + Z * (j * .494f * w), {.145f, t - h - step, .081f}, steel);
            box({cx + side * k, t - .24f, 0}, {.153, .396f, 2 * w}, steel);
        }
        box({cx, t, 0}, {2 * k + .62f, .209f, 2 * w + .49f}, id == 0 ? petrol : chalk);
        // Long, segmental glazed roof over the dining room. Short launch has a pilot's wheelhouse.
        if (!small) {
            float y = t + .105f, top = s.crown();
            auto at = [&](float r, float x) { return F{cx + x, y + top * (1 - r * r), w * .96f * r}; };
            for (int j = -5; j < 5; ++j) {
                float r = j * .2f;
                F p = at(r, -k), q = at(r, k), l = at(r + .2f, -k), f = at(r + .2f, k);
                m.quad(p, l, f, q, id == 0 ? F(.145, .294, .307) : F(.15, .239, .278), 1);
                for (float end : {-1.f, 1.f})
                    m.tri(at(r, k * end), at(r + .2f, k * end), {cx + k * end, y, 0}, glass, 1);
                if (detail)
                    for (int i = -5; i <= 5; ++i)
                        rod(at(r, k * i * .2f), at(r + .2f, k * i * .2f), .048f, steel, 4);
            }
            for (float v : {-.6f, 0.f, .6f})
                rod(at(v, -k), at(v, k), .035f, steel, 4);
            box({front + .175f, h + 1.224f, 0}, {.22, 2.4, 1.42}, mahogany);
            box({front + .30f, h + 1.47f, 0}, {.04, 1.58, 1.19}, glass, 1);
            for (float side : {-1.f, 1.f}) {
                F p = {front + .64f, h, side * (b - .45f)}, q = {a * .72f, h, side * (b * .866f)};
                rod(p, p + U * 3.35f, .04f, steel);
                rod(q, q + U * 3.35f, .04f, steel);
                festoon(p + U * 3.31f, q + U * 3.31f, .447f, 10);
                plants({-a * .67f, h, side * b * .53f}, 1.7f, 129);
            }
            // Hydraulic capstan between the aft bollards and the teak transom.
            float winch = -a * .825f;
            m.disk({winch, h + .18f, 0}, .43, .36, tar, 12);
            m.disk({winch, h + .49f, 0}, .275, .45, steel, 12);
            m.disk({winch, h + .726f, 0}, .39, .084, brass, 12);
            if (detail) {
                for (int j = 0; j < 4; ++j)
                    m.disk({winch, h + .404f + .061f * j, 0}, .318, .052, chalk, 12);
                for (float face : {-1.f, 1.f}) {
                    float z = b * .426f * face;
                    box({winch, h + .245f, z}, {.702, .473, 1.52}, oak);
                    box({winch - .314f, h + .669f, z}, {.096, .44, 1.52}, paint);
                }
            }
        } else {
            box({cx - 1.6f, t + .235f, 0}, {2.5, .36f, 2.44f}, chalk);
            rod({cx, t, 0}, {cx, t + 1.4f, 0}, .051f, steel);
            rod({cx, t + 1.04f, -.5f}, {cx, t + 1.04f, .5f}, .036f);
            for (float x : {6.64f, 7.36f})
                box({x, h + .33f, 0}, {.47, .66, 2.84}, oak);
        }
        // Break the guard only at the gangway. Curved ends follow the hull ribs.
        int n = small ? 8 : 15;
        for (float side : {-1.f, 1.f}) {
            auto rails = [&](F p, F q) {
                rod(p + U * railTop, q + U * railTop, .035f, steel);
                if (detail) {
                    rod(p, q, .024f, steel);
                    rod(p + U * .52f, q + U * .52f, .018f, chrome);
                    rod(p, p + U * railTop, .034f, steel);
                }
            };
            auto at = [&](float x) { return F{x, h, side * (beamAt(s, abs(x)) - .14f)}; };
            float x0 = -a + .10f, x1 = a - .10f;
            for (int j = 0; j < n; ++j) {
                float l = x0 + 2 * x1 * j / n, r = x0 + 2 * x1 * (j + 1) / n;
                if (side > 0 && r > s.bridge - .91f && l < s.bridge + .91f) {
                    if (l < s.bridge - .91f)
                        rails(at(l), at(s.bridge - .91f));
                    if (r > s.bridge + .91f)
                        rails(at(s.bridge + .91f), at(r));
                } else
                    rails(at(l), at(r));
            }
            F p = at(side * x1), q = p * F(1, 1, -1);
            rails(p, q);
            rod(q, q + U * railTop, .033f, steel);
            if (detail)
                ring(at(-a * .4f) + Z * (side * .124f) + U * .635f, side);
        }
        const float z0 = s.entry(), z1 = s.reach(), length = z1 - z0, lift = s.quay() - h;
        F o{s.bridge, (h + s.quay()) * .5f - .046f, (z1 + z0) * .5f};
        const auto rotation = turn(-atan2f(lift, length), X);
        m.box(o, {1.71f, .15f, hypotf(length, lift)}, oak, 0, rotation);
        box({s.bridge, s.quay() - .036f, z1 + .106f}, {1.826, .103, .623}, slate);
        box({s.bridge, s.quay() + .028f, z1 + .162f}, {1.83, .033, .53}, steel);
        if (detail) {
            for (int j = 0; j < 4; ++j)
                box({s.bridge, s.quay() + .048f, z1 - .017f + .112f * j}, {1.722, .014, .026}, chrome);
        }
        if (detail) {
            int planks = int(length * 4.9f);
            for (int j = 1; j < planks; ++j) {
                float u = float(j) / planks;
                F p{s.bridge, h + lift * u + .038f, z0 + u * length};
                m.box(p, {1.685, .018, .028}, mahogany, 0, rotation);
            }
        }
        for (float side : {-1.f, 1.f}) {
            F p{s.bridge + side * .79f, h + .01f, z0}, q{s.bridge + side * .79f, s.quay() + .01f, z1};
            rod(p + U, q + U, .049f, steel);
            rod(p + U * .48f, q + U * .48f, .028f, steel);
            for (int j = 0; j < 5; ++j) {
                F v = glm::mix(p, q, j * .25f);
                rod(v, v + U, .038f, steel);
            }
            F bollard = s.bollard(side);
            m.disk(bollard + U * .114f, .15, .46, tar, 10);
            m.disk(bollard + U * .342f, .206, .078, tar, 10);
            F cleat = s.cleat(side);
            m.disk(cleat + U * .12f, .119, .243, steel, 9);
            F last = s.rope(side, 0);
            for (int j = 1; j <= 8; j++) {
                float u = j * .125f;
                F v = s.rope(side, u);
                rod(last, v, .043f, mahogany);
                last = v;
            }
        }
    }
    void terrace() {
        // Dark fascia, lighter oak nose along the upper edge of the pontoon.
        box({0, h - .233f, 0}, {2 * a, .294f, 2 * b}, mahogany);
        box({0, h - .043f, 0}, {2 * a, .086f, 2 * b}, oak);
        plank({0, h + .009f, 0}, 2 * a, 2 * b, 39);
        const float x = kioskX, z = kioskZ, w = 3.8f;
        box({x, t - .10f, z}, {8.08, .22, 3.54}, petrol);
        box({x, h + 1.39f, z + 1.53f}, {2 * w, 2.78, .16}, petrol);
        box({x, h + .47f, -.462f}, {7.83, .94, .73}, petrol);
        box({x, h + 1.005f, -.484f}, {7.99, .133, .854}, oak);
        for (float side : {-1.f, 1.f}) {
            float u = x + side * w;
            box({u, h + 1.36f, z}, {.144f, 2.72f, 3.13f}, petrol);
            box({u + side * .083f, h + 1.5f, z}, {.035f, 1.94f, 2.69f}, glass, 1);
            for (int j = 0; j < 3; ++j)
                box({u + side * .114f, h + 1.5f, z + (j - 1) * .86f}, {.06f, 1.94f, .054f}, brass);
        }
        for (int i = 0; i < 24; i++) {
            F tone = (i % 2) ? (id == 8 ? F(.083,.358,.305) : rouge) : chalk;
            float u = x + (i - 11.5f) * .346f;
            m.box({u, t - .386f, -.98f}, {.346, .057, 1.79}, tone, 0, turn(-.245f, X));
            box({u, t - .704f, -1.846f}, {.346, .241, .052}, tone);
            if (detail)
                box({u, h + .48f, -.84f}, {.046, .92, .035}, mahogany);
        }
        box({x, t + .246f, -.27f}, {6.82, .64, .15}, petrol);
        if (detail) {
            label({x, t + .246f, -.351f}, -1, id == 8 ? U"LA HALTE   CAFÉ" : U"LA RIVE   CAFÉ - BAR", .391f, 6.42f, ivory);
            for (float q : {-2.f, 2.f}) {
                box({x + q, h + 1.894f, z + 1.38f}, {3.11, 1.46, .125}, tar);
                label({x + q, h + 2.294f, z + 1.309f}, -1, q > 0 ? U"MENU DU JOUR" : U"BOISSONS", .172f,
                      2.63f);
                label({x + q, h + 1.944f, z + 1.309f}, -1, q > 0 ? U"TARTINE   9" : U"CITRONNADE   4", .139f,
                      2.42f);
                label({x + q, h + 1.644f, z + 1.309f}, -1, q > 0 ? U"GLACE    5" : U"CAFÉ    2", .139f,
                      2.42f);
                box({x + q, h + 1.165f, z + 1.18f}, {3.22, .093, .37}, mahogany);
                for (int j = 0; j < 6; ++j) {
                    F p{x + q - .64f + .228f * j, h + 1.074f, -.47f};
                    F c = j % 3 == 0 ? petrol : j % 3 == 1 ? rouge : brass;
                    rod(p, p + U * .235f, .077f, c, 8, 1);
                    rod(p + U * .236f, p + U * .33f, .034f, c, 8, 1);
                    m.disk(p + U * .121f, .079f, .119f, chalk, 8);
                }
            }
        }
        for (float side : {-1.f, 1.f}) {
            F p{-a + .32f, h, side * (b - .24f)}, q{a - .32f, h, side * (b - .24f)};
            rod(p, p + U * 3.46f, .047f);
            rod(q, q + U * 3.46f, .047f);
            F r = glm::mix(p, q, .492f);
            rod(r, r + U * 3.46f, .047f);
            festoon(p + U * 3.42f, r + U * 3.42f, .606f, 13);
            festoon(r + U * 3.42f, q + U * 3.42f, .606f, 13);
        }
        plants({7.8f, h, 3.42f}, 3.99f, 288);
        plants({2.42f, h, 3.42f}, 5.7f, 138);
        plants({6.2f, h, -3.46f}, 5.7f, 442);
        plants({-7.5f, h, -3.31f}, 3.9f, 241);
        F o{-1.86f, h + .595f, -2.36f};
        for (float side : {-1.f, 1.f}) {
            m.box(o + Z * (.202f * side), {.856, 1.22, .060}, oak, 0, turn(-side * .287f, X));
            m.box(o + Z * (.249f * side), {.758, 1.034, .046}, tar, 0, turn(-side * .287f, X));
        }
        if (detail)
            for (int j = 0; j < 3; j++)
                label(o + F(0, .27f - .24f * j, -.22f - .072f * j), -1,
                      j == 0   ? U"PLAT"
                      : j == 1 ? U"DU JOUR"
                               : U"14",
                      .116f, .699f);
    }
#include "quais_scene.inc"
    Mesh build(bool eveningOnly=false) {
        if(eveningOnly)evening();
        else if(s.kiosk())terrace();
        else{
            boat();
            if(concert(id))stage();
        }
        return finish();
    }
    Mesh finish() {
        const auto basis = s.basis();
        for (auto &v : m.v) {
            v.p = s.origin + basis * v.p;
            v.n = basis * v.n;
        }
        return std::move(m);
    }
};
// A separate skin keeps daylight and blue hour from duplicating the whole
// superstructure in RAM. Day and night use the same draw and depth passes.
inline const Mesh &hullSkin(unsigned id, unsigned lod, bool evening) {
    static const auto skins = [] {
        std::array<std::array<Mesh, 5>, sites.size()> all;
        for (unsigned i = 0; i < sites.size(); ++i) {
            if (sites[i].kiosk())
                continue;
            for (unsigned j = 0; j < (sites[i].launch() ? 1u : 5u); ++j) {
                Builder shell(i, (j + 1) / 2);
                shell.plating(j && j % 2 == 0);
                all[i][j] = shell.finish();
            }
        }
        return all;
    }();
    return skins.at(id).at(!lod || sites[id].launch() ? 0 : lod * 2 - 1 + evening);
}
// Three immutable meshes per berth. Build this cache on the first approach,
// never regenerate the shop lettering or the shape of the hull per frame.
inline const Mesh &cached(unsigned id, unsigned lod) {
    static const auto store = [] {
        std::array<std::array<Mesh, 3>, sites.size()> all;
        for (unsigned i = 0; i < sites.size(); ++i)
            for (unsigned j = 0; j < 3; ++j)
                all[i][j] = Builder(i, j).build();
        return all;
    }();
    return store.at(id).at(lod);
}
inline const Mesh &nightLights(unsigned id, unsigned lod) {
    static const auto lights=[]{
        std::array<std::array<Mesh,2>,sites.size()> all;
        for(unsigned i=0;i<sites.size();++i) if(!sites[i].launch())
            for(unsigned j=0;j<2;++j)all[i][j]=Builder(i,j).build(true);
        return all;
    }();
    return lights.at(id).at(lod!=0);
}
#include "quais_equipage_render.inc"
inline unsigned append(Mesh &mesh, F eye, double elapsed, int weather, int quality,
                       const paris_walk::Aircraft &drone, int light=1, ActorRange *moored=nullptr) {
    unsigned count = 0;
    constexpr float fullDetail = 54.f;
    float nearest = fullDetail;
    if (moored)
        *moored = {0, 0};
    for (unsigned i = 0; i < sites.size(); ++i) {
        auto &s = sites[i];
        float d = glm::distance(eye, s.origin);
        if (d > 470.f)
            continue;
        int lod = d < fullDetail ? 2 : d < 145.f ? 1 : 0;
        auto copyPart=[&](const Mesh &part){
            unsigned base = mesh.v.size();
            mesh.v.insert(mesh.v.end(), part.v.begin(), part.v.end());
            for (unsigned j : part.idx)
                mesh.idx.push_back(base + j);
        };
        const unsigned first = unsigned(mesh.idx.size());
        if (!s.kiosk())
            copyPart(hullSkin(i, lod, light == 2));
        copyPart(cached(i,lod));
        // Reuse the full-detail hull, deck and cabin in the depth pass.
        // Keep the original openings. No crew, evening lights or terrace.
        if (moored && !s.kiosk() && d < nearest) {
            nearest = d;
            *moored = {first, unsigned(mesh.idx.size())};
        }
        if(light==2&&!s.launch()&&d<274.f)copyPart(nightLights(i,lod));
        if(!s.kiosk()&&!s.launch()&&d<110.f)
            drawCrew(mesh,s,i,eye,elapsed,quality,weather);
        count += !s.kiosk();
        if (s.kiosk() && d < 80.f) {
            for (int j = 0; j < 2; j++) {
                unsigned seed = 2976 + 157 * j;
                paris_walk::Place p{s.at({kioskX + (j ? -3.27f : .23f), s.deck, .355f}), -s.towardBank(), {}};
                p.manner.moving = 0;
                paris_walk::inflect(p.manner, seed, elapsed);
                p.manner.gesture = .46f + .32f * sinf(.72f * float(elapsed) + j * 3.27f);
                paris_walk::drawWalker(mesh, eye, p, 85.f, 0., seed, weather, quality, true, drone);
            }
        }
    }
    return count;
}
} // namespace ik::quais_ports
