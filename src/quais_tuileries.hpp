#pragma once
#include "paris_walk.hpp"
#include "tuileries_space.hpp"
#include <span>

// Original graphic cycle "Le fleuve au fil des heures". The shell and
// contacts belong to the Paris map. These are flush, non-blocking finishes.
namespace ik::quais_tuileries {
constexpr double first = 86.18, pitch = 8.;
struct Dyes {
    F sky, river, light, paint;
};
constexpr Dyes tones[]{{{.034, .112, .206}, {.02, .504, .524}, {.984, .616, .15}, {.934, .224, .108}},
                       {{.116, .061, .215}, {.406, .207, .52}, {.99, .65, .315}, {.967, .151, .323}},
                       {{.03, .168, .17}, {.15, .521, .31}, {.926, .839, .30}, {.974, .35, .12}},
                       {{.197, .064, .092}, {.827, .252, .14}, {.993, .797, .389}, {.13, .584, .593}},
                       {{.062, .062, .197}, {.281, .218, .648}, {.53, .877, .914}, {.96, .28, .521}},
                       {{.015, .082, .151}, {.047, .36, .487}, {.947, .693, .218}, {.235, .798, .705}}};
constexpr F paper{.959, .887, .718}, carbon{.025, .033, .052}, zinc{.141, .163, .189};
constexpr int count = int((tuileries::end - first) / pitch + .5);
static_assert(first + count * pitch > tuileries::end - .001 && first + count * pitch < tuileries::end + .001);
struct Bay {
    double start;
    explicit Bay(int id) : start(first + id * pitch) {}
    F at(double x, double side, double h) const { return F(tuileries::point(start + x, side, h)); }
    float bias(float x, int side) const { return tuileries::stripBias(float(start - first) + x, side); }
};

// Clip each coloured facet to the same 2 m longitudinal cuts as the
// shell. Even large flat fields can wrap a bend without cutting a corner.
struct Print {
    Mesh &m;
    const Bay &bay;
    int side;
    bool reverse;
    void facet(std::span<const F2> polygon, F dye, int layer) const {
        // A disc has at most 22 vertices. Each clip of that convex
        // polygon can add at most one vertex.
        std::array<F2, 24> input{}, work{}, out{};
        int n = 0;
        float lo = 8, hi = 0;
        for (F2 v : polygon) {
            if (reverse)
                v.x = 8 - v.x;
            input[n++] = v;
            lo = std::min(lo, v.x);
            hi = std::max(hi, v.x);
        }
        auto crop = [](const auto &points, int amount, auto &dst, float x, int sign) {
            if (!amount)
                return 0;
            int k = 0;
            F2 a = points[amount - 1];
            for (int i = 0; i < amount; i++) {
                F2 b = points[i];
                if ((b.x - x) * (a.x - x) < 0.f)
                    dst[k++] = {x, std::lerp(a.y, b.y, (x - a.x) / (b.x - a.x))};
                if (sign * (b.x - x) >= 0)
                    dst[k++] = b;
                a = b;
            }
            return k;
        };
        for (int j = int(lo * .5f); j < 4 && 2.f * j < hi; j++) {
            int k = crop(input, n, work, 2.f * j, 1);
            k = crop(work, k, out, 2.f * j + 2.f, -1);
            if (k < 3)
                continue;
            auto p = [&](int i) { return bay.at(out[i].x, side * (3.979 - .0055 * layer), out[i].y); };
            // Unlit paint needs no geometric normal. Pass bay metres and
            // signed side in its place for the fixed strip-light footprint.
            // A unit normal on the actual luminaires cannot match +/-2.
            F tint = dye * (side > 0 ? F(1, .95, .89) : F(.88, .96, 1));
            unsigned base = m.v.size();
            // Interpolate on the shell's 2 m grid. Fine lettering and its
            // background then receive exactly the same wash at every cut.
            const float a = bay.bias(2.f * j, side), b = bay.bias(2.f * j + 2.f, side);
            for (int i = 0; i < k; i++) {
                float bias = std::lerp(a, b, out[i].x * .5f - j);
                F c = tint * (.37f + .058f * out[i].y);
                m.add(p(i), F(out[i], 2.f * side), c * (1.f + .19f * bias), 8);
            }
            for (int i = 2; i < k; i++) {
                F a = m.v[base].p, b = m.v[base + i - 1].p, c = m.v[base + i].p;
                if (glm::length(glm::cross(b - a, c - a)) > 2.e-6f)
                    m.face(base, base + i - 1, base + i);
            }
        }
    }
    void shape(std::initializer_list<F2> polygon, F dye, int layer) const { facet(polygon, dye, layer); }
    void circle(float x, float y, float r, F colour, int z, int n = 14) const {
        std::array<F2, 22> rim{};
        n = std::min(n, int(rim.size()));
        for (int k = 0; k < n; k++) {
            float t = float(2 * pi * k / n);
            rim[k] = {x + r * cosf(t), y + r * sinf(t)};
        }
        facet(std::span(rim).first(n), colour, z);
    }
    void gull(float x, float y, float s, F colour, int z) const {
        auto p = [&](float a, float b) { return F2(x + s * a, y + s * b); };
        shape({p(-1, .37f), p(-.36f, .31f), p(.05f, -.08f), p(-.41f, .177f)}, colour, z);
        shape({p(0, -.08f), p(.44f, .14f), p(.95f, .045f), p(.38f, .017f)}, colour, z);
    }
    // We alternate walls, never mirror a signature. The silhouettes in
    // mid-distance use identical anchors, even as the fine speckles fade.
#include "tuileries_lettres.inc"
#include "tuileries_mascottes.inc"
#include "tuileries_pochoirs.inc"

