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
    void pane(Mesh &m, F out, F frame, F glass, bool detailed, float margin = .036f) const {
        if (!detailed) {
            fill(m, out, glass, 1);
            return;
        }
        part(0, margin).fill(m, out, frame);
        part(1 - margin, 1).fill(m, out, frame);
        part(margin, 1 - margin, 0, .07f).fill(m, out, ink);
        part(margin, 1 - margin, .9f, 1).fill(m, out, frame);
        part(margin, 1 - margin, .07f, .9f).fill(m, out, glass, 1);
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
inline void wheel(Mesh &m, float s, float z, bool detailed) {
    float mat = z > 0 ? 6 : 7;
    F axis = s * X, p = axis * .95f - U * .47f + Z * z;
    m.tubeBetween(p - axis * .205f, p, .32f, rubber, detailed ? 16 : 8, mat);
    if (!detailed)
        return;
    m.band(p + axis * .003f, U, s * Z, .19f, .216f, chrome, mat, 16);
    m.tubeBetween(p, p + axis * .004f, .191f, slate, 12, mat);
    for (int k = 0; k < 5; k++) {
        F u = turn(2 * pi * k / 5, axis) * U, v = glm::cross(axis, u);
        F hub = p + axis * .007f, end = hub + u * .195f;
        m.quad(hub - v * .026f, end - v * .012f, end + v * .025f, hub + v * .026f, ivory, mat);
    }
    m.tubeBetween(p + axis * .008f, p + axis * .014f, .056f, chrome, 8, mat);
}
} // namespace transport

// Local metres, forward +Z. Origin and clearance match the packed IKS3
// trajectories and the physics box in Car::touches. Wheel pivots stay fixed.
inline Mesh parisCar(int variant, F paint, bool detailed) {
    using namespace transport;
    Mesh m;
    bool taxi = variant % 4 == 1, hatch = variant % 4 == 2, van = variant % 4 == 3;
    float back = hatch ? -1.96f : -2.18f, nose = hatch ? 2.04f : 2.18f;
    float rear = van ? -1.98f : hatch ? -1.76f : -1.55f, front = van ? 1.26f : 1.04f;
    float rearRoof = rear + (van ? .10f : hatch ? .28f : .61f), frontRoof = front - (van ? .53f : .67f);
    float roof = van ? .745f : hatch ? .68f : .61f, rw = van ? .79f : .701f;
    constexpr F glass{.15, .236, .297};
    // Drop the sill between the wheel arches. The inner skirt closes the
    // chassis behind each rotating wheel, leaving a narrow dark reveal.
    auto sill = [&](float a, float b, float w, float v, float ya, float yb) {
        for (float s : {-1.f, 1.f}) {
            F p(s * w, ya, a), q(s * v, yb, b), x(s * w, .047f, a), y(s * v, .047f, b);
            Panel{p, q, y, x}.fill(m, s * X, paint * .91f);
            Panel{x, y, {s * (v - .072f), .15f, b}, {s * (w - .072f), .15f, a}}.fill(m, s * X, paint);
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
        m.quad({-wa, .15f, a}, {-wb, .15f, b}, {wb, .15f, b}, {wa, .15f, a}, paint);
    };
    float aft = detailed ? -1.66f : -1.29f, fore = -aft;
    float rearWidth = min(.80f, std::lerp(.713f, .838f, (rear - back) / (aft - back)));
    lid(back, aft, .713f, .838f);
    lid(aft, fore, .838f, .838f);
    lid(fore, nose, .838f, .713f);
    for (float s : {-1.f, 1.f}) {
        bool head = s > 0;
        float z = head ? nose : back;
        Panel{{-.785f, -.55f, z}, {.785f, -.55f, z}, {.785f, .047f, z}, {-.785f, .047f, z}}.fill(m, s * Z,
                                                                                                 paint);
        Panel{{-.785f, .047f, z}, {.785f, .047f, z}, {.713f, .15f, z}, {-.713f, .15f, z}}.fill(m, s * Z,
                                                                                               paint);
        float b = head ? front : rear, t = head ? frontRoof : rearRoof;
        float half = head ? .80f : rearWidth;
        Panel{{-half, .15f, b}, {half, .15f, b}, {rw, roof, t}, {-rw, roof, t}}.pane(m, s * Z, paint, glass,
                                                                                     detailed);
        Panel{{-rw, roof, t}, {rw, roof, t}, {.56f, roof + .035f, t}, {-.56f, roof + .035f, t}}.fill(m, s * Z,
                                                                                                     paint);
        Panel side{{s * rearWidth, .15f, rear},
                   {s * .80f, .15f, front},
                   {s * rw, roof, frontRoof},
                   {s * rw, roof, rearRoof}};
        float divider = van ? .61f : .475f;
        if (van)
            side.part(0, divider).fill(m, s * X, paint);
        else
            side.part(0, divider).pane(m, s * X, paint, glass * .8f, detailed);
        side.part(divider, 1).pane(m, s * X, ink, glass, detailed);
        for (float sign : {-1.f, 1.f}) {
            float x = sign * .765f;
            float depth = z + s * .018f;
            Panel{{sign * .346f, -.139f, depth},
                  {x, -.089f, depth},
                  {x, .036f, depth},
                  {sign * .385f, -.007f, depth}}
                .fill(m, s * Z, head ? lamp : tail, head ? 2 : 3);
            wheel(m, s, 1.29f * sign, detailed);
            if (detailed) {
                m.box({sign * .785f, -.049f, z - s * .082f}, {.046f, .084f, .18f}, head ? amber : tail,
                      head ? 2 : 3);
                m.box({sign * .207f, -.312f, z + s * .033f}, {.041f, .097f, .007f}, {.07, .20, .48});
            }
        }
        if (detailed) {
            m.box({0, -.453f, z + s * .012f}, {1.49f, .096f, .047f}, ink);
            m.box({0, -.312f, z + s * .021f}, {.46f, .104f, .018f}, ivory);
            m.box({0, -.077f, z + s * .011f}, {.624f, .134f, .024f}, head ? ink : paint * .73f);
            m.box({0, -.049f, z + s * .026f}, {.553f, .019f, .009f}, chrome, 4);
            m.box({s * .895f, .225f, front - .22f}, {.18f, .084f, .137f}, paint);
            m.box({s * .848f, .188f, front - .225f}, {.149f, .076f, .048f}, ink);
            m.box({s * .90f, .226f, front - .292f}, {.142f, .063f, .009f}, chrome, 1);
            m.box({s * .91f, -.55f, 0}, {.017f, .065f, 1.82f}, ink);
            for (float q : {-.79f, -.037f})
                m.box({s * .911f, -.009f, q}, {.023f, .031f, .149f}, chrome, 4);
        }
    }
    // Shallow crown, with a solid central roof for the taxi beacon.
    for (float s : {-1.f, 1.f})
        Panel{{s * rw, roof, rearRoof},
              {s * rw, roof, frontRoof},
              {s * .56f, roof + .035f, frontRoof},
              {s * .56f, roof + .035f, rearRoof}}
            .fill(m, U, paint);
    m.quad({-.56f, roof + .035f, rearRoof}, {-.56f, roof + .035f, frontRoof}, {.56f, roof + .035f, frontRoof},
           {.56f, roof + .035f, rearRoof}, paint);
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
