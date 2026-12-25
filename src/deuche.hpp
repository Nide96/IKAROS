#pragma once
#include "paris_transport.hpp"

// A single tourist car modelled from the side-view reference. +Z is the
// bonnet. Both LODs share their silhouettes, livery, axles and light sockets.
namespace ik::deuche {
constexpr F shell{.945f, .923f, .839f}, blue{.025f, .265f, .78f}, cherry{.896f, .033f, .054f};
constexpr F seal{.058f, .053f, .049f}, metal{.718f, .737f, .742f}, pane{.123f, .18f, .205f};
constexpr float paint = 4;
struct Body {
    Mesh m;
    bool high;
    explicit Body(bool detail) : high(detail) {}

    static F flag(float z) {
        return glm::mix(glm::mix(cherry, shell, float(sm(-.69, .0, z))), blue, float(sm(-.04, .81, z)));
    }
    void face(F a, F b, F c, F d, F out, F col, float mat = paint) {
        transport::Panel{a, b, c, d}.fill(m, out, col, mat);
    }
    void tube(F a, F b, float radius, F colour, int segments = 5, float mat = paint) {
        m.tubeBetween(a, b, radius, colour, segments, mat);
    }
    // Sweep a compound curve. Differentiate on the surface so the specular
    // highlight follows the rolled bonnet, fabric roof and wheel arches.
    void loft(int along, int across, F outside, auto point, auto colour, float mat = paint) {
        const unsigned stride = across + 1;
        auto tangent = [&](float u, float v, float du, float dv) {
            return point(std::min(u + du, 1.f), std::min(v + dv, 1.f)) -
                   point(std::max(u - du, 0.f), std::max(v - dv, 0.f));
        };
        bool reverse = false;
        for (int i = 0; i <= along; ++i) {
            float u = float(i) / along;
            for (int j = 0; j <= across; ++j) {
                float v = float(j) / across;
                F a = tangent(u, v, .02f, 0), b = tangent(u, v, 0, .02f);
                F n = glm::normalize(glm::cross(a, b));
                if (!i && !j)
                    reverse = glm::dot(n, outside) < 0.f;
                const unsigned k = m.add(point(u, v), reverse ? -n : n, colour(u, v), mat);
                if (!i || !j)
                    continue;
                unsigned p = k - stride - 1, r = k - 1, t = k - stride;
                if (reverse)
                    std::swap(r, t);
                m.face(p, r, k);
                m.face(p, k, t);
            }
        }
    }
    // z, height of the roof gutter. A rolled shoulder turns the roof into
    // the sloped back and ends at the windscreen above the front doors.
    static constexpr F2 curve[] = {{-1.83, -.34},  {-1.72, -.036}, {-1.51, .273}, {-1.30, .489},
                                   {-1.079, .633}, {-.838, .71},   {-.55, .744},  {-.06, .75},
                                   {.28, .725},    {.48, .681},    {.565, .615},  {.856, .162}};
    static F2 roof(float u) {
        float a = u * float(std::size(curve) - 1);
        auto k = std::min(size_t(a), std::size(curve) - 2);
        return glm::mix(curve[k], curve[k + 1], a - float(k));
    }
    static F side(float s, float z, float y, float offset = 0.f) {
        return {s * (.648f - .153f * std::max(0.f, y - .143f) - .104f * std::max(-.15f - y, 0.f) + offset), y,
                z};
    }
    void glass(float s, std::initializer_list<F2> outline) {
        F2 centre(0);
        for (F2 p : outline)
            centre += p;
        centre /= float(outline.size());
        auto at = [&](F2 p, float inset) { return side(s, p.x, p.y, .008f + inset); };
        // Ease the corners without moving the pillars or thinning the seal.
        std::vector<F2> rim;
        auto corner = [&](int i) { return outline.begin()[(i + outline.size()) % outline.size()]; };
        for (int i = 0; i < int(outline.size()); i++) {
            auto p = corner(i);
            if (high) {
                rim.push_back(glm::mix(p, corner(i - 1), .19f));
                rim.push_back(glm::mix(p, .5f * (corner(i - 1) + corner(i + 1)), .095f));
                rim.push_back(glm::mix(p, corner(i + 1), .19f));
            } else
                rim.push_back(p);
        }
        F2 a = rim.back();
        for (F2 b : rim) {
            F2 c = glm::mix(b, centre, .074f), d = glm::mix(a, centre, .074f);
            if (high)
                face(at(a, 0), at(b, 0), at(c, .002f), at(d, .002f), s * X, seal, 0);
            else {
                c = b;
                d = a;
            }
            F p = at(centre, .005f), q = at(d, .002f), r = at(c, .002f);
            if (glm::dot(glm::cross(q - p, r - p), s * X) < 0)
                std::swap(q, r);
            m.tri(p, q, r, pane, high ? transport::sideGlass : 1.f);
            a = b;
        }
    }
    void cabin() {
        m.box({0, -.415, -.143}, {1.053, .125, 3.349}, seal);
        const int steps = std::size(curve) - 1;
        auto deck = [&](float u, float v) {
            F2 top = roof(u);
            float z = top.x, y = top.y;
            float across = 2.f * v - 1.f;
            return F(across * side(1, z, y).x, y + .055f * (1.f - across * across), z);
        };
        // One true windscreen panel and one rear pane. Leave a painted rim
        // around both and a warm canvas insert between the roof rails.
        loft(steps, high ? 10 : 4, U, deck, [](float u, float v) {
            return u > .42f && u < .88f && v > .08f && v < .92f ? shell * .947f : shell;
        });
        auto wind = [&](int i, int count) {
            auto patch = [&](float u, float v) {
                float at = (i + count * std::lerp(.071f, .934f, u)) / steps;
                float cross = std::lerp(.082f, .918f, v);
                return deck(at, cross) + .012f * U + (i == 10 ? .014f : -.014f) * Z;
            };
            loft(
                count, high ? 8 : 4, U, patch, [](float, float) { return pane; },
                high ? transport::screenGlass : 1.f);
            if (!high)
                return;
            for (float b : {0.f, 1.f}) {
                for (int j = 0; j < 8; j++)
                    tube(patch(b, j / 8.f), patch(b, (j + 1) / 8.f), .01f, seal, 4, 0);
                tube(patch(0, b), patch(1, b), .016f, seal, 4, 0);
            }
        };
        wind(10, 1);
        wind(2, 2);
        // Recessed plate, handle and folded edge of the boot. Leave the
        // plate blank rather than reproduce a car registration.
        auto hatch = [&](float h, float v) { return deck(h / steps, v) - .009f * Z; };
        F tl = hatch(.9f, .32f), tr = hatch(.9f, .68f);
        F bl = hatch(.50f, .32f), br = hatch(.50f, .68f);
        face(bl, br, tr, tl, -Z, seal, 0);
        if (high) {
            tube(tl, tr, .009f, metal);
            tube(bl, br, .006f, metal);
            for (float v : {.105f, .895f}) {
                tube(hatch(.16f, v), hatch(1.f, v), .006f, seal, 4, 0);
                tube(hatch(1.f, v), hatch(2.f, v), .006f, seal, 4, 0);
            }
            for (int j = 0; j < 8; ++j) {
                float a = .105f + .79f * j / 8, b = .105f + .79f * (j + 1) / 8;
                tube(hatch(2.f, a), hatch(2.f, b), .011f, metal);
                tube(hatch(.16f, a), hatch(.16f, b), .006f, seal, 4, 0);
            }
            F handle = hatch(1.48f, .5f);
            tube(handle, handle - .041f * Z, .022f, metal, 8);
            tube(handle - .041f * Z - .084f * X, handle - .041f * Z + .084f * X, .015f, metal, 8);
        }
        if (high)
            for (float w : {.15f, .56f})
                tube(deck(.991f, w) + .026f * Z, deck(.959f, w + .21f) + .031f * Z, .008f, seal, 4, 0);
        for (float s : {-1.f, 1.f}) {
            for (int i = 1; i <= steps; i++) {
                float a = curve[i - 1].x, b = curve[i - 1].y;
                float z = curve[i].x, y = curve[i].y;
                auto point = [&](float x, float h) { return side(s, x, h); };
                // A step in the waistline follows the rear slope.
                float h0 = std::min(.142f, b - .003f), h1 = std::min(.142f, y - .003f);
                auto panel = [&](float h, float k) {
                    unsigned j = m.add(point(a, h), s * X, flag(a), paint);
                    m.add(point(z, k), s * X, flag(z), paint);
                    m.add(point(z, h1), s * X, flag(z), paint);
                    m.add(point(a, h0), s * X, flag(a), paint);
                    if (s < 0) {
                        m.face(j, j + 1, j + 2);
                        m.face(j, j + 2, j + 3);
                    } else {
                        m.face(j, j + 2, j + 1);
                        m.face(j, j + 3, j + 2);
                    }
                };
                panel(-.445f, -.445f);
                face(point(a, h0), point(z, h1), point(z, y), point(a, b), s * X, shell);
                if (high && i >= 3)
                    tube(point(a, b), point(z, y), .012f, metal);
            }
            glass(s, {{-.776, .209},
                      {-.746, .192},
                      {-.083, .192},
                      {-.045, .23},
                      {-.045, .631},
                      {-.086, .672},
                      {-.27, .672},
                      {-.404, .634},
                      {-.534, .562},
                      {-.663, .457},
                      {-.754, .322}});
            glass(s, {{.014, .623},
                      {.01, .231},
                      {.053, .193},
                      {.717, .193},
                      {.754, .215},
                      {.748, .293},
                      {.536, .572},
                      {.445, .616},
                      {.303, .654},
                      {.065, .666}});
            glass(s, {{-1.375, .211},
                      {-1.31, .189},
                      {-.936, .19},
                      {-.878, .226},
                      {-.797, .516},
                      {-.802, .567},
                      {-.85, .593},
                      {-.954, .574},
                      {-1.088, .512},
                      {-1.257, .393},
                      {-1.37, .282}});
            if (!high)
                continue;
            auto at = [&](float z, float h) { return side(s, z, h, .016f); };
            // Rolled edges, gutter, split front window and wing mirror.
            for (auto hinge : {F2(-.83, .24), F2(-.016, .724), F2(.807, .231)}) {
                float z = hinge.x, top = hinge.y;
                tube(at(z, -.429), at(z, .141), .012f, seal, 5, 0);
                tube(at(z, .142), at(z, top), .012f, metal);
                tube(at(z + .032, .096), at(z + .116, .096), .015f, metal, 7);
            }
            tube(at(-.832, .14), at(.831, .14), .010f, metal);
            tube(at(.019, .431), at(.639, .431), .007f, metal);
            tube(at(-.716, -.441), at(.80, -.441), .026f, metal, 6);
            F p = at(.787, .207) + .050f * s * X + .093f * U;
            tube(at(.784, .158), p, .008f, metal);
            tube(p, p + .017f * Z, .044f, metal, 10);
            // Rings securing the rear canvas and a short front hinge.
            for (float h : {-.284f, .018f})
                tube(at(.818, h), at(.818, h + .055f), .011f, metal);
            lettering(s);
        }
        face(side(-1, -1.83, -.442), side(1, -1.83, -.442), side(1, -1.83, -.34), side(-1, -1.83, -.34), -Z,
             cherry);
    }
    // Fine cream lettering on the two doors. Stroke coordinates are on a
    // 3 x 5 grid, with two weights matching the side-view reference.
    void lettering(float s) {
        auto word = [&](std::string_view text, float start, float weight) {
            for (char letter : text) {
                std::string_view path;
                switch (letter) {
                case 'A':
                    path = "719 36";
                    break;
                case 'P':
                    path = "70263";
                    break;
                case 'R':
                    path = "70263 49";
                    break;
                case 'I':
                    path = "18";
                    break;
                case 'S':
                    path = "2103456987";
                    break;
                case 'U':
                    path = "0378962";
                    break;
                case 'T':
                    path = "02 18";
                    break;
                case 'H':
                    path = "07 29 36";
                    break;
                case 'E':
                    path = "2079 36";
                    break;
                case 'N':
                    path = "7092";
                    break;
                case 'C':
                    path = "2103789";
                    break;
                }
                constexpr F2 grid[] = {{0, 1},    {.5, 1}, {1, 1}, {0, .5}, {.36, .5},
                                       {.64, .5}, {1, .5}, {0, 0}, {.5, 0}, {1, 0}};
                auto at = [&](F2 p) {
                    float z = -s * (start + p.x * .048f);
                    return side(s, z, -.139f + .075f * p.y, .006f);
                };
                char last = ' ';
                for (char ch : path) {
                    if (last != ' ' && ch != ' ') {
                        F2 a = grid[last - '0'], b = grid[ch - '0'],
                           h = glm::normalize((b - a) * F2(.048, .075));
                        F2 d = F2(-h.y, h.x) * weight / F2(.048, .075);
                        face(at(a - d), at(a + d), at(b + d), at(b - d), s * X, F(1.f), 0);
                    }
                    last = ch;
                }
                start += .067f;
            }
        };
        word("PARIS", -.387f, .0036f);
        word("AUTHENTIC", .069f, .0062f);
    }

