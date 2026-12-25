#pragma once
#include "mesh.hpp"

namespace ik {
namespace transport {
// A patch is parameterised along its two edges. Inset glazing and its frames
// share vertices on the same ruled surface, including the sloped windscreens.
struct Panel {
    F a, b, c, d;
    F point(float u, float v) const { return glm::mix(glm::mix(a, b, u), glm::mix(d, c, u), v); }
    void fill(Mesh &m, F out, F col, float mat = 0) const {
        if (glm::dot(glm::cross(b - a, c - a), out) > 0)
            m.quad(a, b, c, d, col, mat);
        else
            m.quad(d, c, b, a, col, mat);
    }
    Panel part(float l, float r, float low = 0, float high = 1) const {
        return {point(l, low), point(r, low), point(r, high), point(l, high)};
    }
    void pane(Mesh &m, F out, F frame, F glass, bool detailed, float margin = .036f,
              float cabin = 1.f) const {
        if (!detailed) {
            fill(m, out, glass, 1);
            return;
        }
        part(0, margin).fill(m, out, frame);
        part(1 - margin, 1).fill(m, out, frame);
        part(margin, 1 - margin, 0, .07f).fill(m, out, ink);
        part(margin, 1 - margin, .9f, 1).fill(m, out, frame);
        part(margin, 1 - margin, .07f, .9f).fill(m, out, glass, cabin);
    }
};
// Tube caps share a seam at zero and 2 pi. Drop the zero-area closing
// triangles before uploading a mesh, including on the rotating wheels.
inline void finish(Mesh &m) {
    size_t dst = 0;
    for (size_t i = 0; i < m.idx.size(); i += 3) {
        const auto &a = m.v[m.idx[i]];
        F b = m.v[m.idx[i + 1]].p, c = m.v[m.idx[i + 2]].p;
        if (glm::dot(glm::cross(b - a.p, c - a.p), a.n) > 1.e-7f)
            for (size_t j = 0; j < 3; j++)
                m.idx[dst++] = m.idx[i + j];
    }
    m.idx.resize(dst);
}
constexpr F lamp{1, .88, .67}, tail{.84, .045, .02}, rubber{.063, .068, .075};
// The integer part stays compatible with the original materials. Fractions
// mark road-specific glass and lenses for the two actor vertex programs.
constexpr float screenGlass = 1.125f, sideGlass = 1.25f, highScreen = 1.375f, highSide = 1.4375f;
constexpr float indicator = 2.25f, stopLamp = 3.25f;
inline void wheel(Mesh &m, float s, float z, bool detailed, int style = 0) {
    float mat = z > 0 ? 6 : 7;
    F axis = s * X, center = -U * .47f + Z * z;
    if (!detailed) {
        m.tubeBetween(center + axis * .745f, center + axis * .95f, .32f, rubber, 8, mat);
        return;
    }
    // A continuous shoulder, rubber sidewall, diamond-cut alloy and recessed
    // brake disc. Adjacent runs share the same circumference and normals.
    constexpr int n = 16;
    constexpr F sidewall{.112, .113, .121}, steel{.69, .728, .735}, disc{.119, .137, .151};
    const int spokes = style % 3 == 0 ? 5 : style % 3 == 1 ? 7 : 6;
    F hub = center + axis * .952f;
    unsigned first = m.v.size();
    constexpr unsigned pitch = 8;
    for (unsigned k = 0; k < n; ++k) {
        float a = float(2 * pi * k / n);
        F u = U * cosf(a) + s * Z * sinf(a);
        auto ring = [&](float x, float r, F normal, F color) {
            m.add(center + axis * x + u * r, normal, color, mat);
        };
        F shoulder = glm::normalize(u + axis);
        ring(.745, .32, u, rubber);
        ring(.919, .32, shoulder, rubber);
        ring(.948, .289, axis, sidewall);
        ring(.949, .218, axis, rubber);
        ring(.950, .218, axis, steel);
        ring(.952, .194, axis, chrome);
        ring(.950, .194, axis, disc);
        ring(.745, .32, -axis, rubber);
        unsigned i = first + pitch * k, j = first + pitch * ((k + 1) % n);
        for (unsigned t : {0u, 1u, 2u, 4u}) {
            m.face(i + t, j + t, j + t + 1);
            m.face(i + t, j + t + 1, i + t + 1);
        }
        if (k >= 2) {
            m.face(first + 6, i - pitch + 6, i + 6);
            m.face(first + 7, i + 7, i - pitch + 7);
        }
    }
    for (int k = 0; k < spokes; ++k) {
        F u = turn(float(2 * pi * k / spokes), axis) * U, v = glm::cross(axis, u);
        F p = hub + axis * .003f + u * .026f, q = hub + axis * .006f + u * .202f + v * .025f;
        Panel{p - v * .035f, q - v * .012f, q + v * .019f, p + v * .029f}.fill(m, axis, steel, mat);
    }
    unsigned cap = m.v.size();
    for (unsigned i = 0; i < 8; i++) {
        float a = float(2 * pi * i / 8);
        m.add(hub + axis * .01f + .056f * (U * cosf(a) + s * Z * sinf(a)), axis, chrome, mat);
        if (i >= 2)
            m.face(cap, cap + i - 1, cap + i);
    }
}

// Split the lens itself, with no overlapping emissive decals. The amber end
// is a timed indicator. The remainder stays on as a running light.
inline void optics(Mesh &m, Panel lens, F out, bool front, bool detailed) {
    F color = front ? lamp : tail * .72f;
    if (!detailed) {
        lens.fill(m, out, color, front ? 2 : 3);
        return;
    }
    lens.part(.82f, 1).fill(m, out, amber, indicator);
    lens.part(0, .82f, .7f, 1).fill(m, out, color, front ? 2 : 3);
    lens.part(0, .82f, 0, .7f).fill(m, out, front ? F(.34, .39, .45) : tail * .52f, front ? 4 : 3);
    if (front) {
        F d = .005f * out;
        auto led = lens.part(.49f, .69f, .17f, .60f);
        Panel{led.a + d, led.b + d, led.c + d, led.d + d}.fill(m, out, ivory, 2);
    }
}
inline void plate(Mesh &m, F center, F out, unsigned number) {
    constexpr F blue{.07, .20, .48};
    auto strip = [&](float x, float width, float height, F color, float z) {
        F p = center + X * x + out * z;
        F u = .5f * width * X, v = .5f * height * U;
        Panel{p - u - v, p + u - v, p + u + v, p - u + v}.fill(m, out, color);
    };
    strip(0, .487f, .124f, ink, 0);
    strip(0, .475f, .109f, ivory, .003f);
    for (float side : {-1.f, 1.f})
        strip(.216f * side, .043f, .108f, blue, .005f);
    // Fictional IK-series fleet plates. Reverse the layout at the rear
    // so the digits are legible from either direction.
    auto stroke = [&](int slot, int x, int y, int dx, int dy) {
        F a = center + (.041f * slot + .012f * x) * out.z * X + .027f * y * U + .006f * out;
        F b = a + .012f * dx * out.z * X + .027f * dy * U;
        F w = glm::normalize(glm::cross(Z, b - a)) * .004f;
        Panel{a - w, b - w, b + w, a + w}.fill(m, out, ink);
    };
    stroke(-4, 0, -1, 0, 2);
    stroke(-3, -1, -1, 0, 2);
    stroke(-3, -1, 0, 2, 1);
    stroke(-3, -1, 0, 2, -1);
    for (int i : {-2, 2})
        stroke(i, -1, 0, 2, 0);
    constexpr int digit[]{63, 6, 91, 79, 102, 109, 125, 7, 127, 111};
    constexpr int segment[][4]{{-1, 1, 2, 0},  {1, 1, 0, -1}, {1, 0, 0, -1}, {-1, -1, 2, 0},
                               {-1, -1, 0, 1}, {-1, 0, 0, 1}, {-1, 0, 2, 0}};
    for (int i = 1; i >= -1; --i, number /= 10)
        for (unsigned j = 0; j < 7; ++j)
            if (digit[number % 10] & (1 << j)) {
                const auto &[x, y, dx, dy] = segment[j];
                stroke(i, x, y, dx, dy);
            }
    for (int i : {3, 4}) {
        stroke(i, -1, -1, 0, 2);
        stroke(i, -1, 1, 2, 0);
        stroke(i, -1, 0, 2, 0);
    }
    stroke(4, 1, 1, 0, -1);
    stroke(4, -1, 0, 2, -1);
}
} // namespace transport

// Local metres, forward +Z. Origin and clearance match the packed IKS3
// trajectories and the physics box in Car::touches. Wheel pivots stay fixed.
inline Mesh parisCar(int variant, F paint, bool detailed) {
    using namespace transport;
    Mesh m;
    // Each of the twelve original paint slots now owns a persistent profile.
    // Wheelbase and bumper offsets remain keyed to the packed road lights.
    struct Profile {
        float rear, front, rearRake, frontRake, roof, width;
    };
    constexpr Profile profiles[]{
        {-1.58f, 1.08f, .68f, .78f, .578f, .679f},                                           // coupe
        {-1.63f, 1.06f, .56f, .67f, .61f, .701f},                                            // taxi
        {-1.76f, 1.04f, .28f, .67f, .68f, .701f},  {-1.98f, 1.26f, .10f, .53f, .745f, .79f}, // panel van
        {-1.55f, 1.12f, .58f, .65f, .628f, .70f},  {-1.72f, 1.15f, .64f, .81f, .603f, .711f},
        {-1.71f, 1.02f, .41f, .74f, .60f, .672f},  {-1.94f, 1.26f, .15f, .64f, .701f, .746f}, // compact MPV
        {-1.96f, 1.13f, .19f, .68f, .666f, .716f},                                            // estate
        {-1.64f, 1.06f, .69f, .82f, .594f, .694f}, {-1.79f, 1.09f, .25f, .59f, .714f, .725f},
        {-1.89f, 1.15f, .26f, .68f, .688f, .753f}};
    const auto [rear, front, rearRake, frontRake, roof, rw] =
        profiles[unsigned(variant) % std::size(profiles)];
    bool taxi = variant == 1, hatch = variant % 4 == 2, van = variant == 3;
    bool estate = variant == 7 || variant == 8 || variant == 10 || variant == 11;
    bool panoramic = variant == 5 || variant == 6 || variant == 9;
    float back = hatch ? -1.96f : -2.18f, nose = hatch ? 2.04f : 2.18f;
    float rearRoof = rear + rearRake, frontRoof = front - frontRake;
    constexpr F glass{.125, .202, .257};
    // Drop the sill between the wheel arches. The inner skirt closes the
    // chassis behind each rotating wheel, leaving a narrow dark reveal.
    auto sill = [&](float a, float b, float w, float v, float ya, float yb) {
        for (float s : {-1.f, 1.f}) {
            F p(s * w, ya, a), q(s * v, yb, b), x(s * w, .047f, a), y(s * v, .047f, b);
            Panel door{p, q, y, x};
            if (detailed && a < 0 && b > 0) {
                float left = 0;
                for (float seam : {.041f, .41f, .956f}) {
                    door.part(left, seam).fill(m, s * X, paint * .91f, 4);
                    door.part(seam, seam + .006f).fill(m, s * X, rubber);
                    left = seam + .006f;
                }
                door.part(left, 1).fill(m, s * X, paint * .91f, 4);
                F d = s * .007f * X;
                Panel{p + d, q + d, q + d + .061f * U, p + d + .061f * U}.fill(m, s * X, ink);
            } else
                door.fill(m, s * X, paint * .91f, 4);
            Panel{x, y, {s * (v - .072f), .15f, b}, {s * (w - .072f), .15f, a}}.fill(m, s * X, paint, 4);
            if (detailed)
                Panel{p, q, {s * .71f, yb, b}, {s * .71f, ya, a}}.fill(m, -U, ink);
        }
    };
    float prev = back, width = .785f, low = -.55f;
    auto next = [&](float z, float w, float bottom) {
        sill(prev, z, width, w, low, bottom);
        prev = z;
        width = w;
        low = bottom;
    };
    for (float z : {-1.29f, 1.29f}) {
        if (detailed) {
            next(z - .37f, .91f, -.58f);
            for (int i = 0; i <= 8; i++) {
                float angle = pi * i / 8;
                next(z - .352f * cosf(angle), .91f, -.47f + .352f * sinf(angle));
            }
            next(z + .37f, .91f, -.58f);
        } else {
            next(z, .91f, -.57f);
        }
    }
    next(nose, .785f, -.55f);
    m.box({0, -.353f, (back + nose) * .5f}, {1.43f, .50f, nose - back - .01f}, rubber);
    // Flat shoulder between the tapered bonnet and boot and the cabin.
    auto lid = [&](float a, float b, float wa, float wb) {
        m.quad({-wa, .15f, a}, {-wb, .15f, b}, {wb, .15f, b}, {wa, .15f, a}, paint, 4);
    };
    float aft = detailed ? -1.66f : -1.29f, fore = -aft;
    float rearWidth = min(.80f, std::lerp(.713f, .838f, (rear - back) / (aft - back)));
    lid(back, aft, .713f, .838f);
    lid(aft, fore, .838f, .838f);
    lid(fore, nose, .838f, .713f);
    for (float s : {-1.f, 1.f}) {
        bool head = s > 0;
        float z = head ? nose : back;
        F out = s * Z;
        Panel{{-.785f, -.55f, z}, {.785f, -.55f, z}, {.785f, .047f, z}, {-.785f, .047f, z}}.fill(m, out,
                                                                                                 paint, 4);
        Panel{{-.785f, .047f, z}, {.785f, .047f, z}, {.713f, .15f, z}, {-.713f, .15f, z}}.fill(m, out, paint,
                                                                                               4);
        float b = head ? front : rear, t = head ? frontRoof : rearRoof;
        float half = head ? .80f : rearWidth;
        Panel screen{{-half, .15f, b}, {half, .15f, b}, {rw, roof, t}, {-rw, roof, t}};
        screen.pane(m, out, ink, glass, detailed, .038f, screenGlass);
        Panel{{-rw, roof, t}, {rw, roof, t}, {.56f, roof + .035f, t}, {-.56f, roof + .035f, t}}.fill(
            m, out, paint, 4);
        Panel side{{s * rearWidth, .15f, rear},
                   {s * .80f, .15f, front},
                   {s * rw, roof, frontRoof},
                   {s * rw, roof, rearRoof}};
        float divider = van ? .61f : estate ? .552f : .50f;
        if (van)
            side.part(0, divider).fill(m, s * X, paint, 4);
        else {
            if (estate && detailed)
                side.part(0, .177f).pane(m, s * X, ink, glass * .72f, true, .074f, sideGlass);
            side.part(estate && detailed ? .177f : 0.f, divider)
                .pane(m, s * X, ink, glass * .76f, detailed, .044f, sideGlass);
        }
        side.part(divider, 1).pane(m, s * X, ink, glass, detailed, .043f, sideGlass);
        for (float sign : {-1.f, 1.f}) {
            float x = sign * .765f;
            float depth = z + s * .018f;
            Panel lens{{sign * .346f, -.139f, depth},
                       {x, -.089f, depth},
                       {x, .036f, depth},
                       {sign * .385f, -.007f, depth}};
            optics(m, lens, out, head, detailed);
            wheel(m, s, 1.29f * sign, detailed, variant);
            if (detailed) {
                float edge = sign * .848f, at = z - .172f * s;
                Panel{lens.b, {edge, -.067f, at}, {edge, .018f, at}, lens.c}.fill(m, sign * X, amber,
                                                                                  indicator);
                if (head) {
                    // Two sculpted ribs meet the windscreen cowl.
                    F a(sign * .527f, .153f, front), b(sign * .407f, .153f, nose - .10f);
                    Panel{a, b, b + .035f * sign * X + .011f * U, a + .06f * sign * X + .017f * U}.fill(
                        m, U, paint, 4);
                }
            }
        }
        if (detailed) {
            auto patch = [&](Panel base, F tint, F offset, float mat = 0.f) {
                Panel{base.a + offset, base.b + offset, base.c + offset, base.d + offset}.fill(m, out, tint,
                                                                                               mat);
            };
            if (head) {
                for (float u : {.069f, .503f}) {
                    auto wiper = [&](float a, float b) { return screen.point(u + a, b); };
                    patch({wiper(0, .049f), wiper(.395f, .108f), wiper(.395f, .134f), wiper(0, .075f)}, ink,
                          .014f * out);
                }
                Panel grille{{-.301f, -.155f, z}, {.301f, -.155f, z}, {.36f, .006f, z}, {-.36f, .006f, z}};
                patch(grille, rubber, .009f * out);
                for (float h : {.07f, .47f, .87f})
                    patch(grille.part(.019f, .981f, h, h + .079f), chrome, .016f * out, 4);
                Panel intake{{-.677f, -.405f, z}, {.677f, -.405f, z}, {.586f, -.24f, z}, {-.586f, -.24f, z}};
                patch(intake, ink, .012f * out);
                for (float h : {.23f, .51f, .79f})
                    patch(intake.part(.076f, .924f, h, h + .051f), slate, .016f * out, 4);
            } else {
                patch(screen.part(.336f, .664f, .836f, .895f), tail, .014f * out, stopLamp);
                m.box({0, -.061f, z + s * .011f}, {.751f, .021f, .020f}, chrome, 4);
            }
            plate(m, {0, -.312f, z + s * .025f}, out, 23 + 31 * variant);
            m.box({0, -.505f, z + s * .009f}, {1.49f, .096f, .047f}, ink);
            m.box({s * .895f, .225f, front - .22f}, {.18f, .084f, .137f}, paint, 4);
            m.box({s * .848f, .188f, front - .225f}, {.149f, .076f, .048f}, ink);
            m.box({s * .90f, .226f, front - .292f}, {.142f, .063f, .009f}, chrome, 1);
            // A slim sill follows the taper to the rear pillar.
            Panel sill = side.part(.014f, .981f, .007f, .046f);
            F d = s * .008f * X;
            Panel{sill.a + d, sill.b + d, sill.c + d, sill.d + d}.fill(m, s * X, chrome, 4);
            for (float q : {-.72f, .0f})
                m.box({s * .911f, -.009f, q}, {.023f, .031f, .149f}, chrome, 4);
            if (estate)
                m.box({s * .56f, roof + .051f, (rearRoof + frontRoof) * .5f},
                      {.051f, .042f, frontRoof - rearRoof}, slate, 4);
        }
    }
    // Shallow crown, with a solid central roof for the taxi beacon.
    for (float s : {-1.f, 1.f})
        Panel{{s * rw, roof, rearRoof},
              {s * rw, roof, frontRoof},
              {s * .56f, roof + .035f, frontRoof},
              {s * .56f, roof + .035f, rearRoof}}
            .fill(m, U, paint, 4);
    Panel crown{{-.56f, roof + .035f, rearRoof},
                {.56f, roof + .035f, rearRoof},
                {.56f, roof + .035f, frontRoof},
                {-.56f, roof + .035f, frontRoof}};
    if (panoramic)
        crown.pane(m, U, ink, glass * .73f, detailed, .043f);
    else
        crown.fill(m, U, paint, 4);
    // Blend a slight convexity into the broad painted faces. Keep the
    // chamfered window reveals, wheel arches and door seams sharp.
    if (detailed)
        for (auto &v : m.v) {
            if (v.mat != 4 || v.c == chrome)
                continue;
            F p = v.p;
            if (abs(v.n.x) > .8f)
                v.n = glm::normalize(v.n + F(0, .36f * (p.y + .26f), .085f * p.z));
            else if (v.n.y > .75f)
                v.n = glm::normalize(v.n + F(.23f * p.x, 0, .046f * p.z));
            else if (abs(v.n.z) > .8f)
                v.n = glm::normalize(v.n + F(.31f * p.x, .42f * (p.y + .22f), 0));
        }
    if (taxi) {
        m.box({0, .708f, -.22f}, {.54f, .133f, .21f}, ivory, 2);
        if (detailed) {
            m.box({0, .657f, -.22f}, {.595f, .024f, .248f}, ink);
            m.box({0, .68f, -.22f}, {.52f, .013f, .216f}, {.03, .54, .24}, 2);
            // Double-sided taxi lettering, legible from either approach.
            for (float side : {-1.f, 1.f}) {
                auto stroke = [&](float ax, float ay, float bx, float by) {
                    F a(ax * side, .716f + ay, -.22f + side * .111f);
                    F b(bx * side, .716f + by, -.22f + side * .111f);
                    F w = glm::normalize(glm::cross(Z, b - a)) * .006f;
                    Panel{a - w, b - w, b + w, a + w}.fill(m, Z * side, ink);
                };
                stroke(-.149, .035, -.083, .035);
                stroke(-.116, .035, -.116, -.035);
                stroke(-.068, -.035, -.037, .035);
                stroke(-.037, .035, -.006, -.035);
                stroke(-.056, -.010, -.019, -.010);
                stroke(.013, .035, .075, -.035);
                stroke(.013, -.035, .075, .035);
                stroke(.11, .035, .11, -.035);
            }
        }
    }
    transport::finish(m);
    return m;
}

// River launch. The low glass lounge and open foredeck fit below 2.18 m.
// Only the aft wheelhouse may rise above that height on these routes.
inline Mesh parisCruise(int variant, bool detailed) {
    using namespace transport;
    Mesh m;
    F trim = variant % 2 ? F(.05, .34, .43) : F(.76, .14, .08);
    constexpr F teak{.61, .393, .233}, hullBlue{.073, .155, .224}, glass{.18, .335, .411};
    // Half-breadths at each station. Flare the topsides from the waterline
    // and carry the boot stripe, rubbing strake and rail around the bow.
    constexpr F2 stations[] = {{1.84, -11.5}, {2.39, -10.65}, {2.46, -8.8}, {2.46, 6.7},
                               {2.31, 8.9},   {1.78, 10.36},  {.74, 11.31}, {.21, 11.5}};
    auto edge = [&](F a, F b, F out) {
        auto strip = [&](float lo, float hi, float w, float v, F paint) {
            auto at = [](F p, float h, float f) { return F(p.x * f, h, p.z * f); };
            Panel{at(a, lo, w), at(b, lo, w), at(b, hi, v), at(a, hi, v)}.fill(m, out, paint);
        };
        strip(-.10f, .13f, .87f, .94f, hullBlue);
        strip(.13f, .47f, .94f, .99f, ivory);
        strip(.47f, .55f, .99f, 1, ink);
        strip(.55f, .69f, 1, 1, trim);
        strip(.69f, .75f, 1, 1, ivory);
        auto rail = [](F p) { return F(p.x * .958f, 0, p.z * .98f); };
        a = rail(a);
        b = rail(b);
        m.tubeBetween(a + U * 1.57f, b + U * 1.57f, .033f, ivory, detailed ? 6 : 3, 4);
        if (detailed) {
            m.tubeBetween(a + U * 1.17f, b + U * 1.17f, .018f, chrome, 4, 4);
            int posts = int(ceilf(glm::distance(a, b) / 1.52f));
            for (int i = 1; i <= posts; i++)
                m.box(glm::mix(a, b, float(i) / posts) + U * 1.16f, {.04, .82, .04}, chrome, 4);
        }
    };
    for (unsigned i = 1; i < std::size(stations); i++) {
        float w = stations[i - 1].x, z = stations[i - 1].y;
        float v = stations[i].x, t = stations[i].y;
        m.quad({-w, .75f, z}, {-v, .75f, t}, {v, .75f, t}, {w, .75f, z}, teak * (i % 2 ? .97f : 1.f));
        for (float s : {-1.f, 1.f})
            edge({s * w, 0, z}, {s * v, 0, t}, X * s);
    }
    edge({-1.84, 0, -11.5}, {1.84, 0, -11.5}, -Z);
    edge({-.21, 0, 11.5}, {.21, 0, 11.5}, Z);
    // Faceted glass lounge with a continuous central spine and inset glazing.
    constexpr F2 arch[] = {{-2.04, .98}, {-2.04, 1.71}, {-1.65, 2.038}, {-.28, 2.145},
                           {.28, 2.145}, {1.65, 2.038}, {2.04, 1.71},   {2.04, .98}};
    constexpr float aft = -4.85f, bow = 2.91f;
    m.box({0, .862f, -.97f}, {4.08f, .236f, 7.76f}, ivory);
    int bays = detailed ? 8 : 1;
    for (unsigned i = 1; i < std::size(arch); i++) {
        F a(arch[i - 1], 0), b(arch[i], 0), normal = glm::cross(Z, b - a);
        for (int j = 0; j < bays; j++) {
            F z = Z * std::lerp(aft, bow, float(j) / bays), t = Z * std::lerp(aft, bow, float(j + 1) / bays);
            Panel p{a + z, a + t, b + t, b + z};
            if (i == 4)
                p.fill(m, U, ivory);
            else
                p.pane(m, normal, ivory, glass * ((j + i) % 3 ? .96f : 1.04f), detailed, .026f);
        }
    }
    for (float s : {-1.f, 1.f}) {
        float z = s > 0 ? bow : aft;
        for (int i = 0; i < 3; i++) {
            F2 a = arch[i], b = arch[i + 1];
            Panel{{a.x, a.y, z}, {-a.x, a.y, z}, {-b.x, b.y, z}, {b.x, b.y, z}}.fill(m, Z * s, glass, 1);
        }
        // Raised pilothouse with canted windshield and a two-tone visor.
        float end = -7.045f + s * 1.955f;
        Panel{{-1.85, 1.93, end},
              {1.85, 1.93, end},
              {1.935, 3.027, end + s * .068f},
              {-1.935, 3.027, end + s * .068f}}
            .pane(m, s * Z, ivory, glass, detailed);
        Panel wall{{s * 1.85f, 1.93, -9},
                   {s * 1.85f, 1.93, -5.09},
                   {s * 1.935f, 3.027, -5.022},
                   {s * 1.935f, 3.027, -9.068}};
        for (int i = 0; i < 3; i++)
            wall.part(i / 3.f, (i + 1) / 3.f).pane(m, s * X, ivory, glass, detailed);
        for (float x : {-.48f, .48f}) {
            F base(x, .75f, s > 0 ? 11.024f : -11.22f);
            if (detailed)
                m.box(base + U * .16f, {.072, .32, .073}, slate);
            m.box(base + U * .362f, {.258f, .122f, .16f}, s > 0 ? lamp : tail, s > 0 ? 2 : 3);
        }
    }
    m.box({0, 1.34, -7.045}, {3.70, 1.18, 3.91}, ivory);
    m.box({0, 3.075, -7.045}, {4.14, .122, 4.27}, trim);
    m.box({0, 3.17, -7.045}, {4.06, .07, 4.19}, ivory);
    m.box({0, 3.33, -7.045}, {1.07, .25, .69}, chrome, 4);
    // Slatted open-air seating either side of the centre aisle.
    int passengers = 0;
    for (float s : {-1.f, 1.f}) {
        for (int row = 0; row < 6; row++) {
            float z = 3.55f + row * .88f;
            F p(s * 1.10f, 1.128f, z);
            if (detailed)
                m.box(p - U * .095f, {1.51, .19, .42}, ivory);
            else
                m.quad(p + F(-.755, 0, -.21), p + F(-.755, 0, .21), p + F(.755, 0, .21), p + F(.755, 0, -.21),
                       ivory);
            m.box(p + F(0, .176f, -.197f), {1.51, .44, .078}, trim, 0, turn(-.16f, X));
            if (!detailed)
                continue;
            for (float q : {-.53f, .53f})
                m.box(p + F(q, -.287f, 0), {.087, .207, .255}, slate);
            for (int j = -1; j <= 1; j++) {
                F seat = p + X * (.5f * j);
                m.box(seat + U * .022f, {.471, .044, .405}, trim * .90f);
                unsigned id = (row * 6 + j + 1 + (s > 0 ? 3 : 0)) + unsigned(variant) * 61;
                if (unit(id + 331) > .47 || passengers >= 21)
                    continue;
                ++passengers;
                // Seated passengers in small groups, with individual jackets,
                // faces and hair. Their silhouettes stay within the low deck.
                F jacket = std::array<F, 5>{slate, ivory, amber, F(.16, .42, .50), F(.51, .21, .23)}[id % 5];
                F skin = glm::mix(F(.41, .241, .15), F(.95, .743, .56), float(unit(id + 39)));
                F chest = seat + U * .044f;
                m.tubeBetween(chest, chest + U * .446f, .143f, jacket, 6, 0, .187f);
                F head = chest + F(.033f * s, .563f, .023f);
                m.disk(head, .116f, .218f, skin, 7);
                m.tubeBetween(head + .039f * U, head + .141f * U, .13f, id % 3 ? ink : teak, 7, 0, .08f);
                m.box(seat + F(0, .109, .186), {.28, .125, .353}, slate);
                for (float side : {-1.f, 1.f}) {
                    m.box(seat + F(side * .075f, -.097, .30), {.114, .344, .114}, ink);
                    m.box(chest + F(side * .16f, .245, .052), {.09, .284, .108}, jacket * .91f, 0,
                          turn(-.48f, X));
                    m.box(chest + F(side * .145f, .12, .19), {.081, .083, .176}, skin);
                }
            }
        }
        if (!detailed)
            continue;
        // Side fenders, striped lifebuoys, wheelhouse mullions and skylights.
        for (int j = 0; j < 6; j++)
            m.disk({s * 2.355f, .606f, -8.33f + j * 2.92f}, .123f, .625f, rubber, 7);
        for (float z : {-6.95f, 1.86f, 7.67f}) {
            F p(s * 2.401f, 1.254f, z);
            for (int j = 0; j < 8; j++)
                m.band(p, U, s * Z, .193f, .307f, j % 2 ? ivory : amber, 0, 4, j * pi / 4, (j + 1) * pi / 4);
        }
        for (float x : {-.65f, .65f})
            m.box({x, 2.48f, -7.045f + s * 1.994f}, {.055f, 1.07f, .066f}, ivory, 0, turn(s * .064f, X));
        for (int j = 0; j < 3; j++)
            m.box({s * 1.21f, 3.229f, -8.14f + 1.09f * j}, {.773f, .049f, .717f}, glass, 1);
    }
    if (detailed) {
        for (int j = -10; j <= 10; j++)
            m.quad({j * .193f - .006f, .754f, 2.936f}, {j * .193f - .006f, .754f, 9.596f},
                   {j * .193f + .006f, .754f, 9.596f}, {j * .193f + .006f, .754f, 2.936f}, teak * .58f);
        // Stern ensign, kept below the strike envelope.
        m.tubeBetween({0, .75, -10.64}, {0, 2.155, -10.64}, .024, chrome, 6, 4);
        for (int i = 0; i < 3; i++) {
            F a(.116f * i, 2.108f - .025f * i, -10.64f - .21f * i);
            F b = a + F(.116, -.025, -.21);
            m.quad(a, b, b - U * .411f, a - U * .411f, i == 0 ? F(.045, .15, .39) : i == 1 ? ivory : red);
        }
    }
    transport::finish(m);
    return m;
}
} // namespace ik