    void aerosol(int id, int lod) const {
        constexpr F ink[]{{.07, .83, .94}, {.98, .19, .41}, {.97, .59, .09},
                          {.56, .31, .98}, {.09, .90, .63}, {.83, .96, .16}};
        F a = ink[(id * 5 + 2) % 6], b = ink[(id * 5 + 3 + id / 6) % 6];
        F ground = carbon + a * .054f;
        shape({{0, .39}, {8, .39}, {8, 4.14}, {0, 4.14}}, ground, 0);
        unsigned seed = 0x9e3779b9u * (id + 1);
        auto rnd = [&] {
            seed = 1664525u * seed + 1013904223u;
            return float(seed >> 8) * (1.f / 16777216.f);
        };
        // Slanted stripes of overspray with long tapered tails.
        for (int j = 0; j < 5; ++j) {
            float y = .65f + .56f * j + .19f * rnd();
            float x = .02f + 1.6f * rnd(), l = 7.98f - 1.6f * rnd();
            float tilt = .26f + .31f * rnd();
            shape({{x, y}, {l, y + tilt}, {l - .32f, y + tilt + .12f}, {x + .35f, y + .44f}},
                  (j % 2 ? b : a) * .32f, 1);
        }
        if (!lod)
            return;
        for (int j = 0; j < 9; ++j) {
            float x = .73f + .81f * j, y = 1.6f + 1.21f * rnd();
            float radius = .51f + .49f * rnd();
            circle(x, y, std::min(x - .02f, radius), a * .55f, 2, lod == 2 ? 11 : 7);
            float w = .012f + .031f * rnd(), low = .48f + .64f * rnd();
            shape({{x - w, low}, {x + w, low}, {x + 1.5f * w, y}, {x - 1.5f * w, y}}, a * .55f, 2);
            if (lod == 2)
                circle(x, low, 1.08f * w, a * .55f, 2, 7);
        }
        // Paint spatter on the margins, behind every outline and face.
        for (int j = 0; j < (lod == 2 ? 36 : 8); ++j) {
            float x = .14f + rnd() * 7.72f;
            float y = (j & 1) ? 3.94f - .65f * rnd() : .59f + .68f * rnd();
            float r = .018f + .112f * std::pow(rnd(), 3.f);
            circle(x, y, r, b, 3, 6);
        }
        if (id < 6)
            lettres(id, lod);
        else if (id < 10)
            mascotte(id - 6, lod);
        else
            pochoir(id - 10, lod);
    }
    // Small hand-sprayed marks low on the quieter stretches of the river.
    void tag(int n, int lod) const {
        if (!lod)
            return;
        F dye = tones[n % 6].light;
        float x = n % 3 == 0 ? 6.69f : 1.28f, y = 1.37f + .15f * sinf(n * 1.6f);
        float tilt = sinf(1.7f * n) * .31f;
        auto at = [&](float a, float b) { return F2(x + a - .12f * b, y + b + tilt * a); };
        auto dash = [&](F2 a, F2 b, float w, F colour, int z) {
            F2 normal = glm::normalize(F2(b.y - a.y, a.x - b.x)) * w;
            shape({a - normal, b - .69f * normal, b + .69f * normal, a + normal}, colour, z);
        };
        auto line = [&](std::initializer_list<F2> pts) {
            auto a = *pts.begin();
            for (auto p = pts.begin() + 1; p != pts.end(); ++p) {
                dash(at(a.x, a.y), at(p->x, p->y), .057f, paper, 12);
                a = *p;
            }
        };
        circle(x, y, .695f, carbon, 10, 14);
        if (lod == 2) {
            for (int j = 0; j < 12; j++) {
                float angle = j * 2.40f + n;
                float r = .66f + .14f * sinf(7 * angle);
                circle(x + cosf(angle) * r, y + sinf(angle) * r, .042f + .036f * cosf(angle * 4), dye, 11, 6);
            }
            for (float q : {-.53f, .12f, .4f}) {
                float bottom = .49f + .1f * (1.f + sinf(q * 5 + n));
                dash({x + q, y - .36f}, {x + q, bottom}, .025f, carbon, 10);
                circle(x + q, bottom, .024f, carbon, 10, 7);
            }
        }
        switch (n % 5) {
        case 0:
            line({{-.39, -.27}, {-.62, .32}, {-.19, .06}, {.05, .48}, {.25, .04}, {.62, .31}, {.36, -.26}});
            line({{-.52, -.25}, {.47, -.25}});
            break;
        case 1:
            line({{0, -.52}, {-.59, .13}, {-.39, .45}, {0, .17}, {.37, .46}, {.58, .15}, {-.08, -.54}});
            dash(at(-.87, -.08), at(.94, .11), .056f, dye, 11);
            break;
        case 2:
            line({{.26, .59}, {-.46, -.07}, {.09, .03}, {-.21, -.57}, {.55, .14}, {.06, .07}, {.26, .59}});
            break;
        case 3:
            circle(x, y, .399f, dye, 11, 16);
            line({{-.34, .17}, {-1, .04}, {-.16, -.16}, {.69, -.12}, {.92, .1}, {.45, .17}});
            break;
        default:
            line({{-.55, -.33},
                  {-.26, .42},
                  {.12, .51},
                  {.4, .28},
                  {.59, -.34},
                  {.25, -.17},
                  {.05, -.4},
                  {-.21, -.16},
                  {-.55, -.33}});
            for (float dx : {-.14f, .12f})
                dash(at(dx, .18f), at(dx, .01f), .053f, dye, 11);
        }
        dash(at(-.65f, -.5f), at(.97f, -.36f), .053f, dye, 11);
    }
    void draw(int i, int zone, int lod) const {
        auto [sky, river, light, paint] = tones[zone];
        float f = float(i * 1.173 + side * 2.39);
        // Use the same height on both sides of each 8 m seam even when
        // the adjacent images face in opposite directions.
        auto tide = [&](int section) { return 1.36f + .38f * sinf(float(section * 1.173 + side * 2.39)); };
        float a = tide(i + int(reverse)), b = tide(i + int(!reverse));
        shape({{0, .39f}, {8, .39f}, {8, 4.14f}, {0, 4.14f}}, sky * (.91f + .08f * cosf(f)), 0);
        shape({{0, .39f}, {8, .39f}, {8, b}, {0, a}}, river, 1);
        shape({{0, a}, {8, b}, {8, b + .11f}, {0, a + .11f}}, light, 2);
        if (!lod)
            return;
        float cx = 4.f + 1.54f * sinf(f), cy = 2.57f + .38f * cosf(f);
        circle(cx, cy, .948f, light, 3, lod == 2 ? 22 : 12);
        // Scattered ink slashes connect successive panels across the joints.
        for (int j = 0; j < 3; j++) {
            float y = .57f + j * .225f;
            shape({{.24f, y}, {6.64f - .38f * j, y + .187f}, {2.63f, y + .153f + .037f * j}},
                  j == 0 ? sky : paper, 4);
        }
        int motif = (zone + (i % 3 == 0 ? 1 : 0) + (side > 0 && i % 3 == 1 ? 5 : 0)) % 6;
        switch (motif) {
        case 0: // Swift over the Seine, folded paper wings.
            shape({{.56, 3.83}, {3.74, 2.42}, {4.62, 1.52}, {3.39, 1.96}}, paper, 6);
            shape({{.56, 3.83}, {3.39, 1.96}, {2.51, 2.13}}, paint, 7);
            shape({{3.78, 1.84}, {5.19, 3.52}, {7.59, 3.75}, {5.22, 2.87}}, paper, 6);
            shape({{4.14, 1.76}, {5.22, 2.87}, {6.27, 3.22}}, river, 7);
            shape({{2.32, 1.31}, {4.13, 2.13}, {4.62, 1.89}}, carbon, 8);
            shape({{4.13, 2.13}, {6.23, 1.81}, {4.37, 1.75}}, paint, 9);
            if (lod == 2) {
                gull(1.33f, 2.53f, .78f, light, 8);
                gull(6.6f, 1.42f, .84f, paper, 8);
            }
            break;
        case 1: // Koi crossing the current.
            shape({{.36, 3.38}, {2.63, 2.15}, {.41, 1.26}, {.96, 2.25}}, paint, 5);
            shape({{1.73, 2.16}, {4.07, 3.19}, {7.35, 2.21}, {4.49, 1.23}}, paper, 6);
            shape({{2.74, 2.61}, {4.87, 3.84}, {4.08, 3.15}}, river, 7);
            shape({{1.83, 2.18}, {4.12, 3.18}, {6.86, 2.37}, {3.77, 2.49}}, paint, 7);
            shape({{4.79, 2.46}, {4.19, 1.61}, {2.34, 1.27}}, sky, 8);
            circle(5.96f, 2.286f, .149f, carbon, 8, 10);
            if (lod == 2) {
                circle(6.008f, 2.328f, .045f, paper, 9, 7);
                for (int k = 0; k < 4; k++)
                    circle(7.21f + .22f * sinf(k * 2.f), 2.71f + .33f * k, .077f + .016f * k, river, 6, 9);
            }
            break;
        case 2: // Reeds, lino-cut leaves and seed heads.
            for (int j = 0; j < 5; j++) {
                float x = .82f + j * 1.45f, y = 2.74f + 1.08f * cosf(f + j);
                shape({{x - .25f, .53f}, {x - .025f, 1.82f}, {x + .51f, y}, {x + .17f, 1.26f}},
                      j % 2 ? paper : paint, 5);
                shape({{x - .16f, 1.12f}, {x - .69f, y - .48f}, {x, 1.94f}}, j % 2 ? river : light, 6);
                if (lod == 2)
                    circle(x + .51f, y, .116f, paper, 7, 8);
            }
            break;
        case 3: // Stepped zinc roofs and orange chimney pots.
            for (int j = 0; j < 5; j++) {
                float x = j * 1.57f + .08f, y = 2.08f + .76f * sinf(j * 1.56f + f);
                shape({{x, 1.04f}, {x + 1.57f, 1.04f}, {x + 1.57f, y}, {x, y}}, j % 2 ? paint : river, 5);
                shape({{x, y}, {x + 1.57f, y}, {x + 1.26f, y + .49f}, {x + .314f, y + .49f}}, carbon, 6);
                shape({{x + .97f, y + .39f},
                       {x + 1.18f, y + .39f},
                       {x + 1.18f, y + .87f},
                       {x + .97f, y + .87f}},
                      light, 7);
                if (lod == 2)
                    for (float w : {.28f, .91f})
                        shape({{x + w, y - .32f},
                               {x + w + .235f, y - .32f},
                               {x + w + .235f, y - .081f},
                               {x + w, y - .081f}},
                              paper, 6);
            }
            break;
        case 4: // Wide open eye framed by two broken chevrons.
            shape({{.51, 2.13}, {3.96, 3.59}, {7.49, 2.13}, {4, .86}}, paint, 5);
            shape({{1.04, 2.13}, {4, 3.17}, {6.96, 2.13}, {4, 1.16}}, paper, 6);
            circle(4, 2.153f, .898f, river, 7);
            circle(4, 2.153f, .498f, carbon, 8, 12);
            circle(4.303f, 2.469f, .162f, paper, 9, 9);
            if (lod == 2)
                for (int j = 0; j < 7; j++) {
                    float x = 1.75f + j * .75f, y = 3.37f - .38f * std::abs(x - 4);
                    shape({{x, y}, {x + .18f, y}, {x + (x - 4) * .26f, y + .544f}}, light, 8);
                }
            break;
        default: // Night crossing with sails and reflected moonlight.
            shape({{.64, 1.59}, {7.34, 1.59}, {6.12, 1.04}, {2.09, 1.04}}, carbon, 5);
            shape({{3.6, 1.72}, {3.6, 3.97}, {1.25, 1.72}}, paper, 6);
            shape({{3.78, 1.72}, {3.78, 3.78}, {6.76, 1.72}}, paint, 6);
            shape({{3.78, 1.72}, {3.78, 3.78}, {4.65, 2.06}}, river, 7);
            if (lod == 2) {
                gull(6.32f, 3.42f, .91f, paper, 8);
                gull(1.39f, 3.03f, .64f, light, 8);
            }
        }
    }
};

struct Piece {
    int bay, wall, id;
    const char *name;
};
// 0..5 lettering, 6..9 portraits, 10..13 stencils.
inline constexpr Piece pieces[] = {{1, -1, 0, "ikaros"},    {8, 1, 6, "canard"}, {15, -1, 10, "fusee"},
                                   {23, 1, 1, "fpv"},       {30, -1, 7, "chat"}, {38, 1, 2, "seine"},
                                   {46, -1, 11, "baleine"}, {54, 1, 8, "bombe"}, {62, -1, 3, "paris"},
                                   {69, 1, 12, "metro"},    {76, -1, 4, "reve"}, {83, 1, 9, "pigeon"},
                                   {90, -1, 13, "coeur"},   {98, 1, 5, "onde"}};
inline constexpr int pieceAt(int id, int side) {
    for (auto &p : pieces)
        if (id == p.bay && side == p.wall)
            return p.id;
    return -1;
}

// Each section spans four shell quads. Retain the same two light runs,
// centre line and colour key in every LOD. All lamps are steady.
inline void build(Mesh &m, int id, int lod) {
    Bay b(id);
    int zone = std::min(5, int(6. * (b.start - first + pitch * .5) / (tuileries::end - first)));
    F accent = tones[zone].light;
    auto band = [&](float x, float u, float v, float w, float h, F c, int mat = 0) {
        m.quad(b.at(x, v, h), b.at(x, w, h), b.at(u, w, h), b.at(u, v, h), c, mat);
    };
    for (int s : {-1, 1}) {
        if (int piece = pieceAt(id, s); piece >= 0)
            Print{m, b, s, s > 0}.aerosol(piece, lod);
        else {
            Print{m, b, s, (s > 0) != (id % 2 == 0)}.draw(id, zone, lod);
            if (id % 7 == 4 && s == ((id / 7) % 2 ? -1 : 1))
                Print{m, b, s, s > 0}.tag(id / 7, lod);
        }
        if (lod) {
            for (int j = 0; j < 4; j++) {
                float x = 2 * j;
                m.quad(b.at(x, s * 3.948, .041), b.at(x + 2, s * 3.948, .041), b.at(x + 2, s * 3.948, .353),
                       b.at(x, s * 3.948, .353), zinc);
            }
            // Short matching inset at the foot of each field.
            m.quad(b.at(.08, s * 3.939, .22), b.at(1.92, s * 3.939, .22), b.at(1.92, s * 3.939, .272),
                   b.at(.08, s * 3.939, .272), accent * .50f, 8);
        }
        for (int j = 0; j < 2; j++) {
            float x = .91f + j * 4, v = s * 3.38f;
            if (lod)
                band(x - .50f, x + .50f, v - .216f, v + .216f, 4.304f, carbon);
            F light = s < 0 ? F(.557, .675, .784) : F(.877, .714, .469);
            light *= 1.f + .13f * b.bias(x, s);
            band(x - .411f, x + .411f, v - .117f, v + .117f, 4.268f, light, 8);
            if (lod == 2) {
                for (float a : {x - .498f, x + .498f})
                    m.quad(b.at(a, v - .214, 4.306), b.at(a, v + .214, 4.306), b.at(a, v + .214, 4.252),
                           b.at(a, v - .214, 4.252), zinc);
                for (float a : {v - .213f, v + .213f})
                    m.quad(b.at(x - .499, a, 4.306), b.at(x + .499, a, 4.306), b.at(x + .499, a, 4.252),
                           b.at(x - .499, a, 4.252), zinc);
            }
        }
        // Paired arrows stay in the same lanes as the approach.
        if (lod && id % 3 == 1) {
            float v = 1.86f * s;
            auto p = [&](float x, float y) { return b.at(3 + s * x, v + y, .018); };
            m.tri(p(.84, 0), p(.18, -.367), p(.18, .367), paper * .63f, 8);
            band(3 + std::min(-s * .71f, s * .18f), 3 + std::max(-s * .71f, s * .18f), v - .083f, v + .083f,
                 .018f, paper * .63f, 8);
        }
    }
    for (int i = 0; i < 4; i++)
        band(2 * i, 2 * i + 2, -.212f, -.108f, .015f, paper * .58f, 8);
    if (lod)
        band(.036f, .105f, -3.955f, 3.955f, 4.317f, carbon);
}
// The whole cycle is immutable. Append it to a static buffer once per
// Paris renderer, before any flight. Even at grazing angles there is
// no change of lettering, drawing, light fittings or distance threshold.
struct Gallery {
    unsigned firstIndex{}, indexCount{};
    void pack(Mesh &mesh) {
        firstIndex = unsigned(mesh.idx.size());
        for (int i = 0; i < count; ++i)
            build(mesh, i, 2);
        indexCount = unsigned(mesh.idx.size()) - firstIndex;
    }

    // Reject the whole buried corridor on surface flights. Include both
    // approaches well before either opening and every interior position,
    // also in reverse, during a roll or while looking back at the entrance.
    static bool visible(F eye) {
        if (eye.y > 44.f || eye.y < -8.f || eye.x < 2600.f || eye.x > 3940.f ||
            eye.z < -750.f || eye.z > 85.f)
            return false;
        for (double station : {tuileries::entrance, tuileries::end}) {
            F delta = eye - F(tuileries::point(station));
            if (glm::dot(delta, delta) < 225.f * 225.f)
                return true;
        }
        auto site = tuileries::locate(V(eye));
        return site.u >= tuileries::entrance && site.u <= tuileries::end &&
               std::abs(site.lateral) < 5.5 && site.height > -1. && site.height < 5.35;
    }
};
} // namespace ik::quais_tuileries