    void wheel(float s, float dir) {
        const F hub(s * .63f, -.47f, dir * 1.2f), outward = s * X;
        const float mat = high ? (dir > 0 ? 6.25f : 7.25f) : 0.f;
        const int seg = high ? 20 : 9;
        F cap = hub + .061f * outward;
        tube(hub - .066f * outward, cap, .317f, transport::rubber, seg, mat);
        if (!high) {
            tube(cap, cap + .008f * outward, .208f, shell, 9);
            return;
        }
        m.band(cap + .002f * outward, U, s * Z, .185f, .228f, shell, mat, seg);
        m.tubeBetween(cap + .002f * outward, cap + .017f * outward, .175f, metal, seg, mat, .14f);
        m.tubeBetween(cap + .017f * outward, cap + .029f * outward, .14f, chrome, seg, mat, .087f);
        tube(cap + .029f * outward, cap + .037f * outward, .087f, metal, 12, mat);
        for (int i = 0; i < 3; i++) {
            F p = cap + .041f * outward + .062f * (turn(i * 2.f * float(pi) / 3, outward) * U);
            tube(p - .006f * outward, p, .011f, seal, 5, mat);
        }
    }

    void wings(float s) {
        F out = s * X;
        // The rear wing is a deep, flowing skirt covering the upper half
        // of the wheel. The front one is separate from the narrower hood.
        auto skirt = [&](float u, float v) {
            float top = std::max(0.f, std::sin(float(pi) * u));
            float z = -1.829f + 1.153f * u - .128f * top * v;
            float y = -.447f - .073f * std::sin(float(pi) * u) + (.031f + .615f * std::pow(top, .77f)) * v;
            float bulge = .066f * std::sin(.5f * float(pi) * (1.f - v));
            return F(s * (.636f + bulge + .041f * top), y, z);
        };
        loft(high ? 18 : 7, high ? 4 : 2, out, skirt,
             [](float u, float v) { return cherry * (.859f + .139f * v + .05f * u); });
        // Rear rolled lip and fender bead.
        if (high)
            for (int j = 0; j < 14; j++) {
                tube(skirt(j / 14.f, 1), skirt((j + 1) / 14.f, 1), .01f, cherry);
                tube(skirt(j / 14.f, 0), skirt((j + 1) / 14.f, 0), .006f, metal, 4);
            }
        auto fender = [&](float u, float v) {
            float a = std::lerp(-.036f, float(pi) + .038f, u);
            float w = std::sqrt(std::max(0.f, v));
            float z = 1.20f + (.357f + .185f * v) * std::cos(a);
            float y = -.454f + (.356f + .197f * v) * std::sin(a);
            float x = .727f + .022f * std::sin(v * float(pi)) - .146f * w * v;
            return F(s * x, y, z);
        };
        loft(high ? 18 : 8, high ? 4 : 2, out, fender, [](float, float) { return shell; });
        auto top = [&](float u, float v) {
            F p = fender(u, 1.f);
            return glm::mix(p, F(s * (.366f + .059f * u), p.y + .074f, p.z), v);
        };
        loft(high ? 18 : 8, 1, Z, top, [](float, float) { return shell * .975f; });
        auto inner = [&](float u, float v) {
            F p = fender(u, 0);
            return glm::mix(p, F(s * .46f, p.y, p.z), v);
        };
        loft(high ? 14 : 7, 1, -Z, inner, [](float, float) { return seal; }, 0);
        if (high)
            for (int j = 0; j < 16; j++)
                tube(fender(j / 16.f, 0), fender((j + 1) / 16.f, 0), .008f, shell, 4);
        wheel(s, 1);
        wheel(s, -1);
    }
    void nose() {
        // Gently crowned, ribbed bonnet. The windscreen starts at z=.856.
        auto hood = [](float u, float v) {
            float d = 2 * v - 1, r = std::sqrt(std::max(0.f, 1.f - d * d));
            return F((.636f - .292f * std::pow(u, .72f)) * d,
                     .158f - .033f * u - .176f * std::pow(u, 3.f) + (.067f + .014f * u) * r,
                     .855f + .887f * u);
        };
        loft(high ? 10 : 4, high ? 12 : 4, U, hood, [](float, float) { return shell; });
        for (float s : {-1.f, 1.f}) {
            auto cheek = [&](float u, float v) {
                F p = hood(u, .5f + .5f * s);
                return glm::mix(p, F(p.x * .953f, -.431f, p.z), v);
            };
            loft(high ? 10 : 4, 1, s * X, cheek, [](float, float v) { return blue * (1.f - .16f * v); });
            if (high) {
                for (int j = 0; j < 8; j++) {
                    float a = j / 8.f, b = (j + 1) / 8.f;
                    tube(hood(a, .5f + .22f * s), hood(b, .5f + .22f * s), .009f, shell);
                    tube(hood(a, .5f + .50f * s), hood(b, .5f + .50f * s), .006f, metal);
                }
                for (int j = 0; j < 6; ++j) {
                    F p = cheek(.08f + .024f * j, .15f) + s * .011f * X;
                    tube(p, p - .058f * U, .005f, blue * .44f, 4, 0);
                }
            }
        }
        auto grille = [&](float u, float v) {
            return F((u * 2.f - 1.f) * (.328f - .088f * v), .014f - .42f * v, 1.744f + .06f * v);
        };
        face(grille(0, 0), grille(1, 0), grille(1, 1), grille(0, 1), Z, seal, 0);
        for (float s : {0.f, 1.f}) {
            tube(grille(s, 0), grille(s, 1), .016f, metal);
            tube(grille(0, s), grille(1, s), .016f, metal);
        }
        if (high) {
            for (int j = 1; j < 10; j++)
                tube(grille(.018f, .1f * j), grille(.982f, .1f * j), .006f, chrome, 4);
            for (float b : {.31f, .49f})
                for (float s : {-1.f, 1.f})
                    tube(grille(.5f, b) + .018f * Z, grille(.5f + .28f * s, b + .156f) + .018f * Z, .016f,
                         shell, 5);
        }
        for (float s : {-1.f, 1.f}) {
            F bulb(s * .495f, -.045f, 1.67f);
            tube(bulb - .13f * U - .088f * Z, bulb - .071f * Z, .023f, metal);
            m.tubeBetween(bulb - .158f * Z, bulb, .031f, metal, high ? 12 : 6, paint, .092f);
            tube(bulb, bulb + .008f * Z, .081f, transport::lamp, high ? 12 : 6, 2);
            F tail(s * .54f, -.271f, -1.852f);
            tube(tail + .084f * Z, tail, .063f, metal, 8);
            tube(tail, tail - .011f * Z, .053f, transport::tail, 8, 3);
            if (high)
                for (F p : {tail + .096f * U + .037f * Z, bulb + s * .151f * X - .154f * U}) {
                    F direction = p.z < 0.f ? -Z : Z;
                    tube(p - .086f * direction, p, .037f, metal, 7);
                    tube(p, p + .006f * direction, .03f, amber, 7, 2.25f);
                }
        }
        for (float s : {-1.f, 1.f}) {
            F p(0, -.415f, 1.862f * s);
            m.box(p, {1.362f, .071f, .082f}, metal, paint);
            if (high)
                for (float w : {-1.f, 1.f}) {
                    m.box(p + .494f * w * X, {.064f, .132f, .102f}, seal);
                    m.box(p + .303f * w * X - .136f * s * Z, {.049f, .052f, .221f}, chrome, paint);
                }
        }
    }
    Mesh build() {
        cabin();
        for (float s : {-1.f, 1.f})
            wings(s);
        nose();
        transport::finish(m);
        return std::move(m);
    }
};
inline Mesh car(bool detailed) {
    return Body(detailed).build();
}
} // namespace ik::deuche
