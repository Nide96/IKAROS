#pragma once
#include "paris_transport.hpp"

namespace ik {
// Electric neighbourhood shuttle, delivery van and dark saloon taxi.
// The two high bodies share the IKS3 axle and light positions. Their roof
// equipment stays below local y=1.15, including the ventilation cowling.
inline Mesh parisVan(int variant, bool detailed) {
    using namespace transport;
    if (variant == 2)
        return parisCar(1, {.064f, .092f, .144f}, detailed);
    const bool bus = variant == 0;
    constexpr F white{.90f, .935f, .953f}, blue{.088f, .435f, .79f}, navy{.042f, .168f, .355f},
        glass{.082f, .161f, .215f}, mango{1.f, .574f, .094f};
    const F paint = bus ? white : F(.874f, .85f, .794f);
    constexpr float end = 2.18f, width = .91f, belt = .052f, shoulder = .836f, top = .979f, roof = 1.053f;
    const float cab = bus ? end : 1.535f, brow = bus ? 1.866f : .91f;
    constexpr float aft = -2.083f, bevel = .13f, faceWidth = width - bevel;
    const float rake = bus ? bevel : 0.f;
    Mesh m;
    // The arch is a cut in the body, not a dark disc over the tyre. Even the
    // low-detail four-segment opening clears the rotating tread.
    m.box({0, -.355f, 0}, {1.43f, .50f, 4.34f}, rubber);
    for (float s : {-1.f, 1.f}) {
        F out = s * X;
        auto point = [s](float z, float y) { return F(s * width, y, z); };
        F last = point(-end + bevel, -.58f);
        auto skirt = [&](float z, float y) {
            F next = point(z, y);
            Panel{last, next, point(z, -.086f), point(last.z, -.086f)}.fill(m, out, bus ? blue : paint * .89f,
                                                                            4);
            if (detailed)
                Panel{last, next, next - .2f * out, last - .2f * out}.fill(m, -U, rubber);
            last = next;
        };
        for (float axle : {-1.29f, 1.29f}) {
            const int steps = detailed ? 8 : 4;
            skirt(axle - .381f, -.58f);
            for (int i = 0; i <= steps; ++i) {
                float a = float(pi) * i / steps;
                skirt(axle - .352f * cosf(a), -.47f + .352f * sinf(a));
            }
            skirt(axle + .381f, -.58f);
            wheel(m, s, axle, detailed, bus ? 2 : 1);
        }
        skirt(end - bevel, -.58f);
        Panel{point(-end + bevel, -.086f), point(end - bevel, -.086f), point(end - bevel, belt),
              point(-end + bevel, belt)}
            .fill(m, out, bus ? navy : slate);

        Panel side{point(-end + bevel, belt),
                   point(cab - rake, belt),
                   {s * shoulder, top, brow - rake},
                   {s * shoulder, top, aft + bevel}};
        if (bus) {
            // The folding door on the kerb side continues below the sill.
            side.part(0, .315f).pane(m, out, ink, glass, detailed, .036f, highSide);
            side.part(.315f, .51f).pane(m, out, ink, glass, detailed, .036f, highSide);
            if (s < 0) {
                if (!detailed)
                    m.box({s * .913f, -.246f, side.point(.625f, 0).z}, {.014f, .605f, .936f}, ink);
                for (float l : {.51f, .625f}) {
                    side.part(l, l + .115f).pane(m, out, ink, glass, detailed, .065f);
                    if (detailed) {
                        float a = side.point(l + .0575f, 0).z;
                        m.box({s * .913f, -.246f, a}, {.014f, .605f, .465f}, ink);
                        m.box({s * .922f, -.209f, a}, {.009f, .407f, .38f}, glass, 1);
                    }
                }
            } else
                side.part(.51f, .74f).pane(m, out, ink, glass, detailed, .036f, highSide);
            side.part(.74f, 1).pane(m, out, ink, glass, detailed, .036f, highSide);
            if (detailed) {
                // Two tones of the belt line and the charging socket cover.
                m.box({s * .913f, -.024f, -.967f}, {.012f, .022f, 1.99f}, white);
                m.box({s * .915f, -.29f, -1.835f}, {.018f, .181f, .166f}, navy);
                // Charging hatch, side marker and fleet stripe. The folding
                // doors occupy the forward part of the opposite flank.
                for (float z : {-1.90f, 1.90f})
                    m.box({s * .913f, -.176f, z}, {.017f, .027f, .103f}, amber, 2);
                auto flank = [&](float a, float y) { return F(s * .919f, y, a); };
                auto stripe = [&](float a, float height, F tint) {
                    Panel{flank(a, -.485f), flank(a + height, -.485f), flank(a + height + .34f, -.151f),
                          flank(a + .34f, -.151f)}
                        .fill(m, out, tint);
                };
                stripe(-.806f, .128f, white);
                stripe(-.634f, .067f, cyan);
                if (s > 0) {
                    for (float z : {.12f, .774f})
                        Panel{flank(z, -.539f), flank(z + .014f, -.539f), flank(z + .014f, -.092f),
                              flank(z, -.092f)}
                            .fill(m, out, navy);
                    m.box({s * .918f, -.187f, .241f}, {.021f, .037f, .169f}, ink);
                }
            }
        } else {
            // Contrasting diagonal cargo stripes share edges with the metal
            // panels. There are no coplanar decals to flicker at distance.
            auto stripe = [&](float a, float b, F color) {
                Panel{side.point(a, 0), side.point(b, 0), side.point(b + .12f, 1), side.point(a + .12f, 1)}
                    .fill(m, out, color);
            };
            Panel{side.a, side.point(.095f, 0), side.point(.215f, 1), side.d}.fill(m, out, paint);
            stripe(.095f, .174f, amber);
            stripe(.174f, .187f, paint);
            stripe(.187f, .232f, mango);
            Panel{side.point(.232f, 0), side.point(.65f, 0), side.point(.65f, 1), side.point(.352f, 1)}.fill(
                m, out, paint);
            side.part(.65f, 1).pane(m, out, ink, glass, detailed, .036f, highSide);
            if (detailed) {
                // A folded parcel pictogram laid on the sloped flank.
                auto emblem = [&](float u, float v) -> F {
                    return side.point(.463f + u * .072f, .5f + v * .231f) + out * .006f;
                };
                F l = emblem(-1, .49f), r = emblem(1, .49f), c = emblem(0, .05f), b = emblem(0, -.99f);
                Panel{l, emblem(0, .99f), r, c}.fill(m, out, mango);
                Panel{l, c, b, emblem(-1, -.51f)}.fill(m, out, amber);
                Panel{c, r, emblem(1, -.51f), b}.fill(m, out, navy);
                m.box({s * .914f, -.175f, -.16f}, {.021f, .061f, .245f}, ink);
                m.box({s * .914f, -.175f, .46f}, {.021f, .061f, .177f}, ink);
                m.box({s * .912f, -.506f, 0}, {.023f, .091f, 1.78f}, slate);
            }
        }
        Panel{side.d, side.c, {s * .71f, roof, brow}, {s * .71f, roof, aft}}.fill(m, U, bus ? blue : paint);
        if (detailed) {
            const float z = cab - .31f;
            m.box({s * .915f, .289f, z}, {.136f, .176f, .128f}, ink);
            m.box({s * .925f, .289f, z - .064f}, {.095f, .134f, .016f}, chrome, 1);
        }
    }

    // The flat front of the shuttle contrasts with the short bonnet of the van.
    if (!bus) {
        Panel{
            {-width, belt, cab}, {width, belt, cab}, {width, belt, end - bevel}, {-width, belt, end - bevel}}
            .fill(m, U, paint);
        Panel{{-width, belt, end - bevel},
              {width, belt, end - bevel},
              {faceWidth, belt, end},
              {-faceWidth, belt, end}}
            .fill(m, U, paint);
    }
    for (float s : {-1.f, 1.f}) {
        const bool front = s > 0;
        const float z = s * end, base = front ? cab : -end, crown = front ? brow : aft;
        F out = s * Z;
        const float cut = front ? rake : bevel, bottom = width - cut, upper = shoulder - cut;
        Panel face{
            {-faceWidth, -.58f, z}, {faceWidth, -.58f, z}, {faceWidth, belt, z}, {-faceWidth, belt, z}};
        face.part(0, 1, 0, .18f).fill(m, out, ink);
        face.part(0, 1, .18f, 1).fill(m, out, bus ? blue : paint, 4);
        Panel screen{{-bottom, belt, base}, {bottom, belt, base}, {upper, top, crown}, {-upper, top, crown}};
        if (bus) {
            screen.part(0, 1, 0, .77f).pane(m, out, ink, glass, detailed, .036f, highScreen);
            screen.part(0, 1, .77f, 1).fill(m, out, ink);
            if (detailed) {
                // Amber route number 42, readable at both ends.
                for (int digit = 0; digit < 2; ++digit) {
                    float x = .5f + s * (digit - .5f) * .087f;
                    auto led = [&](float a, float b, float w, float h) {
                        auto q = screen.part(x + a * s - w, x + a * s + w, b - h, b + h);
                        F d = out * .009f;
                        Panel{q.a + d, q.b + d, q.c + d, q.d + d}.fill(m, out, amber, 2);
                    };
                    led(0, .884f, .03f, .011f);
                    led(.026f, .925f, .007f, .029f);
                    if (!digit) {
                        led(-.026f, .925f, .007f, .029f);
                        led(.026f, .843f, .007f, .029f);
                    } else {
                        led(0, .966f, .03f, .011f);
                        led(0, .802f, .03f, .011f);
                        led(-.026f, .843f, .007f, .029f);
                    }
                }
            }
        } else if (front)
            screen.pane(m, out, ink, glass, detailed, .036f, highScreen);
        else {
            screen.part(0, .494f).fill(m, out, paint);
            screen.part(.494f, .506f).fill(m, out, slate);
            screen.part(.506f, 1).fill(m, out, paint);
            if (detailed)
                m.box({.13f, -.009f, -2.185f}, {.193f, .057f, .032f}, ink);
        }
        Panel{{-upper, top, crown}, {upper, top, crown}, {.71f, roof, crown}, {-.71f, roof, crown}}.fill(
            m, out, bus ? blue : paint);
        for (float sign : {-1.f, 1.f}) {
            // The four chamfers connect the belt, windscreens and roof
            // without a second skin behind the glass or the running lights.
            Panel corner{{sign * width, -.58f, z - s * bevel},
                         {sign * faceWidth, -.58f, z},
                         {sign * faceWidth, belt, z},
                         {sign * width, belt, z - s * bevel}};
            if (detailed) {
                float y = front ? .66f : .34f;
                corner.part(0, 1, 0, y).fill(m, out, bus ? blue : paint);
                corner.part(0, 1, .93f, 1).fill(m, out, ink);
                corner.part(0, .13f, y, .93f).fill(m, out, ink);
                corner.part(.87f, 1, y, .93f).fill(m, out, ink);
            } else
                corner.fill(m, out, bus ? blue : paint);
            if (cut > 0) {
                F a(sign * upper, top, crown), b(sign * shoulder, top, crown - s * cut),
                    c(sign * .71f, roof, crown);
                Panel{corner.d, corner.c, a, b}.fill(m, out, bus ? ink : paint);
                if (sign * s > 0)
                    m.tri(a, b, c, bus ? blue : paint);
                else
                    m.tri(b, a, c, bus ? blue : paint);
            }
            auto at = [&](float x, float y) { return F(sign * x, y, z + s * .018f); };
            optics(m, {at(.382f, -.123f), at(.755f, -.091f), at(.755f, .017f), at(.406f, -.009f)}, out, front,
                   detailed);
            if (detailed)
                corner.part(.13f, .87f, front ? .66f : .34f, .93f)
                    .fill(m, out, front ? amber : tail * .72f, front ? indicator : 3);
        }
        if (detailed) {
            if (front) {
                for (float u : {.07f, .51f}) {
                    auto wiper = [&](float x, float y) -> F { return screen.point(u + x, y) + out * .012f; };
                    Panel{wiper(0, .064f), wiper(.376f, .117f), wiper(.376f, .139f), wiper(0, .086f)}.fill(
                        m, out, rubber);
                }
                m.box({0, -.075f, 2.182f}, {.70f, .105f, .023f}, ink);
                m.box({0, -.076f, 2.196f}, {.641f, .018f, .008f}, bus ? cyan : chrome, 4);
                m.box({0, -.418f, 2.184f}, {1.17f, .064f, .021f}, ink);
            } else {
                auto lamp = screen.part(.318f, .682f, .682f, .738f);
                F d = out * .013f;
                Panel{lamp.a + d, lamp.b + d, lamp.c + d, lamp.d + d}.fill(m, out, tail, stopLamp);
            }
            plate(m, {0, -.306f, s * 2.196f}, out, bus ? 42 : 137);
            m.box({0, -.535f, s * 2.191f}, {1.545f, .086f, .054f}, rubber);
        }
    }
    Panel{{-.71f, roof, aft}, {.71f, roof, aft}, {.71f, roof, brow}, {-.71f, roof, brow}}.fill(m, U, paint);
    // Visible from the drone above. Fit the rooftop equipment to the swept box.
    if (bus) {
        m.box({0, 1.095f, -.281f}, {1.15f, .102f, 1.61f}, chrome);
        if (detailed)
            for (int i = 0; i < 9; ++i)
                m.box({0, 1.146f, -.916f + i * .109f}, {.941f, .008f, .047f}, slate);
    } else {
        for (float s : {-1.f, 1.f})
            m.box({s * .59f, 1.09f, -.569f}, {.073f, .097f, 2.585f}, slate);
        if (detailed)
            for (float z : {-1.38f, .36f})
                m.box({0, 1.128f, z}, {1.52f, .042f, .074f}, chrome, 4);
    }
    if (detailed) {
        for (auto &v : m.v) {
            if (v.mat == highScreen || (v.mat == 4 && std::abs(v.n.z) > .88f))
                v.n = glm::normalize(v.n + F(.18f * v.p.x, .18f * v.p.y, 0));
            else if (v.mat == highSide || (v.mat == 4 && std::abs(v.n.x) > .88f))
                v.n = glm::normalize(v.n + F(0, .27f * v.p.y, .053f * v.p.z));
        }
    }
    transport::finish(m);
    return m;
}
} // namespace ik
