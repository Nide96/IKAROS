#pragma once
#include "rail.hpp"
#include "mesh.hpp"
#include <string_view>

namespace ik::rail {
// Each stock has a trailer, a driving car and a sliding door leaf. Each
// comes in two LODs in ParisActivity::groups. No coach is rebuilt in flight.
constexpr int models = 4 * 3;
namespace detail {
struct Livery {
    F paint, stripe, door, roof;
};
constexpr Livery paint(Stock type) {
    if (type == Stock::Express)
        return {{.823, .842, .85}, {.69, .057, .216}, {.22, .27, .33}, {.39, .44, .49}};
    if (type == Stock::M2)
        return {{.90, .92, .91}, {.018, .52, .45}, {.78, .837, .84}, {.34, .385, .417}};
    if (type == Stock::Regional)
        return {{.81, .858, .88}, {.14, .38, .68}, {.24, .65, .88}, {.33, .39, .49}};
    return {{.924, .936, .915}, {.033, .614, .549}, {.82, .88, .92}, {.31, .374, .415}};
}
constexpr F tyre{.091, .105, .122}, glass{.092, .19, .23}, glow{.46, .347, .198};
// Normalised coordinates on the curved front, used for the fixed bezels
// and for the live head/tail markers. Stays registered at either LOD.
inline F wind(Profile q, int section, float x, float y, float offset) {
    F p = glm::mix(nose(q, section), nose(q, section + 1), y);
    p.x *= x;
    return p + offset * Z;
}
struct Builder {
    Stock type;
    bool cab, fine;
    Profile q = profile(type);
    Livery c = paint(type);
    float h = q.top, w = q.width, a = -q.end(), b = q.end() - (cab ? q.cab : 0.), floor = q.floor;
    Mesh m{};

