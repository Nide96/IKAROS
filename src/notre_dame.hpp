#pragma once
#include "perth.hpp"
#include <glm/gtc/packing.hpp>

// Western portals, in the nave frame of tools/paris_cathedrale.py.
// All dimensions are metres. The three scenes follow the cathedral's
// descriptions of the Virgin, Last Judgement and Saint Anne portals.
// These are original low-poly reliefs for the drawing copy of IKP2.
namespace ik::notre_dame {
constexpr unsigned capacity = 90000; // extra packed vertices, never per frame
constexpr F origin{4399.9723f, 0, 464.3668f}, eastWest{-.45495074f, 0, .89051660f},
    outward{-.89051660f, 0, -.45495074f}, vertical{0, 1, 0};
inline F world(F q) {
    return eastWest * q.x + vertical * q.y + outward * q.z;
}

struct Relief {
    std::vector<QuayVertex> data;
    void tri(F a, F b, F c, float tone) {
        F n = glm::cross(b - a, c - a);
        if (glm::dot(n, n) < 1.e-12f)
            return;
        n = glm::normalize(n);
        F normal = world(n);
        // Darken turned edges and the undersides of robes. The shared
        // limestone finish supplies tooling, local shadows and night light.
        F colour = F(206, 189, 160) * tone * (.82f + .18f * n.z + .08f * n.y);
        for (auto p : {a, b, c}) {
            QuayVertex v{};
            v.p = origin + world(p);
            for (int j = 0; j < 3; ++j) {
                v.n[j] = int8_t(std::round(normal[j] * 127.f));
                v.rgb[j] = uint8_t(std::clamp(colour[j], 0.f, 255.f));
            }
            v.id = 21;
            v.params = 183; // cathedral, carved stone
            // Project obliquely to keep grain on the returns too.
            v.uv[0] = glm::packHalf1x16(p.x + .46f * (p.z - 67.f));
            v.uv[1] = glm::packHalf1x16(p.y + .32f * (p.z - 67.f));
            data.push_back(v);
        }
    }
    void quad(F a, F b, F c, F d, float tone) {
        tri(a, b, c, tone);
        tri(a, c, d, tone);
    }
    // A broad chisel ridge. The shoulders and feather edges share a
    // centre line, so the two faces catch the light independently.
    void leaf(F a, F b, float rx, float relief, float tone) {
        F v = b - a;
        F e = glm::normalize(F(v.y, -v.x, 0)) * rx;
        F l = a + .46f * v - e, r = l + 2.f * e, ridge = a + .37f * v + F(0, 0, relief);
        tri(a, r, ridge, tone);
        tri(r, b, ridge, tone);
        tri(b, l, ridge, tone * .90f);
        tri(l, a, ridge, tone * .90f);
    }
    // Tapered stone bars with flat faces. Omitted ends are buried in
    // neighbouring folds, hands, ledges or other members.
    void bar(F a, F b, float r, float s, float tone, int count = 5) {
        F axis = glm::normalize(b - a);
        F x = glm::normalize(glm::cross(axis, std::abs(axis.z) < .88f ? F(0, 0, 1) : vertical));
        F z = glm::cross(axis, x);
        F before = x;
        for (int i = 1; i <= count; ++i) {
            float angle = float(2 * pi) * float(i) / count;
            F next = i == count ? x : x * std::cos(angle) + z * std::sin(angle);
            quad(a + r * before, a + r * next, b + s * next, b + s * before, tone);
            before = next;
        }
    }
    // Oval sweeps build jawlines, shoulders, sleeves and fabric. A
    // positive fold scallops the front of a robe, leaving its back solid.
    struct Ring {
        F at;
        float width, depth, fold = 0;
    };
    void profile(std::initializer_list<Ring> rings, int count, float tone) {
        F old[12]{};
        for (auto it = rings.begin(); it != rings.end(); ++it) {
            F q[12]{};
            for (int j = 0; j < count; ++j) {
                float a = float(2 * pi) * j / count;
                float z = std::sin(a);
                float flute = (j % 2 ? 1.f : -1.f) * it->fold * std::max(0.f, z);
                q[j] = it->at + F(std::cos(a) * it->width, 0, z * it->depth + flute);
            }
            if (it != rings.begin()) {
                for (int j = 0; j < count; ++j) {
                    int k = (j + 1) % count;
                    quad(old[j], q[j], q[k], old[k], tone);
                }
            }
            // The drone can look up under hems and balcony consoles.
            if (it == rings.begin() && it->width > 0)
                for (int j = 2; j < count; ++j)
                    tri(q[0], q[j - 1], q[j], tone * .72f);
            if (it + 1 == rings.end() && it->width > 0)
                for (int j = 2; j < count; ++j)
                    tri(q[0], q[j], q[j - 1], tone * .89f);
            std::copy_n(q, count, old);
        }
    }
    void oval(F at, float w, float h, float d, float tint, int count = 5) {
        profile({{at - h * vertical, 0, 0}, {at, w, d}, {at + h * vertical, 0, 0}}, count, tint);
    }
    void halo(F at, float radius, float tone) {
        F prior = at + F(radius, 0, 0);
        for (int j = 1; j <= 14; ++j) {
            float a = float(2 * pi) * j / 14;
            F next = at + radius * F(std::cos(a), std::sin(a), 0);
            tri(prior, next, at + F(0, 0, .03f), tone);
            prior = next;
        }
    }
    void slab(F a, float half, float high, float deep, float tone) {
        F x(half, 0, 0), y(0, high, 0), z(0, 0, deep);
        quad(a - x + z, a + x + z, a + x + y + z, a - x + y + z, tone);
        quad(a - x + y + z, a + x + y + z, a + x + y - z, a - x + y - z, tone);
        quad(a - x - z, a + x - z, a + x + z, a - x + z, tone * .72f);
        for (float side : {-1.f, 1.f}) {
            F e = a + x * side;
            quad(e + side * z, e - side * z, e + y - side * z, e + y + side * z, tone);
        }
    }
};
enum Gesture { Pray, Book, Staff, Bless, Open, Crown, Child, Wing, Scales, Rise, Mourn, Offer };
enum Head { Hair, Veil, King, Bishop, Christ };
struct Figure {
    Relief &r;
    F base;
    float height, width, tint;
    int sign;
    F p(float x, float y, float z) const { return base + F(x * width * sign, y * height, z * width); }
    void wing(float side) const {
        // Layered inner feathers beneath a single swept leading edge.
        r.leaf(p(side * .08f, .50f, -.015f), p(side * .352f, 1.052f, -.024f), width * .092f, width * .045f,
               .84f * tint);
        for (int j = 0; j < 4; ++j) {
            float a = .13f + .064f * j;
            r.leaf(p(side * .095f, .46f + .052f * j, .018f), p(side * (a + .11f), 1.06f - .057f * j, -.028f),
                   width * .064f, width * .043f, (.85f + .041f * j) * tint);
        }
    }
    void face(Head type, float lean, float chin, float z, float scale) const {
        float w = width * scale;
        F center = p(lean, chin, z);
        float turn = type == Christ ? .04f : std::clamp(lean * 5.7f, .06f, .34f);
        F side(sign * w * std::cos(turn), 0, -w * std::sin(turn)), top = vertical * w;
        F f(sign * w * std::sin(turn), 0, w * std::cos(turn));
        auto h = [&](float x, float y, float d) { return center + side * x + y * top + d * f; };
        if (type == Christ) {
            r.halo(h(0, .078f, -.076f), .153f * w, .778f * tint);
            r.bar(h(-.147f, .079f, -.064f), h(.147f, .079f, -.064f), .014f * w, .014f * w, 1.01f * tint);
            r.bar(h(0, .1f, -.064f), h(0, .227f, -.064f), .014f * w, .014f * w, 1.01f * tint);
        }
        // Hood or curls behind a projecting brow, chin, and nose.
        if (type == Veil) {
            r.profile({{h(-.014f, -.095f, -.045f), .127f * w, .075f * w},
                       {h(0, .105f, -.031f), .104f * w, .093f * w},
                       {h(0, .188f, -.007f), .058f * w, .057f * w},
                       {h(0, .196f, .006f), 0, 0}},
                      7, .935f * tint);
        } else {
            r.profile({{h(-.007f, .011f, -.033f), .068f * w, .06f * w},
                       {h(-.004f, .104f, -.013f), .093f * w, .083f * w},
                       {h(0, .168f, .012f), .076f * w, .073f * w},
                       {h(0, .193f, .015f), 0, 0}},
                      7, .718f * tint);
        }
        r.profile({{h(.014f, .0f, .056f), .036f * w, .031f * w},
                   {h(.007f, .08f, .041f), .073f * w, .067f * w},
                   {h(0, .128f, .035f), .069f * w, .066f * w},
                   {h(0, .161f, .019f), .025f * w, .037f * w}},
                  7, 1.04f * tint);
        r.leaf(h(.011f, .059f, .106f), h(.007f, .114f, .097f), .012f * w, .021f * w, tint);
        // Half-closed lids and a shallow mouth. The cuts taper to a
        // point rather than drawing dark lines across the whole face.
        for (float d : {-1.f, 1.f}) {
            r.leaf(h(.009f + d * .012f, .094f, .109f), h(.009f + d * .048f, .098f, .094f), .008f * w,
                   .003f * w, .565f * tint);
            if (type == Christ || type == Veil)
                r.leaf(h(d * .091f, -.055f, .029f), h(d * .067f, .153f, .051f), .019f * w, .031f * w,
                       .754f * tint);
        }
        r.leaf(h(-.012f, .043f, .093f), h(.035f, .043f, .093f), .006f * w, .004f * w, .71f * tint);
        if (type == King || type == Christ || type == Bishop) {
            for (float d : {-1.f, 1.f})
                r.leaf(h(.018f * d, -.061f, .081f), h(.044f * d, .049f, .077f), .029f * w, .023f * w,
                       .754f * tint);
            if (type == King) {
                r.profile({{h(0, .128f, 0), w * .094f, w * .094f}, {h(0, .189f, 0), w * .108f, w * .108f}}, 8,
                          1.03f * tint);
                for (float dx : {-.077f, 0.f, .077f})
                    r.leaf(h(dx, .164f, .067f), h(dx, .235f, .067f), .024f * w, .019f * w, 1.053f * tint);
            }
            if (type == Bishop)
                r.profile({{h(0, .143f, 0), .087f * w, .077f * w},
                           {h(0, .209f, 0), .114f * w, .072f * w},
                           {h(0, .304f, 0), 0, 0}},
                          6, 1.02f * tint);
        }
    }
    void draw(Gesture action, Head type, int variant, bool seated = false) const {
        const float h = height, w = width;
        const float lean = .014f + .013f * float(variant % 4);
        const float hip = seated ? .345f : .46f;
        const float knee = seated ? .292f : .19f;
        const float shoulder = .746f - .017f * (variant % 3);
        const float chin = .813f - .011f * (variant % 2);
        float shift = seated ? .084f : 0.f;
        if (action == Wing || action == Scales) {
            wing(-1);
            wing(1);
        }
        // Five distinct robe sections, with offset hips, a raised knee
        // for the seated figures, asymmetrical hems and a mantle.
        r.profile({{p(-lean * .4f, -.004f, .012f + shift), w * .169f, w * .112f, .021f * w},
                   {p(lean * .24f, knee, .028f + shift), w * (seated ? .171f : .13f), w * .118f, .026f * w},
                   {p(-lean * .64f, hip, 0), w * .118f, w * .091f, .016f * w},
                   {p(lean * .61f, shoulder, .006f), w * .147f, w * .087f, .007f * w},
                   {p(lean, chin + .023f, .019f), w * .054f, w * .065f}},
                  10, tint);
        for (float d : {-1.f, 1.f}) {
            if (seated) {
                // A bent knee and two hanging folds break up the lap.
                r.profile({{p(d * .101f, .0f, .154f), w * .063f, w * .074f},
                           {p(d * .078f, .25f, .176f), w * .075f, w * .091f, .016f * w},
                           {p(d * .091f, .304f, .141f), w * .067f, w * .08f},
                           {p(d * .05f, .357f, .009f), 0, 0}},
                          6, .94f * tint);
                r.leaf(p(d * .133f, .004f, .216f), p(d * .078f, .311f, .22f), .032f * w, .053f * w,
                       .93f * tint);
            } else {
                r.leaf(p(d * .14f, .014f, .088f), p(d * .036f, hip + .103f, .093f), .037f * w, .044f * w,
                       (d > 0 ? .89f : 1.04f) * tint);
            }
        }
        r.leaf(p(-.121f, hip - .037f, .089f), p(.113f, shoulder, .065f), .037f * w, .043f * w, .961f * tint);
        face(type, lean, chin, .051f, 1.f);
        // The hands, gestures and props meet in this one coordinate frame.
        F left(-.056f, .57f, .155f), right(.041f, .65f, .159f);
        switch (action) {
        case Pray:
            left = {.042f, .67f, .158f};
            right = {.071f, .70f, .164f};
            break;
        case Book:
            left = {-.021f, .532f, .17f};
            right = {.116f, .622f, .156f};
            break;
        case Staff:
            left = {-.156f, .51f, .124f};
            right = {.187f, .585f, .116f};
            r.bar(p(.187f, .021f, .116f), p(.187f, .868f, .116f), .018f * w, .014f * w, .88f * tint);
            r.oval(p(.187f, .865f, .116f), .034f * w, .049f * w, .035f * w, tint);
            break;
        case Bless:
            right = {.211f, .801f, .126f};
            break;
        case Open:
            left = {-.292f, .786f, .116f};
            right = {.292f, .786f, .116f};
            break;
        case Crown:
            left = {-.098f, .533f, .146f};
            right = {.466f, .917f, .097f};
            break;
        case Child:
            left = {-.104f, .524f, .222f};
            right = {.13f, .425f, .232f};
            break;
        case Wing:
            left = {-.026f, .62f, .133f};
            right = {.221f, .72f, .125f};
            break;
        case Scales:
            left = {-.205f, .684f, .141f};
            right = {.213f, .69f, .149f};
            break;
        case Rise:
            left = {-.180f, .763f + .057f * (variant % 3), .108f};
            right = {.137f + .046f * (variant % 3), .974f + .076f * (variant % 3), .154f};
            break;
        case Mourn:
            left = {-.081f, .512f, .135f};
            right = {.106f, .844f, .174f};
            break;
        case Offer:
            left = {.024f, .56f, .131f};
            right = {.232f, .556f, .173f};
            break;
        }
        for (float d : {-1.f, 1.f}) {
            F at = d < 0 ? left : right;
            F elbow = p(d * (std::abs(at.x) > .17f ? .212f : .158f),
                        std::max(.466f, (at.y + shoulder) * .5f - .148f), .067f);
            F hand = p(at.x, at.y, at.z);
            r.bar(p(.62f * lean + d * .111f, shoulder - .034f, .003f), elbow, .072f * w, .061f * w, tint);
            r.bar(elbow, hand, .067f * w, .029f * w, 1.046f * tint);
            r.oval(elbow, .061f * w, .057f * h, .061f * w, .94f * tint);
            r.profile({{hand - vertical * (.048f * w), .028f * w, .024f * w},
                       {hand, .038f * w, .035f * w},
                       {hand + vertical * (.043f * w), .023f * w, .021f * w},
                       {hand + vertical * (.051f * w), 0, 0}},
                      5, 1.061f * tint);
        }
        if (action == Book) {
            r.slab(p(.05f, .519f, .157f), .079f * w, .173f * h, .022f * w, .759f * tint);
            r.leaf(p(.05f, .556f, .181f), p(.05f, .66f, .181f), .031f * w, .012f * w, 1.08f * tint);
        }
        if (action == Child) {
            r.profile({{p(.026f, .409f, .188f), w * .11f, w * .059f},
                       {p(.037f, .598f, .193f), w * .076f, w * .066f},
                       {p(.049f, .684f, .198f), w * .043f, w * .041f}},
                      6, .83f * tint);
            face(Hair, .049f, .674f, .211f, .65f);
            r.bar(p(.074f, .609f, .199f), p(.164f, .686f, .211f), .032f * w, .017f * w, tint);
        }
    }
};

// A continuous backing follows the inside of the archivolts. Hair,
// halos and the edges of robes cast onto stone rather than empty glass.
inline void ground(Relief &r, float x, float half) {
    auto part = [&](float y, float base, float top, float upper, float tint) {
        const float z = 66.824f;
        r.quad({x - base, y, z}, {x + base, y, z}, {x + upper, top, z}, {x - upper, top, z}, tint);
    };
    part(14.55f, half - .16f, 16.75f, half - .24f, .473f);
    part(16.75f, half - .24f, 18.55f, half - .57f, .506f);
    part(18.55f, half - .57f, 19.24f, half - 1.11f, .501f);
    part(19.24f, half - 1.11f, 21.93f, .01f, .485f);
    // Recesses of a second, narrower drip moulding above the lintels.
    for (float side : {-1.f, 1.f}) {
        F a(x + side * (half - .24f), 16.72f, 66.84f);
        F b(x + side * (half - .56f), 18.6f, 66.84f);
        F c(x + side * (half - 1.06f), 19.29f, 66.84f);
        r.bar(a, b, .085f, .083f, .77f);
        r.bar(b, c, .083f, .082f, .77f);
        r.bar(c, {x, 21.99f, 66.84f}, .081f, .077f, .77f);
    }
    for (float y : {14.73f, 16.84f, 19.30f}) {
        float extent = y < 16 ? half - .33f : y < 18 ? half - .53f : half * .49f;
        r.bar({x - extent, y, 67.154f}, {x + extent, y, 67.154f}, .042f, .042f, .96f);
    }
}

inline void scenes(Relief &r) {
    auto person = [&](float x, float y, float h, float w, int s, Gesture pose, Head head, int key,
                      bool sitting = false, float z = 67.05f) {
        const float dye = .831f + .021f * float((key * 7 + 3) % 8);
        Figure{r, {x, y, z}, h, w, dye, s}.draw(pose, head, key, sitting);
    };
    for (float x : {-14.f, 0.f, 14.f})
        ground(r, x, x == 0 ? 4.f : 3.5f);

    // Left: processions framing the Ark, the recumbent Virgin and her
    // attendants. Above them a seated pair, with a crown held aloft.
    for (int s : {-1, 1}) {
        for (int j = 0; j < 3; ++j) {
            float x = -14.f + s * (1.025f + .849f * j);
            person(x, 14.755f, 1.56f + .092f * ((j + s + 3) % 3), 1.56f, -s,
                   (j == 1 ? (s < 0 ? Staff : Book) : (j ? Pray : Offer)), j == 2 ? King : Hair, 4 + j + s,
                   true);
        }
        person(-14.f + s * 2.39f, 16.86f, 1.68f, 1.43f, -s, Wing, Veil, 4 + s);
        for (int j = 0; j < 2; ++j)
            person(-14.f + s * (.398f + .789f * j), 17.22f, 1.523f + .183f * j, 1.54f, -s, j ? Mourn : Pray,
                   s < 0 ? Hair : Veil, 3 + s + j, false, 66.943f);
    }
    r.slab({-14, 14.74f, 67.008f}, .582f, .91f, .148f, .76f);
    r.slab({-14, 15.65f, 67.02f}, .64f, .105f, .173f, .932f);
    for (float k : {-.34f, .0f, .34f})
        r.leaf({-14 + k, 14.86f, 67.166f}, {-14 + k, 15.55f, 67.166f}, .12f, .072f, 1.02f);
    r.slab({-14, 16.86f, 67.15f}, 1.82f, .223f, .172f, .826f);
    r.oval({-15.31f, 17.392f, 67.194f}, .298f, .284f, .214f, 1.f, 8);
    r.bar({-15.09f, 17.337f, 67.211f}, {-12.431f, 17.248f, 67.218f}, .282f, .175f, .902f, 8);
    r.bar({-14.94f, 17.39f, 67.435f}, {-14.05f, 17.61f, 67.374f}, .081f, .057f, .964f);
    person(-14.53f, 19.324f, 1.69f, 1.71f, 1, Pray, Veil, 2, true);
    person(-13.544f, 19.324f, 1.918f, 1.667f, -1, Crown, Christ, 0, true);
    r.bar({-14.46f, 21.04f, 67.261f}, {-14.46f, 21.142f, 67.261f}, .184f, .204f, 1.054f, 8);
    for (float x : {-14.58f, -14.46f, -14.34f})
        r.leaf({x, 21.087f, 67.418f}, {x, 21.267f, 67.418f}, .065f, .052f, 1.061f);

    // Central tympanum: the dead rise from staggered tombs. A winged
    // figure weighs two souls on suspended pans below the open arms.
    for (int i = -4; i <= 4; ++i) {
        float x = .8f * i, high = .24f + .122f * ((4 + i) % 3);
        float h = 1.147f + .133f * ((i + 6) % 3);
        person(x, 14.783f + high * .46f, h, 1.43f, i < 0 ? 1 : -1, i % 3 ? Rise : Mourn, i % 2 ? Hair : Veil,
               i + 5, false);
        r.slab({x, 14.753f, 67.257f}, .362f, high, .108f, .70f);
        r.bar({x - .364f, 14.75f + high, 67.364f}, {x + .367f, 14.75f + high, 67.364f}, .045f, .045f, .963f);
        r.leaf({x - .339f, 14.772f + high, 66.992f}, {x + .313f, 15.352f + high, 66.992f}, .099f, .034f,
               .695f);
    }
    for (int s : {-1, 1}) {
        for (int j = 0; j < 3; ++j)
            person(s * (1.136f + j * .854f), 16.858f, 1.83f - .185f * j, 1.48f, -s,
                   s < 0 ? (j ? Pray : Offer) : (j ? Mourn : Bless), s < 0 ? Veil : Hair, 19 + s + j);
        person(1.235f * s, 19.322f, 1.132f, 1.41f, -s, Wing, Hair, 4 + s, true);
    }
    person(0, 16.858f, 2.008f, 1.951f, 1, Scales, Veil, 7);
    r.bar({-.875f, 18.19f, 67.401f}, {.875f, 18.33f, 67.401f}, .038f, .038f, .773f);
    for (int s : {-1, 1}) {
        F top(s * .77f, 18.26f + s * .064f, 67.4f);
        for (float side : {-1.f, 1.f})
            r.bar(top, top + F(side * .232f, -.572f, 0), .02f, .02f, .917f, 4);
        r.oval(top - F(0, .586f, 0), .253f, .081f, .153f, 1.012f);
    }
    person(0, 19.318f, 2.16f, 2.352f, 1, Open, Christ, 1, true);

    // Right: Saint Anne, the Nativity and the seated Virgin with Child,
    // with an episcopal mitre and a smaller royal crown on either side.
    for (int j = -3; j <= 3; ++j) {
        float x = 14.f + .858f * j;
        person(x, 14.753f, 1.577f + .095f * ((j + 3) % 3), 1.63f, j < 0 ? 1 : -1,
               !j ? Bless : (j % 2 ? Book : Pray), !j ? Bishop : (j < 0 ? Hair : Veil), j + 3);
    }
    for (int s : {-1, 1}) {
        person(14.f + s * 2.397f, 16.856f, 1.52f, 1.41f, -s, Staff, Hair, 5 + s);
        person(14.f + s * 1.558f, 16.856f, 1.94f, 1.681f, -s, s < 0 ? Wing : Offer, s < 0 ? Veil : King,
               10 + s);
        person(14.f + s * 1.151f, 19.317f, 1.031f, 1.201f, -s, s < 0 ? Staff : Pray, s < 0 ? Bishop : King,
               9 + s, true);
    }
    person(13.365f, 16.857f, 1.824f, 1.92f, 1, Pray, Veil, 13, true);
    person(14.584f, 16.857f, 1.815f, 1.834f, -1, Offer, Hair, 4, true);
    r.slab({14.f, 16.855f, 67.288f}, .384f, .263f, .135f, .821f);
    r.bar({13.845f, 17.245f, 67.36f}, {14.345f, 17.195f, 67.353f}, .136f, .09f, .931f);
    r.oval({13.741f, 17.277f, 67.359f}, .117f, .139f, .118f, 1.016f, 7);
    r.halo({13.741f, 17.29f, 67.185f}, .179f, .793f);
    for (int k = 0; k < 4; ++k) {
        float a = float(pi) * .25f * k;
        F ray{std::cos(a) * .292f, std::sin(a) * .292f, 0}, star{14.f, 18.569f, 66.923f};
        r.leaf(star - ray, star + ray, .05f, .03f, 1.023f);
    }
    person(14.f, 19.325f, 2.04f, 2.27f, -1, Child, Veil, 3, true);
    r.halo({13.927f, 21.162f, 66.976f}, .348f, .819f);
    r.halo({13.892f, 20.631f, 67.381f}, .216f, .846f);
}

inline void niches(Relief &r) {
    // Broad baldachins and projecting plinths stop the three trumeaux
    // short of the oak leaves. The four outer consoles are narrower.
    for (int j = -1; j <= 1; ++j) {
        float x = j * 14.f;
        r.profile({{{x, 8.05f, 67.49f}, .47f, .342f},
                   {{x, 8.31f, 67.49f}, .38f, .285f},
                   {{x, 8.55f, 67.49f}, .56f, .383f}},
                  8, .846f);
        Figure{r, {x, 8.54f, 67.548f}, 3.936f, 2.833f, .94f, j > 0 ? -1 : 1}.draw(j < 0   ? Child
                                                                                  : j > 0 ? Staff
                                                                                          : Bless,
                                                                                  j < 0   ? Veil
                                                                                  : j > 0 ? Bishop
                                                                                          : Christ,
                                                                                  4 + j);
        for (float dx : {-.31f, .0f, .31f}) {
            F foot{x + dx, 12.747f, 67.61f};
            r.leaf(foot, foot + F(0, .761f, 0), .198f, .216f, .857f);
            r.bar(foot + F(0, .653f, 0), foot + F(0, 1.236f, 0), .119f, .012f, 1.002f);
        }
        r.slab({x, 12.73f, 67.522f}, .518f, .136f, .247f, .951f);
    }
    for (int side : {-1, 1}) {
        for (int i = 0; i < 2; ++i) {
            float x = side * (i ? 20.6f : 7.2f);
            Figure{r, {x, 15.397f, 67.992f}, 3.953f, 2.26f, .839f, -side}.draw(i ? Pray : Book,
                                                                               i ? King : Hair, 4 + side + i);
        }
    }
    // Gallery of Kings. The crown and shoulder line remain aligned with
    // the niches, but the direction of gaze and the hands vary.
    for (int s : {-1, 0, 1}) {
        float half = s ? 5.78f : 6.21f;
        int n = s ? 9 : 10;
        constexpr Gesture attitudes[]{Staff, Book, Pray, Bless, Staff, Mourn, Book};
        for (int j = 0; j < n; ++j) {
            int k = j + 10 + s * 8;
            float x = 13.9f * s - half + (j + .5f) * 2.f * half / n;
            r.slab({x, 26.279f, 67.13f}, .393f, .129f, .267f, .794f);
            Figure{r,   {x, 26.398f, 67.189f},   2.562f - .048f * (k % 3),
                   2.f, .816f + .031f * (k % 5), k % 3 ? 1 : -1}
                .draw(attitudes[k % 7], King, k);
        }
    }
}

// Ranges of the four original, six-sided sweeps per effigy in the
// checksum-verified IKP2. Carved figures are split into three material
// groups. Preserve all intervening ledges, archivolts, arches and piers.
inline bool oldFigure(unsigned face) {
    // The thin centre bars of the old glass openings ran through all
    // three scenes. The newer trumeaux already close the door seams.
    if (face < 37039) {
        for (unsigned i : {8144u, 9932u, 11720u})
            if (face >= i && face < i + 12)
                return true;
        return false;
    }
    if (face >= 37039 && face < 37783)
        return (face - 37039) % 252 < 240;
    if (face >= 37803 && face < 39239)
        return (face - 37803) % 52 < 32;
    if (face >= 42791 && face < 43775)
        return (face - 42791) % 492 < 480;
    if (face >= 43775 && face < 44927)
        return true;
    if (face >= 47527 && face < 48319) {
        auto k = (face - 47527) % 276;
        return k < 12 || (k >= 24 && k < 132) || (k >= 144 && k < 228) || k >= 240;
    }
    if (face >= 48319 && face < 48739)
        return true;
    for (unsigned i : {40727u, 40767u, 40903u, 40943u})
        if (face >= i && face < i + 12)
            return true;
    for (unsigned i : {45159u, 45263u, 45527u, 45631u})
        if (face >= i && face < i + 24)
            return true;
    return false;
}
inline bool install(std::vector<QuayVertex> &vertices, std::vector<Sector> &cells) {
    if (cells.size() <= 17)
        return false;
    Sector &cell = cells[17];
    const unsigned begin = cell.first, count = cell.levels.back(), end = begin + count;
    if (count != 49903 * 3 || end > vertices.size() ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data() + begin), count * sizeof(QuayVertex)) !=
            0x9decc18cu)
        return false;
    Relief r;
    r.data.reserve(capacity);
    scenes(r);
    niches(r);
    constexpr unsigned removed = (4976 + 3 * 12) * 3;
    if (r.data.size() < removed || r.data.size() - removed > capacity)
        throw std::logic_error("Notre-Dame • trop de sommets pour les reliefs");
    unsigned at = begin;
    for (unsigned i = 0; i < count / 3; ++i) {
        if (oldFigure(i))
            continue;
        if (at != begin + i * 3)
            std::copy_n(vertices.data() + begin + i * 3, 3, vertices.data() + at);
        at += 3;
    }
    if (at + removed != end)
        throw std::logic_error("Notre-Dame • registre de sculpture incomplet");
    // All full-detail parts stay contiguous; move the following sectors
    // and the independent proxy bank by exactly the same number of vertices.
    std::copy_n(r.data.begin(), removed, vertices.begin() + at);
    vertices.insert(vertices.begin() + end, r.data.begin() + removed, r.data.end());
    const unsigned added = unsigned(r.data.size()) - removed;
    for (auto &s : cells) {
        if (s.first >= end)
            s.first += added;
        if (s.proxy >= end)
            s.proxy += added;
    }
    for (int i = 1; i <= 3; i++)
        cell.levels[i] += added;
    return true;
}
} // namespace ik::notre_dame
