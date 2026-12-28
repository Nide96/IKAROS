#pragma once
#include "furniture_text.hpp"

namespace ik::furniture::detail {
constexpr F cast{.058, .173, .146}, jade{.093, .285, .213}, pine{.069, .347, .239}, steel{.469, .548, .566},
    silver{.733, .779, .773}, pearl{.907, .906, .839}, timber{.659, .377, .190}, bronze{.733, .541, .249},
    tyre{.037, .044, .055}, orange{.934, .322, .07}, lagoon{.076, .482, .552}, violet{.26, .235, .446};

struct Model {
    Kind kind;
    bool fine;
    Mesh m{};
    void box(F p, F size, F col, int mat = 0) { m.box(p, size, col, mat); }
    // Two indexed rings and separate cap normals. Keep distant cylinders
    // efficient even with dozens of bollards visible on the same street.
    void rod(F a, F b, float r, F colour, int sides = 8, int mat = 0, float top = 0.f) {
        if (top == 0.f)
            top = r;
        const F n = glm::normalize(b - a);
        const F x = glm::normalize(glm::cross(n, std::abs(n.x) < .85f ? X : Z));
        const F y = glm::cross(n, x);
        const unsigned base = m.v.size();
        const int steps = fine ? sides : std::min(sides, 6);
        for (int j = 0; j < steps; ++j) {
            float t = 2.f * float(pi) * j / steps;
            F radial = std::cos(t) * x + std::sin(t) * y;
            F normal = glm::normalize(radial + n * ((r - top) / glm::length(b - a)));
            m.add(a + radial * r, normal, colour, mat);
            m.add(b + radial * top, normal, colour, mat);
            m.add(a + radial * r, -n, colour, mat);
            m.add(b + radial * top, n, colour, mat);
        }
        for (int j = 0; j < steps; ++j) {
            unsigned i = base + 4 * j, next = base + 4 * ((j + 1) % steps);
            m.face(i, next, next + 1);
            m.face(i, next + 1, i + 1);
            if (j > 0 && j + 1 < steps) {
                m.face(base + 2, next + 2, i + 2);
                m.face(base + 3, i + 3, next + 3);
            }
        }
    }
    void disk(float y, float height, float r, F col, int sides = 12, int mat = 0) {
        rod({0, y - height * .5f, 0}, {0, y + height * .5f, 0}, r, col, sides, mat);
    }
    void seat() {
        const bool bare = kind == Kind::Seat, quay = kind == Kind::QuayBench;
        const float w = kind == Kind::Short ? .714f : .966f, s = w - .168f;
        const F paint = quay || bare ? timber : jade, frame = quay ? steel : cast;
        const int slats = fine ? 5 : 1;
        for (int j = 0; j < slats; ++j) {
            float width = .494f / slats;
            box({0, .429f, (j + .5f) * width - .235f}, {2 * w, .062f, width - .008f},
                paint * (j % 2 ? .91f : 1.f));
        }
        if (!bare) {
            const int count = fine ? 4 : 1;
            for (int j = 0; j < count; ++j) {
                float d = (j + .5f) / count;
                float y = .572f + .386f * d, z = -.195f - .075f * d;
                m.box({0, y, z}, {2 * w, .382f / count - .008f, .060f}, paint * (j % 2 ? .95f : 1.f), 0,
                      glm::mat3(X, {0, .982f, -.19f}, {0, .19f, .982f}));
            }
        }
        for (float x : {-s, s}) {
            if (!fine) {
                box({x, .187f, 0}, {.097f, .49f, .335f}, frame);
                if (!bare)
                    box({x, .678, -.233}, {.053, .56, .056}, frame);
                continue;
            }
            box({x, .374f, 0}, {.084f, .064f, .527f}, frame);
            for (float q : {-.182f, .182f}) {
                rod({x, -.052f, q}, {x, .371f, .63f * q}, .036f, frame, 7, 4, .028f);
                box({x, .011f, q}, {.102f, .035f, .101f}, frame);
                rod({x, .456f, q}, {x, .464f, q}, .0095f, steel, 6, 4);
            }
            if (bare)
                continue;
            rod({x, .314f, -.147f}, {x, .972f, -.281f}, .03f, frame, 8, 4);
            rod({x, .444f, .174f}, {x, .656f, .143f}, .023f, frame, 8, 4);
            rod({x, .662f, .145f}, {x, .652f, -.212f}, .024f, frame, 8, 4);
            rod({x, .636f, .173f}, {x, .668f, .134f}, .026f, frame, 8, 4);
            if (!quay) {
                rod({x, .162f, 0}, {x, .368f, -.184f}, .0165f, frame);
                rod({x, .162f, 0}, {x, .368f, .184f}, .0165f, frame);
                rod({x - .038f, .241f, 0}, {x + .038f, .241f, 0}, .063f, frame, 10, 4);
                rod({x - .043f, .241f, 0}, {x + .043f, .241f, 0}, .022f, bronze, 8, 4);
            }
        }
    }
    void post() {
        const bool paris = kind == Kind::Bollard;
        F metal = paris ? cast : steel;
        rod({0, -.055, 0}, {0, .891, 0}, paris ? .082f : .104f, metal, 12, 4, paris ? .049f : .104f);
        disk(.917f, .112f, paris ? .081f : .103f, paris ? pearl : steel, 12, 4);
        if (!fine)
            return;
        disk(.036f, .094f, .137f, slate, 12, 4);
        disk(.129f, .111f, .106f, metal, 12, 4);
        disk(.836f, .044f, .111f, paris ? jade : amber, 12);
        disk(.771f, .045f, .108f, paris ? metal : pearl);
        rod({0, .97f, 0}, {0, .999f, 0}, paris ? .079f : .103f, paris ? pearl : steel, 12, 4, .036f);
        if (paris)
            disk(.712f, .024f, .066f, bronze);
    }
    void bin() {
        if (kind == Kind::Recycle) {
            box({0, .038, 0}, {.512, .185, .446}, ink);
            box({0, .491, 0}, {.552, .816, .477}, steel, 4);
            for (float s : {-1.f, 1.f}) {
                box({s * .142f, .973f, 0}, {.278f, .163, .499}, s > 0 ? pine : F(.935, .689, .124));
                box({s * .142f, 1.057f, .033f}, {.192f, .012, .233}, ink);
                if (!fine)
                    continue;
                box({s * .142f, .713f, .242f}, {.23f, .16f, .019f}, s > 0 ? pine : F(.875, .619, .103));
                for (int j = 0; j < 3; ++j)
                    box({s * .142f, .739f - j * .033f, .253f}, {j == 0 ? .147f : .105f, .014, .006}, pearl);
            }
            if (fine) {
                for (float x : {-.26f, 0.f, .26f})
                    box({x, .5, .241}, {.024, .82, .016}, slate);
                for (int j = 0; j < 5; ++j)
                    box({0, .213 + j * .069, .242}, {.473, .014, .013}, slate);
            }
            return;
        }
        rod({0, -.056, -.214}, {0, 1.195, -.214}, .037f, cast, 9, 4);
        rod({0, .233f, .024f}, {0, .881f, .024f}, .134f, F(.309, .394, .364), 12, 0, .187f);
        rod({0, .849f, .024f}, {0, .906f, .024f}, .213f, jade, 15, 4);
        rod({0, .90f, .024f}, {0, .911f, .024f}, .174f, ink, 14);
        if (!fine)
            return;
        rod({0, .223f, .024f}, {0, .276f, .024f}, .168f, cast, 12, 4);
        for (int i = 0; i < 13; ++i) {
            const F u = radial(float(pi) * 2.f * i / 13);
            rod({.157f * u.x, .245f, .024f + .157f * u.z}, {.199f * u.x, .869f, .024f + .199f * u.z}, .0095f,
                cast, 5, 4);
        }
        box({0, 1.067f, -.18f}, {.176, .181, .019}, cast);
        for (int j = 0; j < 3; ++j)
            box({0, 1.106f - .041f * j, -.168f}, {j == 2 ? .073f : .115f, .014, .008}, pearl);
    }
    // Rambuteau. A slatted flared litter bin, dark liner and brushed top.
    // The open mouth is recessed, so there is no coplanar cap on the rim.
    void tulipe() {
        const F graphite(.15, .20, .195), lining(.084, .113, .106);
        rod({0, -.048f, 0}, {0, .104f, 0}, .145f, graphite, 12, 4);
        rod({0, .096f, 0}, {0, .852f, 0}, .139f, lining, 14, 0, .184f);
        const int blades = fine ? 18 : 10;
        for (int j = 0; j < blades; ++j) {
            float a = 2.f * float(pi) * j / blades;
            F n = radial(a), u = glm::cross(U, n);
            F p = n * .154f + U * .089f, q = n * .208f + U * .915f;
            float w = fine ? .019f : .039f;
            F c = j % 3 == 0 ? F(.272, .332, .319) : F(.227, .277, .266);
            m.quad(p - w*u, p + w*u, q + w*u, q - w*u, c, 4);
            if (fine)
                m.quad(p + w*u, p + w*u - n*.011f, q + w*u - n*.011f, q + w*u, graphite, 4);
        }
        m.band(U*.937f, X, -Z, .166f, .22f, steel, 4, fine ? 18 : 10);
        if (!fine)
            return;
        for (int j = 0; j < blades; ++j) {
            auto d = radial(2.f * float(pi) * j / blades);
            auto e = radial(2.f * float(pi) * (j+1) / blades);
            m.quad(d*.22f+U*.896f, d*.22f+U*.937f, e*.22f+U*.937f, e*.22f+U*.896f, steel, 4);
            m.quad(d*.166f+U*.846f, e*.166f+U*.846f, e*.166f+U*.937f, d*.166f+U*.937f, graphite);
        }
        disk(.105f, .046f, .162f, graphite, 16, 4);
        box({0, .738, .204}, {.111, .126, .013}, cast);
        box({0, .734, .212}, {.061, .044, .005}, pearl);
        box({0, .767, .212}, {.072, .008, .005}, pearl);
    }
    void basket() {
        const F cane(.723, .421, .17), trim(.457, .217, .101);
        box({.124, .764, .572}, {.336, .025, .28}, trim);
        for (float side : {-1.f, 1.f}) {
            rod({.124f + side*.026f, .337f, .544f}, {.124f + side*.147f, .765f, .582f}, .009f, steel, 4, 4);
            auto corner = [&](float back, float h) {
                return F(.124f + side * (.165f + .02f*h), .764f + .225f*h,
                         .572f + back * (.14f + .018f*h));
            };
            if (fine)
                for (float z : {-1.f, 1.f})
                    rod(corner(z, 0), corner(z, 1), .012f, trim, 4);
            int slats = fine ? 5 : 1;
            for (int j = 0; j < slats; ++j) {
                float a = float(j) / slats, b = (j + (fine ? .83f : 1.f)) / slats;
                F c = j % 2 ? F(.836, .568, .266) : cane;
                m.quad(corner(side, a), corner(-side, a), corner(-side, b), corner(side, b), c);
                auto end = [&](float x, float h) {
                    return F(.124f + x * (.165f + .02f*h), .764f + .225f*h,
                             .572f + side * (.14f + .018f*h));
                };
                m.quad(end(-side, a), end(side, a), end(side, b), end(-side, b), c);
            }
            if (fine) {
                box({.124 + side*.185, .989, .572}, {.019,.019,.329}, trim);
                box({.124, .989, .572 + side*.158}, {.374,.019,.019}, trim);
            }
        }
        // Brackets tie the basket to the stem.
        for (float x : {.084f,.164f})
            rod({.123f, .91f, .326f}, {x,.925f,.436f}, .012f, slate, 4);
    }
    void racks() {
        for (float x : {-.789f, 0.f, .789f}) {
            for (float s : {-1.f, 1.f}) {
                rod({x, -.06f, s * .366f}, {x, .729f, s * .366f}, .025f, steel, 7, 4);
                rod({x, .729f, s * .366f}, {x, .809f, s * .286f}, .025f, steel, 7, 4);
                if (fine) {
                    rod({x, -.025f, s * .366f}, {x, .038f, s * .366f}, .052f, slate, 8, 4);
                    rod({x, .684f, s * .366f}, {x, .718f, s * .366f}, .028f, lagoon, 7);
                }
            }
            rod({x, .809f, -.292f}, {x, .809f, .292f}, .025f, steel, 7, 4);
            if (fine)
                rod({x, .348f, -.362f}, {x, .348f, .362f}, .013f, steel, 6, 4);
        }
        const bool shopper = kind == Kind::Courier;
        if (kind != Kind::Cycle && !shopper)
            return;
        const F paint = shopper ? F(.047, .494, .485) : orange;
        // A locked commuter, leaning beside the central stand. The bicycle
        // is separate from the simulated riders and has no animated wheels.
        const F rear(.124, .337, -.544), front(.124, .337, .544), crank(.122, .293, -.06),
            saddle(.123, .801, -.169), stem(.123, .765, .364);
        for (F hub : {rear, front}) {
            auto band = [&](float inner, float outer, F c) {
                const int n = fine ? 20 : 10;
                m.band(hub, U, Z, inner, outer, c, 0, n);
            };
            band(.304, .338, tyre);
            if (fine) {
                band(.289, .304, shopper ? pearl : silver);
                for (int j = 0; j < 6; ++j) {
                    float a = j * float(pi) / 6;
                    F d = .31f * (U * std::cos(a) + Z * std::sin(a));
                    rod(hub - d, hub + d, .004f, steel, 4);
                }
                rod(hub - .035f * X, hub + .035f * X, .038f, slate, 6, 4);
            }
        }
        rod(front, stem, .018f, steel, 6, 4);
        rod(stem, crank, .024f, paint, 6, 4);
        rod(stem, saddle, .021f, paint, 6);
        rod(rear, crank, .014f, slate, 6);
        rod(rear, saddle, .015f, paint, 6);
        rod(saddle, crank, .021f, paint, 6, 4);
        rod(saddle, {.123, .928, -.201}, .015f, steel, 6, 4);
        box({.123, .936, -.196}, {.122, .044, .211}, shopper ? timber : tyre);
        if (shopper)
            basket();
        rod(stem, {.123, 1.025, .295}, .017f, steel, 6, 4);
        rod({-.141, 1.026, .295}, {.387, 1.026, .295}, .017f, tyre, 6);
        if (fine) {
            rod(crank - .034f * X, crank + .034f * X, .094f, steel, 10, 4);
            rod(crank - .05f * X, crank + .05f * X, .083f, ink, 10);
            rod(rear - .07f * U, crank - .076f * U, .009f, ink, 4);
            m.band({.06, .705, -.179}, X, U, .092f, .117f, ink, 0, 12);
            box({.055, .79, -.172}, {.186, .04, .048}, lagoon);
        }
    }
    void poster(float x, float y, float z, float w, float h, bool paris) {
        auto v = [=](float u, float v, float offset = 0.f) {
            return F(x + (u - .5f) * w, y + (v - .5f) * h, z + offset);
        };
        auto strip = [&](float a, float b, float lo, float hi, F col, float offset) {
            m.quad(v(a, lo, offset), v(b, lo, offset), v(b, hi, offset), v(a, hi, offset), col);
        };
        strip(0, 1, 0, 1, paris ? F(.113, .253, .479) : lagoon, 0);
        if (!fine)
            return;
        // Unbranded travel artwork, composed entirely from geometry.
        type::write(m, U"LAC", v(.5, .868, .01), w * .149f, w * .655f, pearl, nullptr, 0);
        strip(.16, .84, .751, .765, paris ? amber : bronze, .005);
        rod(v(.734, .59, .006), v(.734, .59, .012), w * .176f, paris ? amber : F(.993, .799, .478), 14);
        m.tri(v(0, .27, .016), v(.85, .27, .016), v(.367, .722, .016), paris ? steel : jade);
        m.tri(v(.242, .583, .018), v(.492, .583, .018), v(.367, .722, .018), pearl);
        m.tri(v(.22, .224, .022), v(.993, .224, .022), v(.707, .504, .022), paris ? ink : cast);
        strip(0, 1, .058, .29, paris ? lagoon : violet, .025);
        strip(.16, .59, .186, .204, silver, .029);
        strip(.39, .92, .16, .173, pearl, .029);
        strip(.52, .63, .123, .14, pearl, .029);
        strip(0, 1, 0, .065, pearl, .03);
    }
    void shelter() {
        const bool paris = kind == Kind::Shelter;
        const F paint = paris ? cast : pine, accent = paris ? lagoon : F(.285, .652, .309);
        for (float x : {-1.602f, 1.602f}) {
            box({x, 1.188f, -.591f}, {.104f, 2.50f, .118f}, paint, 4);
            box({x, 2.348, 0}, {.097, .153, 1.54}, paint, 4);
            if (fine) {
                box({x, .062, -.591}, {.218, .203, .208}, slate);
                rod({x, 1.947, -.58}, {x, 2.348, .236}, .033f, steel, 7, 4);
            }
        }
        // A cantilevered roof leaves an open street side. Perth has a
        // shallow metal ridge, the Paris shelter a flat overhanging fascia.
        if (paris)
            box({0, 2.483, 0}, {3.752, .153, 1.63}, pearl);
        else {
            for (float q : {-1.f, 1.f})
                m.box({0, 2.526, q * .402}, {3.76, .116, .828}, steel, 4,
                      glm::mat3(X, {0, .989f, q * .147f}, {0, -q * .147f, .989f}));
            box({0, 2.595, 0}, {3.763, .093, .13}, paint);
        }
        box({0, 2.393, .796}, {3.763, .232, .065}, paint);
        box({0, 2.282, .796}, {3.763, .031, .067}, accent);
        box({0, .819, -.598}, {3.143, .106, .064}, paint);
        box({0, 2.295, -.598}, {3.143, .082, .064}, steel, 4);
        // An open rail above the windbreak keeps the FPV view through the
        // shelter. The opaque timetable and advertising case have collision.
        box({-.374, .477, -.599}, {2.331, .586, .038}, paris ? F(.249, .385, .39) : F(.32, .435, .399), 1);
        box({1.198, 1.23, -.522}, {.733, 2.049, .168}, paint, 4);
        box({1.198f, 1.23f, -.436f}, {.636f, 1.864f, .016f}, paris ? F(.113, .253, .479) : lagoon);
        box({-1.128, 1.62, -.51}, {.747, 1.18, .098}, slate);
        box({-1.128, 1.62, -.451}, {.661, 1.084, .023}, pearl);
        box({-.294, .42, -.299}, {1.879, .075, .405}, paris ? timber : steel);
        for (float x : {-1.071f, .475f})
            box({x, .193, -.299}, {.084, .49, .249}, paint, 4);
        box({-1.255, 2.797, .608}, {.833, .41, .109}, paris ? ink : pine);
        for (float x : {-1.52f, -.99f})
            box({x, 2.558, .608}, {.042, .239, .05}, paint);
        type::write(m, U"BUS", {-1.255, 2.797, .672}, .232f, .659f, pearl);
        if (!fine)
            return;
        box({0, 2.327, .609}, {2.01, .021, .123}, F(.683, .716, .645), 8);
        for (float y : {.952f, 1.142f})
            rod({-1.611, y, -.6}, {.849, y, -.6}, .018f, silver, 7, 4);
        for (float x : {-.921f, -.294f, .333f})
            box({x, .463, -.299}, {.614, .025, .401}, paris ? timber : steel);
        for (float x : {-1.252f, .662f})
            rod({x, .398, -.406}, {x, .63, -.212}, .018f, ink);
        box({-1.127, 2.064, -.427}, {.618, .133, .012}, accent);
        for (int j = 0; j < 6; ++j) {
            float y = 1.899f - .128f * j;
            box({-1.356f, y, -.423f}, {.108f, .072f, .016f},
                j % 3 == 0   ? orange
                : j % 3 == 1 ? lagoon
                             : violet);
            box({-1.109f, y, -.423f}, {.305f, .021f, .017f}, slate);
            box({-.892f, y, -.423f}, {.069f, .021f, .017f}, slate);
        }
        for (float x : {-1.752f, 1.752f}) {
            box({x, 2.407, .832}, {.046, .129, .013}, accent);
            box({x * .943f, 2.407, .832}, {.048, .129, .013}, pearl);
        }
    }
    void kiosk() {
        // Slender corner stiles surround a recessed news counter. Sloped
        // zinc cap, ribs, warm display shelves and readable press sign.
        box({0, .087, 0}, {2.445, .282, 1.719}, slate);
        box({0, 1.35, -.273}, {2.328, 2.46, 1.079}, cast);
        box({0, .555, .516}, {2.319, .916, .574}, jade);
        box({0, 1.029, .571}, {2.502, .087, .711}, timber);
        box({0, 1.718, .278}, {2.298, 1.268, .038}, ink);
        box({0, 2.481, 0}, {2.476, .352, 1.704}, jade);
        for (float s : {-1.f, 1.f}) {
            box({s * 1.153, 1.331, .666}, {.115, 2.425, .287}, cast, 4);
            box({s * 1.183, 1.324, -.047}, {.064, 2.306, 1.324}, F(.181, .285, .327), 1);
            if (fine) {
                box({s * 1.221, 1.29, -.048}, {.031, 2.17, .063}, jade);
                for (float h : {.225f, .931f, 1.624f, 2.313f})
                    box({s * 1.217, h, -.048}, {.032, .053, 1.365}, cast);
            }
        }
        box({0, 2.679, 0}, {2.986, .13, 2.219}, cast, 4);
        box({0, 2.606, 0}, {2.989, .031, 2.222}, bronze);
        const F top(0, 3.407, 0);
        for (float q : {-1.f, 1.f}) {
            m.tri({-1.47, 2.74, q * 1.086}, {1.47, 2.74, q * 1.086}, top, q > 0 ? jade : cast, 4);
            m.tri({q * 1.47, 2.74, -1.086}, {q * 1.47, 2.74, 1.086}, top, cast, 4);
            if (fine)
                for (float x : {-1.47f, -.73f, 0.f, .73f, 1.47f})
                    rod({x, 2.746f, q * 1.084f}, top, .015f, steel, 5, 4);
        }
        disk(3.43f, .109f, .099f, bronze);
        disk(3.5f, .088f, .061f, cast);
        box({0, 2.463, .87}, {1.904, .289, .062}, cast);
        type::write(m, U"PRESSE", {0, 2.464, .905}, .176f, 1.13f, pearl);
        for (float s : {-1.f, 1.f}) {
            box({s * .711f, 2.464f, .905f}, {.247f, .011f, .006f}, bronze);
            box({s * .882f, 2.464f, .905f}, {.039f, .039f, .009f}, bronze, 4);
        }
        if (!fine)
            return;
        poster(0, .534f, .815f, .511f, .781f, true);
        box({0, 2.291, .602}, {1.997, .035, .291}, F(.848, .693, .457), 8);
        constexpr F covers[]{orange, lagoon, violet, pearl, steel, bronze, jade};
        for (int j = 0; j < 3; ++j) {
            float y = 1.135f + j * .347f, z = .684f - j * .128f;
            box({0, y, z}, {2.151, .049, .156}, timber);
            for (int k = 0; k < 8; ++k) {
                float x = (k - 3.5f) * .265f;
                F c = covers[(k * 2 + j) % 7], text = c == pearl ? ink : pearl;
                int layout = (5 * k + 3 * j) % 4;
                float height = .239f + .015f * layout;
                box({x, y + .024f + .5f * height, z - .033f}, {.244, height, .063}, c);
                auto v = [=](float u, float v, float dz = 0.f) {
                    return F(x + (u - .5f) * .244f, y + .024f + v * height, z + .002f + dz);
                };
                auto band = [&](float a, float b, float lo, float hi, F col, float dz = 0.f) {
                    m.quad(v(a, lo, dz), v(b, lo, dz), v(b, hi, dz), v(a, hi, dz), col);
                };
                const F tint = covers[(k * 2 + j + 3) % 7];
                if (layout == 0) {
                    band(.045f, .95f, .71f, .94f, text);
                    for (int l = 0; l < 3; ++l) {
                        band(.096f, .894f - l * .14f, .862f - l * .054f, .889f - l * .054f, c, .002f);
                        band(.109f, .88f - l * .11f, .195f - l * .053f, .224f - l * .053f, text);
                    }
                    band(.105f, .898f, .284f, .675f, tint);
                } else if (layout == 1) {
                    band(.088f, .244f, .067f, .91f, text);
                    m.tri(v(.242, .142), v(.916, .142), v(.68, .687), tint);
                    m.tri(v(.602, .079, .002), v(.916, .079, .002), v(.903, .466, .002), text);
                    band(.324f, .897f, .777f, .866f, text);
                } else if (layout == 2) {
                    band(.037f, .96f, .094f, .263f, tint);
                    m.tri(v(.08, .27), v(.86, .27), v(.279, .728), text);
                    band(.098f, .79f, .849f, .927f, text);
                    band(.098f, .66f, .783f, .814f, text);
                } else {
                    band(.071f, .538f, .086f, .639f, tint);
                    band(.591f, .89f, .086f, .158f, text);
                    band(.591f, .844f, .198f, .224f, text);
                    band(.591f, .868f, .265f, .294f, text);
                    band(.071f, .916f, .738f, .93f, text);
                    band(.12f, .666f, .789f, .867f, c, .002f);
                }
            }
        }
        for (float x : {-.862f, -.558f, .558f, .862f})
            box({x, .529, .81}, {.052, .761, .046}, cast);
    }
};
} // namespace ik::furniture::detail

namespace ik::furniture {
inline Mesh model(int index) {
    detail::Model b{Kind(index / 2), bool(index % 2)};
    using enum Kind;
    switch (b.kind) {
    case Bench:
    case QuayBench:
    case Short:
    case Seat:
        b.seat();
        break;
    case Tulipe:
        b.tulipe();
        break;
    case Bin:
    case Recycle:
        b.bin();
        break;
    case Bollard:
    case Steel:
        b.post();
        break;
    case Courier:
    case Rack:
    case Cycle:
        b.racks();
        break;
    case Shelter:
    case Stop:
        b.shelter();
        break;
    case Kiosk:
        b.kiosk();
        break;
    default:
        break;
    }
    return std::move(b.m);
}
} // namespace ik::furniture