    // Vertical panel, in the local coordinates of a side of the car.
    void panel(float x, float z0, float z1, float lo, float hi, F col, int mat = 0) {
        if (x < 0.f)
            std::swap(z0, z1);
        m.quad({x, lo, z0}, {x, hi, z0}, {x, hi, z1}, {x, lo, z1}, col, mat);
    }
    // M2 passenger glass retains material 1 by day and in the depth pass.
    // The distant leaf has a single dark insert (material 0) instead of
    // separate gasket and glass. Keep its silhouette and vertex budget.
    static constexpr float m2Glass = .875f, m2Insert = .375f;
    // A clipped-corner glazing unit, with a drawn gasket left around it.
    void pane(float x, float l, float r, float low, float high, float cut, F col, float mat) {
        const float k = std::min(cut, (r - l) * .2f);
        const F n = copysignf(1.f, x) * X;
        const F pts[]{{x, low, l + k},  {x, low, r - k},  {x, low + k, r},  {x, high - k, r},
                      {x, high, r - k}, {x, high, l + k}, {x, high - k, l}, {x, low + k, l}};
        unsigned base = m.v.size();
        for (F p : pts) {
            // Bake the falloff from the strip light into the glazing.
            const float light = mat == 1 ? std::lerp(.69f, 1.31f, (p.y - low) / (high - low)) : 1.f;
            m.add(p, n, col * light, type == Stock::M2 && mat == 1 ? m2Glass : mat);
        }
        for (unsigned j = 1; j < 7; ++j)
            m.face(base, base + j, base + j + 1);
    }
    void leaf() {
        // Local +X always points out. Leaves are reused on both sides by
        // reversing their instance axis. No coincidence with the jambs.
        const float u = q.leaf * .5f - .009f;
        const float top = h * .805f, sill = h * .465f;
        m.quad({0, floor, -u}, {0, top, -u}, {0, top, u}, {0, floor, u}, c.door);
        // The narrow rubber seals meet at centre when the leaves close.
        // Occupants remain in the vestibule for the entire return journey.
        for (float j : {-1.f, 1.f})
            panel(0.f, j * u, j * (.5f * q.leaf), floor, top, tyre);
        pane(.009f, -u * .86f, u * .86f, sill, top - .095f, .07f, ink,
             type == Stock::M2 && !fine ? m2Insert : 0.f);
        if (!fine)
            return;
        pane(.015f, -u * .735f, u * .735f, sill + .042f, top - .137f, .046f, F(.29, .375, .385), 1);
        panel(.008f, -u, u, floor + .043f, floor + .083f, chrome, 4);
        panel(.010f, -u, u, floor + .19f, floor + .243f, c.stripe);
        panel(.012f, -u * .74f, u * .74f, top - .201f, top - .186f, glow, 2);
        for (float j : {-u, u}) {
            F p(0.f, floor, j);
            m.quad(p, p + U * (top - floor), p + U * (top - floor) - X * .017f, p - X * .017f, slate);
        }
        m.box({.012, sill - .174f, u * .57f}, {.018, .112, .076}, slate);
        pane(.023f, u * .57f - .022f, u * .57f + .022f, sill - .196f, sill - .152f, .009f, cyan, 2);
    }
    void windows(float s, float left, float right) {
        const float x = s * w, low = h * .438f, high = h * .782f;
        panel(x, left, right, floor - .16f, floor + .078f, c.roof);
        panel(x, left, right, floor + .078f, low - .186f, c.paint);
        panel(x, left, right, low - .186f, low, c.stripe);
        panel(x, left, right, low, high, ink);
        panel(x, left, right, high, .868f * h, c.paint);
        int n = fine ? max(1, int(std::round((right - left) / 1.77f))) : 1;
        const float pitch = (right - left) / n;
        for (int j = 0; j < n; ++j) {
            const float p = left + pitch * j + .091f, t = left + pitch * (j + 1) - .091f;
            const F tint = j % 4 == 2 ? F(.413, .436, .396) : F(.253, .373, .415);
            pane(x + .012f * s, p, t, low + .063f, high - .056f, .092f, tint, 1);
            if (!fine)
                continue;
            panel(x + .018f * s, p + .067f, t - .067f, high - .136f, high - .117f, glow, 2);
            if (t - p > .92f) {
                // Upholstered backs behind the sill, using the same eight
                // vertices as the old floating octagons.
                for (float pos : {.25f, .75f}) {
                    const float z = std::lerp(p, t, pos);
                    const float u = min(.198f, .25f * (t - p) - .097f);
                    const unsigned base = m.v.size();
                    for (float k : {-1.f, 1.f}) {
                        auto pt = [&](float side, float y, F tint) {
                            m.add({x + .018f * s, low + y, z + k * side * u}, s * X, tint, 1);
                        };
                        pt(1.f, .064f, ink);
                        pt(.98f, .183f, slate);
                        pt(.79f, .283f, F(.11, .16, .20));
                        pt(.64f, .304f, glm::mix(slate, c.stripe, .36f));
                    }
                    for (unsigned row = base; row < base + 3; ++row) {
                        m.face(row, row + 4, row + 5);
                        m.face(row, row + 5, row + 1);
                    }
                }
            }
        }
        if (fine) {
            panel(x + .011f * s, left, right, .838f * h, .852f * h, c.stripe);
            panel(x + .011f * s, left, right, floor + .052f, floor + .077f, chrome, 4);
        }
    }
    void vestibule(float s, float l, float r) {
        const float x = s * w, top = h * .805f, back = s * .048f;
        const float depth = back - x;
        const F cream(.394, .352, .269), trim(.246, .219, .172);
        panel(x, l, r, floor - .16f, floor, c.roof);
        panel(x, l, r, top, .868f * h, c.paint);
        // The recess flares behind the jamb to open a view across the
        // vestibule. Its light is local to the car, even under the sheds.
        const float flare = fine ? .35f : 0.f;
        panel(x + depth, l - flare, r + flare, floor, top, cream, 2);
        for (float z : {l, r}) {
            float edge = z == l ? -flare : flare;
            F p(x, floor, z), v = U * (top - floor), d = X * depth + Z * edge;
            m.quad(p, p + d, p + d + v, p + v, trim, 2);
            if (!fine)
                continue;
            // Separate each inset from the wall. The two previous decals
            // shared its exact plane and broke up at oblique angles.
            const F inward = z == l ? Z : -Z;
            auto inset = [&](float u0, float u1, float y, float height, float offset, F color) {
                F a = p + d * u0 + y * U + offset * inward, b = a + d * (u1 - u0);
                m.quad(a, b, b + height * U, a + height * U, color, 2);
            };
            const F line = .49f * c.stripe;
            inset(.21f, .91f, .17f, .39f, .006f, line);
            inset(.20f, .86f, 1.28f, .31f, .006f, F(.48, .47, .413));
            inset(.25f, .81f, 1.412f, .034f, .012f, line);
            for (float t : {.3f, .53f, .76f})
                inset(t - .024f, t + .024f, 1.397f, .064f, .018f, tyre);
            // A floor-to-ceiling pole and both exposed faces of the jamb.
            // Spend the hidden box faces on the route diagram and glazing.
            const unsigned base = m.v.size();
            for (unsigned i = 0; i < 5; ++i) {
                const F axis = radial(i * float(.4 * pi));
                const F foot = p - s * X * .147f + inward * .058f + .019f * axis;
                for (F pos : {foot, foot + v})
                    m.add(pos, axis, F(.49, .29, .061), 2);
            }
            for (unsigned i = 0; i < 5; ++i) {
                unsigned a = base + 2 * i, b = base + 2 * ((i + 1) % 5);
                m.face(a, a + 1, b);
                m.face(b, a + 1, b + 1);
            }
            F rim = p + inward * .018f + s * X * .002f;
            for (F u : {-inward * .036f, -s * X * .034f})
                m.quad(rim, rim + v, rim + v + u, rim + u, chrome, 4);
        }
        for (float y : {floor, top}) {
            F p(x, y, l), v = Z * (r - l), d = depth * X;
            m.quad(p, p + d - Z * flare, p + d + v + Z * flare, p + v,
                   y == floor ? F(.19, .168, .135) : cream, 2);
        }
        if (!fine)
            return;
        // Rear partition, route stripe, window, grab poles and luminous
        // threshold. The two sides never share a coplanar surface.
        panel(back + s * .02f, l + .029f, r - .029f, floor + .15f, top - .129f, F(.241, .251, .24), 2);
        const float middle = (l + r) * .5f;
        panel(back + s * .048f, middle - .012f, middle + .012f, floor + .15f, top - .129f, tyre, 2);
        for (float mid : {std::lerp(l, r, .26f), std::lerp(l, r, .74f)}) {
            const float u = (r - l) * .18f;
            pane(back + s * .028f, mid - u, mid + u, floor + .785f, top - .248f, .065f, ink, 2);
            pane(back + s * .037f, mid - u + .024f, mid + u - .024f, floor + .809f, top - .272f, .047f,
                 F(.237, .361, .415), 1);
            panel(back + s * .046f, mid - u + .065f, mid + u - .065f, top - .361f, top - .344f, glow, 2);
        }
        panel(back + s * .042f, l + .031f, r - .031f, floor + .393f, floor + .469f, c.stripe);
        // Run the fixture wall to wall. The two flared jambs cover its
        // ends and the ceiling already closes the top.
        const F light(.71, .63, .461);
        auto strip = [&](float u, float z) {
            return F(s * u, top - .0735f, z + copysignf(flare * (1.f - u / w) + .002f, z - middle));
        };
        m.quad(strip(.46f, l), strip(.46f, r), strip(.62f, r), strip(.62f, l), light, 2);
        for (float u : {.46f, .62f})
            panel(s * u, strip(u, l).z, strip(u, r).z, top - .0735f, top, cream, 2);
        for (float x0 : {.068f, .128f})
            m.quad({x - s * x0, floor + .008f, l}, {x - s * (x0 + .025f), floor + .008f, l},
                   {x - s * (x0 + .025f), floor + .008f, r}, {x - s * x0, floor + .008f, r},
                   F(.51, .349, .07), 2);
    }
    void side(float s) {
        const float x = s * w;
        float start = a;
        for (int i = 0; i < q.doors(); ++i) {
            float center = q.door(cab, i), l = center - q.leaf, r = center + q.leaf;
            windows(s, start, l);
            vestibule(s, l, r);
            start = r;
        }
        windows(s, start, b);
        auto roof = [&](float k, float y) { return F(x * k, h * y, a); };
        const F p = roof(1, .868f), t = roof(.88f, .966f), u = roof(.63f, 1.f);
        F span = Z * (b - a);
        m.quad(p, t, t + span, p + span, c.paint);
        m.quad(t, u, u + span, t + span, c.roof);
    }
    void face(int section, float l, float r, float low, float high, float depth, F col, int mat = 0) {
        auto p = [&](float x, float y) { return wind(q, section, x, y, depth); };
        m.quad(p(l, low), p(r, low), p(r, high), p(l, high), col, mat);
    }
    void cockpit() {
        const bool fast = type == Stock::Express, metro = type == Stock::Metro || type == Stock::M2;
        const F colors[]{
            c.roof, fast ? c.stripe : ink, metro ? c.stripe : fast ? c.paint : c.stripe, ink, ink, c.roof};
        for (int j = 0; j < 6; ++j)
            face(j, -1, 1, 0, 1, 0, colors[j]);
        const F rim[]{{w, floor - .16f, b}, {w, h * .264f, b}, {w, .438f * h - .186f, b},
                      {w, .438f * h, b},    {w, .868f * h, b}, {w * .88f, .966f * h, b},
                      {w * .63f, h, b}};
        // Ruled strips around a quadratic shoulder. A long tapered bonnet,
        // bulbous regional cab and blunt metro converge into different rims.
        auto section = [&](int j, float u, float s) {
            F p = rim[j], q1 = nose(q, j);
            F k = {p.x, std::lerp(p.y, q1.y, .54f), q1.z};
            F v = glm::mix(glm::mix(p, k, u), glm::mix(k, q1, u), u);
            v.x *= s;
            return v;
        };
        const int steps = fine ? 8 : 3;
        for (float sign : {-1.f, 1.f}) {
            for (int j = 0; j < 6; ++j) {
                for (int k = 0; k < steps; ++k) {
                    const float u = float(k) / steps, v = float(k + 1) / steps;
                    F p = section(j, u, sign), t = section(j + 1, u, sign);
                    F n = section(j, v, sign), z = section(j + 1, v, sign);
                    F color = colors[j];
                    int mat = 0;
                    if (j == 3) {
                        color = glass;
                        mat = 1;
                    }
                    if (j == 1 && !fast && k < steps / 2)
                        color = c.paint;
                    if (j == 4 && fast && k < steps / 2)
                        color = c.paint;
                    m.quad(p, t, z, n, color, mat);
                    if (fine && (j == 2 || j == 3)) {
                        const F off(.009f * sign, 0, .009f);
                        auto split = [&](float x, float y, F col) {
                            m.quad(glm::mix(p, t, x) + off, glm::mix(p, t, y) + off, glm::mix(n, z, y) + off,
                                   glm::mix(n, z, x) + off, col);
                        };
                        if (j == 2 && !fast)
                            split(.73f, .91f, fast ? c.stripe : ivory);
                        if (j == 3) {
                            split(.004f, .056f, ink);
                            split(.944f, .996f, ink);
                        }
                    }
                }
            }
            if (fine) {
                const F low = wind(q, 3, .64f * sign, .1f, .039f),
                        high = wind(q, 3, .24f * sign, .45f, .039f);
                m.quad(low, high, high + .023f * X, low + .023f * X, tyre);
                F span = wind(q, 3, .46f * sign, .37f, .04f) - wind(q, 3, .24f * sign, .45f, .04f);
                m.quad(high - .66f * span, high + .61f * span, high + .61f * span + .028f * U,
                       high - .66f * span + .028f * U, slate);
            }
            // The elliptic lamp housings remain dark on parked stock.
            for (int k = 0; k < (fast ? 2 : 1); ++k) {
                float u = fast ? .42f + k * .307f : .641f;
                float radius = fast ? .131f : .196f;
                F o = wind(q, 1, u * sign, .5f, .024f);
                const int segments = fine ? 12 : 6;
                for (int j = 0; j < segments; ++j) {
                    auto p = [&](int i) {
                        float a = float(2 * pi * i / segments);
                        return wind(q, 1, (u + radius * cosf(a)) * sign, .5f + .295f * sinf(a), .024f);
                    };
                    m.tri(o, p(j), p(j + 1), slate, 4);
                }
            }
        }
        // Fill the top and the undertray to the rounded boundary.
        for (int j : {0, 6}) {
            F middle = (F(0, rim[j].y, b) + F(0, nose(q, j).y, nose(q, j).z)) * .5f;
            F color = j == 6 ? c.roof : slate;
            for (float sign : {-1.f, 1.f})
                for (int k = 0; k < steps; ++k)
                    m.tri(middle, section(j, float(k) / steps, sign), section(j, float(k + 1) / steps, sign),
                          color);
            m.tri(middle, section(j, 0, -1), section(j, 0, 1), color);
            m.tri(middle, section(j, 1, -1), section(j, 1, 1), color);
        }
        face(3, -.974f, .974f, .032f, .949f, .016f, F(.164, .286, .337), 1);
        if (!fast && !metro)
            face(3, -.026f, .026f, .02f, .975f, .028f, ink);
        face(0, -.6f, .6f, .16f, .66f, .016f, tyre);
        face(4, -.823f, .823f, .038f, .942f, .019f, ink);
        if (fine) {
            for (int i = -2; i <= 2; ++i)
                face(0, -.50f, .50f, .41f + .076f * i, .437f + .076f * i, .034f, slate);
            if (!fast) {
                m.box({0, .492f, float(q.end()) - .202f}, {.38, .231, .591}, tyre);
                m.box({0, .566f, float(q.end()) - .322f}, {.41, .173, .474}, slate);
                m.box({0, .475f, float(q.end()) + .104f}, {.249, .121, .043}, chrome, 4);
            }
        }
    }
    void wheel(float s, float z) {
        const float rad = q.wheel;
        // Wider running tyres cover both elevated pairs, including the
        // 1.621 m modelled gauge at Bastille on the curved viaduct.
        const float tyreHalf = type == Stock::Metro ? .122f : .063f;
        const F mid((type == Stock::Metro ? .764f : .7175f) * s, rad, z);
        const F inner = mid - X * (tyreHalf * s), outer = mid + X * (tyreHalf * s);
        unsigned hub = m.add(outer, X * s, slate, 4);
        constexpr int edges = 12;
        for (int i = 0; i <= edges; ++i) {
            F v(0, rad * cosf(i * 2 * pi / edges), rad * sinf(i * 2 * pi / edges));
            const F n = v / rad;
            unsigned u = m.add(inner + v, n, tyre);
            m.add(outer + v, n, tyre);
            m.add(outer + v, X * s, chrome, 4);
            if (i) {
                m.face(u - 3, u, u + 1);
                m.face(u - 3, u + 1, u - 2);
                m.face(hub, u - 1, u + 2);
            }
        }
    }
    Mesh build(bool door) {
        if (door) {
            leaf();
            return std::move(m);
        }
        for (float s : {-1.f, 1.f})
            side(s);
        const float lower = floor - .16f;
        m.quad({-.63f * w, h, a}, {-.63f * w, h, b}, {.63f * w, h, b}, {.63f * w, h, a}, c.roof);
        m.quad({-w, lower, a}, {w, lower, a}, {w, lower, b}, {-w, lower, b}, slate);
        if (cab)
            cockpit();
        for (float z : {a, b}) {
            if (z == b && cab)
                continue;
            m.quad({-w, lower, z}, {w, lower, z}, {w, h * .868f, z}, {-w, h * .868f, z}, c.roof);
            m.quad({-w, h * .868f, z}, {w, h * .868f, z}, {w * .88f, h * .966f, z}, {-w * .88f, h * .966f, z},
                   c.roof);
            m.quad({-.88f * w, h * .966f, z}, {.88f * w, h * .966f, z}, {w * .63f, h, z}, {-w * .63f, h, z},
                   c.roof);
            m.box({0, h * .46f, z + copysignf(.12f, z)}, {1.36, h * .67f, .249}, tyre);
        }
        // Recessed bogies. Wheel axes have no relation to the road
        // vehicles' wheel pivots, so materials 6 and 7 are never used.
        for (float z : {-float(q.bogie()), float(q.bogie())}) {
            const float d = q.pitch * .053f;
            m.box({0, float(q.wheel) + .056f, z}, {1.92, .34, 2.f * d + .44f}, tyre);
            if (fine) {
                for (float s : {-1.f, 1.f}) {
                    wheel(s, z - d);
                    wheel(s, z + d);
                    m.box({.954f * s, float(q.wheel), z}, {.096, .137, 2.f * d + .25f}, slate);
                    for (float v : {z - d, z + d}) {
                        const F hub(1.015f * s, float(q.wheel), v);
                        m.band(hub, U, Z, .044f, .116f, chrome, 4, 10);
                        m.box(hub, {.063, .075, .075}, tyre);
                    }
                    // Raised skirt around the spring pack, above the hubs.
                    m.box({1.013f * s, float(q.wheel) + .091f, z}, {.045, .14, .53}, c.roof);
                }
            }
        }
        if (fine) {
            m.box({0, lower - .064f, 0}, {1.81, .247, q.pitch * .47f}, tyre);
            for (float sign : {-1.f, 1.f}) {
                float skirt = w * .92f * sign;
                panel(skirt, -q.bogie() * .67f, q.bogie() * .67f, lower - .139f, lower - .008f, c.roof);
                for (float v : {-1.f, 1.f})
                    panel(skirt + sign * .012f, v * 1.12f - .48f, v * 1.12f + .48f, lower - .121f,
                          lower - .041f, ink);
            }
            float mid = (a + b) * .5f;
            m.box({0, h + .075f, mid}, {1.31, .16, (b - a) * .32f}, slate);
            for (int j = -3; j <= 3; ++j)
                m.box({0, h + .159f, mid + j * (b - a) * .037f}, {1.15, .023, .082}, chrome, 4);
        }
        return std::move(m);
    }
};
} // namespace detail

inline Mesh model(int index) {
    const auto type = Stock(index / 6);
    return detail::Builder{type, index % 6 / 2 == 1, bool(index % 2)}.build(index % 6 / 2 == 2);
}

namespace detail {
// A three-by-five dot matrix with one octal digit per row. Merge the
// horizontal strokes so a lit sign costs at most a few dozen quads.
inline unsigned glyph(char c) {
    constexpr unsigned codes[]{025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227,
                               011152, 055655, 044447, 057755, 065555, 025552, 065644, 025573, 065655,
                               034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247};
    return c >= 'A' && c <= 'Z' ? codes[c - 'A'] : c == '1' ? 026227 : c == '2' ? 061247 : c == '5' ? 074616 : 0;
}
inline std::string_view destination(Site site, int sign) {
    switch (site) {
    case Site::Nord:
        return "NORD";
    case Site::Est:
        return "EST";
    case Site::Lazare:
        return "LAZARE";
    case Site::Montparnasse:
        return "MONTPAR";
    case Site::Austerlitz:
        return "AUSTER";
    case Site::Aerial:
        return sign == 1 ? "M5 ITALIE" : "M5 BOBIGNY";
    case Site::Count:
        return {};
    case Site::Lyon:
        return "LYON";
    case Site::Bastille:
        return sign == 1 ? "M1 EST" : "M1 OUEST";
    }
    return {};
}
inline void markers(Mesh &m, const Car &car, const Service &s, int head, float range) {
    const Profile q = profile(s.stock);
    auto point = [&](int section, float x, float y, float depth) {
        const F p = wind(q, section, x, y, depth);
        return F(car.at(p.x, p.y, p.z));
    };
    // The local front plane has constant longitudinal coordinate. Its
    // normal stays horizontal when the rail gradient shears the body.
    const F forward(car.axis.x, 0.f, car.axis.z);
    bool fast = s.stock == Stock::Express;
    const bool front = head == car.sign;
    for (float side : {-1.f, 1.f})
        for (int k = 0; k < (fast ? 2 : 1); ++k) {
            const float u = fast ? .42f + k * .307f : .641f;
            const float r = fast ? .104f : .156f;
            unsigned base = m.v.size();
            for (int j = 0; j < 8; ++j) {
                const float a = j * float(pi * .25);
                m.add(point(1, side * (u + r * cosf(a)), .5f + .222f * sinf(a), .039f), forward,
                      front ? F(.92, .86, .72) : F(.964, .043, .014), front ? 2 : 3);
            }
            for (unsigned j = 1; j < 7; ++j)
                m.face(base, base + j, base + j + 1);
        }
    if (range > 53.f)
        return;
    const auto text = s.stock == Stock::M2 ? std::string_view(head > 0 ? "M2 NATION" : "M2 DAUPHINE")
                     : s.track && head > 0 ? std::string_view("BERTHIER") : destination(s.site, head);
    const float w = min(.070f, 1.52f / float(text.size() * 4 - 1));
    float l = -.5f * (text.size() * 4 - 1) * w;
    for (char c : text) {
        const unsigned mask = glyph(c);
        for (int i = 0; i < 5; ++i) {
            const int row = (mask >> (3 * (4 - i))) & 7;
            for (int j = 0; j < 3; ++j) {
                if (!(row & (4 >> j)))
                    continue;
                int a = j;
                while (j + 1 < 3 && (row & (4 >> (j + 1))))
                    ++j;
                const float left = l + a * w, right = l + (j + .87f) * w;
                const float low = .19f + .129f * (4 - i), high = low + .11f;
                m.quad(point(4, left, low, .039f), point(4, right, low, .039f), point(4, right, high, .039f),
                       point(4, left, high, .039f), F(.74, .422, .075), 2);
            }
        }
        l += 4 * w;
    }
}
inline void step(Mesh &mesh, const Car &car, const Service &s, int side, double open, double z) {
    const Profile q = profile(s.stock);
    const double edge = stepX(s, open), left = q.width - .025;
    auto p = [&](double u, double y, double along) {
        const double x = std::lerp(left, edge, u);
        return F(car.at(side * x, stepHeight(s, open, x) + y, z + along));
    };
    auto strip = [&](double a, double b, double h, F color) {
        mesh.quad(p(a, h, -q.leaf), p(b, h, -q.leaf), p(b, h, q.leaf), p(a, h, q.leaf), color);
    };
    strip(0., 1., 0., slate);
    strip(.88, .97, .007, F(.965, .667, .125));
    for (double a : {.14, .32, .5, .68})
        strip(a, a + .032, .007, chrome);
    for (double v : {-q.leaf, q.leaf})
        mesh.quad(p(0, -.082, v), p(1., -.082, v), p(1., 0., v), p(0, 0., v), tyre);
    mesh.quad(p(1., -.082, -q.leaf), p(1., -.082, q.leaf), p(1., 0., q.leaf), p(1., 0., -q.leaf), chrome);
}
} // namespace detail

template <class Batch>
inline unsigned draw(Mesh &mesh, F eye, F view, double seconds, int quality, Batch *groups) {
    unsigned active = 0;
    for (const auto &s : fleet()) {
        V delta = s.origin - V(eye);
        if (glm::dot(delta, delta) > sq(510. + s.strip))
            continue;
        const Motion now = s.motion(seconds);
        const auto q = profile(s.stock);
        bool shown = false;
        for (int i = 0; i < s.count; ++i) {
            const Car c = s.car(now.start, i);
            const F sight = F(c.pivot) - eye;
            const float range = glm::length(sight);
            if (range > 510.f || (range > 45.f && glm::dot(sight, view) < -.82f * range - 13.f))
                continue;
            shown = true;
            const bool near = range < (quality == 0 ? 77.f : quality == 1 ? 109.f : 135.f);
            const float fade = -float(sm(410., 510., range));
            auto instance = [&](int part, V pos, V axis) {
                groups[6 * int(s.stock) + 2 * part + int(near)].push_back(
                    {glm::vec4(F(pos), fade), glm::vec4(F(axis), s.parked() ? -1.f : 0.f)});
            };
            instance(c.cab ? 1 : 0, c.pivot, c.axis);
            if (range < 108.f && eye.y > c.pivot.y) {
                const double w = q.width * .986, h = -.117;
                const double noseWidth = c.cab ? w * .61 : w;
                const double z = q.end() - .07;
                mesh.quad(F(c.at(-w, h, -z)), F(c.at(-noseWidth, h, z)), F(c.at(noseWidth, h, z)),
                          F(c.at(w, h, -z)), F(.028, .037, .048), 5);
            }
            if (c.cab && !s.parked() && range < 235.f)
                detail::markers(mesh, c, s, now.head, range);
            // Two leaves per doorway. The side facing the track stays
            // closed even when the opposite platform is being served.
            for (int side : {-1, 1}) {
                const double open = c.sign * side == s.platform ? now.doors : 0.;
                for (int d = 0; d < q.doors(); ++d) {
                    const double z = q.door(c.cab, d);
                    for (double k : {-1., 1.})
                        instance(2, c.at(side * doorX(q, open), 0., z + k * (.5 + open) * q.leaf),
                                 double(side) * c.axis);
                    if (open > .04 && near)
                        detail::step(mesh, c, s, side, open, z);
                }
            }
        }
        active += shown && !s.parked();
    }
    return active;
}
} // namespace ik::rail
