#pragma once
#include "paris_walk.hpp"

// Surface-swimming birds. The same pose and triangles feed the main view and
// the water reflection. The worker never samples the map or any global clock.
namespace ik::quais_oiseaux {
enum class Plumage { Drake, Hen, Duckling, Goose };
struct Water {
    F origin;
    float heading, phase, speed;
    bool geese;
    unsigned young;
};
// Local x,z in metres. Below the low banks, clear of the swept IKS boat tracks.
// Headings follow the river. Phase marks the reference pose ten seconds in.
inline constexpr Water sites[]{
    {{85.f, 0, -334.f}, -.79f, 1.571f, .128f, false, 3},   // Iéna, right bank
    // Seen off the starboard bow at takeoff. The family turns in the lee of
    // the pier, to the right of the default approach to the first arch.
    {{129.981f, 0, -313.421f}, -.74f, 3.64f, .131f, false, 4},
    {{87.738f, 0, -221.028f}, -.84f, .82f, .113f, false, 0},    // Grenelle, below Iéna
    {{218.700f, 0, -371.610f}, -.86f, -2.35f, .119f, false, 2}, // Port de la Bourdonnais
    {{242.583f, 0, -468.350f}, -.72f, .19f, .14f, false, 0},     // Right bank upstream
    {{1410.f, 0, -697.f}, .03f, -.34f, .115f, false, 0},   // Invalides
    {{1830.f, 0, -705.f}, .03f, -1.571f, .132f, true, 0},  // Alexandre III
    {{2380.f, 0, -577.f}, .45f, 2.13f, .123f, true, 0},    // Concorde
    {{2590.f, 0, -480.f}, .435f, -1.27f, .139f, false, 4}, // Orsay
    {{3470.f, 0, -207.f}, .35f, .61f, .118f, false, 2},    // Arts
    {{3690.f, 0, -162.f}, .39f, -.37f, .143f, true, 0},    // Louvre
    {{4710.f, 0, 335.f}, .59f, 2.37f, .146f, false, 3},    // Marie
    {{4890.f, 0, 440.f}, .70f, -.27f, .126f, false, 0},    // Île Saint-Louis
};
inline unsigned population(const Water &site, int weather) {
    return 2u + (weather == 2 ? 0u : site.young);
}
struct Path {
    F position, front;
    float speed;
};
inline Path swim(const Water &site, unsigned i, double t) {
    // All follow a closed curve with independent lateral lines. Increase
    // phase speed in the bends to avoid stopping when the lead bird turns.
    const double gap = i == 0 ? (site.geese ? .443 : .253) : i == 1 ? 0. : -.156 - .093 * (i - 2);
    const double u = (t - 10.) * site.speed + site.phase + gap;
    const double phi = u + .135 * sin(2. * u);
    const double w = site.speed * (1. + .27 * cos(2. * u));
    const double a = 4.93, b = 2.34;
    double lane = i == 0 ? -.38 : i == 1 ? .07 : i % 2 ? -.15 : .15;
    lane += .065 * sin(3. * u + 2.31 * i);
    const double drift = .195 * site.speed * cos(3. * u + 2.31 * i);
    const double c = cos(phi), s = sin(phi);
    const F axis = radial(site.heading), side(-axis.z, 0, axis.x);
    const F center = site.origin + float((a + lane) * c) * axis + float((b + lane) * s) * side;
    const F tangent =
        float(drift * c - w * (a + lane) * s) * axis + float(drift * s + w * (b + lane) * c) * side;
    return {center, glm::normalize(tangent), glm::length(tangent)};
}
struct Bird {
    Path swim;
    Plumage kind;
    float size, roll, pitch, bob, look, lift, dip;
};
inline Bird pose(const Water &site, unsigned i, double t, const paris_walk::Aircraft &aircraft) {
    const Path p = swim(site, i, t);
    const bool young = i > 1;
    const float size = site.geese ? (i ? 1.54f : 1.69f) : i == 0 ? 1.f : i == 1 ? .92f : .335f + .012f * i;
    const Plumage kind = site.geese ? Plumage::Goose
                         : young    ? Plumage::Duckling
                         : i == 0   ? Plumage::Drake
                                    : Plumage::Hen;
    const double phase = site.phase * 4.2 + i * 1.711;
    const double stride = t * (young ? 11.6 : 6.7) + phase;
    const double swell = t * 1.53 + .34 * p.position.x + .21 * p.position.z;
    // A passing aircraft interrupts dabbling. Lift the neck and track the
    // aircraft with a bounded turn instead of dragging the body with the eye.
    double alert = 0., turnToDrone = 0.;
    if (aircraft.airborne) {
        const F d = aircraft.position - p.position;
        const double r = glm::length(d);
        alert = sm(9., 2.4, r);
        turnToDrone = .54 * glm::dot(d, glm::cross(U, p.front)) / max(1.5, r);
    }
    const double dip = (1. - alert) * sm(.78, .995, sin(.54 * t + phase));
    const double look = .22 * sin(1.05 * t + phase) + .11 * sin(2.1 * t + 2.3 * i);
    return {p,
            kind,
            size,
            float(.026 * sin(stride) + .023 * sin(swell)),
            float(.022 * cos(swell) + .013 * sin(2. * stride) + .102 * dip),
            float(.0031 * sin(swell) + .0013 * cos(2. * stride)),
            float(std::lerp(look, turnToDrone, alert) * (1. - .8 * dip)),
            float(.007 * sin(.89 * t + phase) + .003 * cos(2. * stride) + .045 * alert),
            float(dip)};
}

struct Section {
    float z, center, width, height;
    F color;
};
inline constexpr F down(.90f, .865f, .765f), coal(.077f, .079f, .088f), cinnamon(.39f, .188f, .105f),
    ochre(.79f, .58f, .33f), buff(.64f, .462f, .31f), jade(.044f, .325f, .225f), brown(.254f, .161f, .103f),
    gold(.985f, .761f, .185f), pewter(.66f, .666f, .643f), sepia(.405f, .309f, .252f);
struct Sculpt {
    Mesh &m;
    F center;
    glm::mat3 body;
    float scale;
    int sides;
    Plumage kind;
    bool detail;
    F place(F local) const { return center + (body * local) * scale; }
    enum Pattern { Plain, Face, Wing, Back };
    // Two perpendicular derivatives of the elliptical loft give smooth
    // normals, including where the neck sweeps forward and the bill flares.
    void loft(F base, glm::mat3 frame, std::initializer_list<Section> sections, Pattern pattern = Plain,
              int count = 0) const {
        const int n = count ? count : sides;
        // All four rings are shared by the flock, including eyes and feathers.
        static const auto rings = [] {
            std::array<std::array<F2, 12>, 4> result{};
            for (int count = 6; count <= 12; count += 2)
                for (int j = 0; j < count; ++j) {
                    const float theta = j * (float(2. * pi) / count);
                    result[(count - 6) / 2][j] = {cosf(theta), sinf(theta)};
                }
            return result;
        }();
        const auto &ring = rings[(n - 6) / 2];
        auto taper = [base, pattern](float z) {
            return pattern == Wing ? base.x * -.65f * float(sm(-.1, -.25, z)) : 0.f;
        };
        const unsigned begin = unsigned(m.v.size());
        for (auto it = sections.begin(); it != sections.end(); ++it) {
            const Section &a = it == sections.begin() ? *it : it[-1],
                          &b = it + 1 == sections.end() ? *it : it[1];
            const float dx = taper(it->z), ddx = taper(b.z) - taper(a.z);
            for (int j = 0; j < n; ++j) {
                const float co = ring[j].x, si = ring[j].y;
                const F point{co * it->width + dx, it->center + si * it->height, it->z};
                const F du{-si * it->width, co * it->height, 0};
                const F dv{co * (b.width - a.width) + ddx, b.center - a.center + si * (b.height - a.height),
                           b.z - a.z};
                const F normal = body * (frame * glm::normalize(glm::cross(du, dv)));
                F tint = it->color;
                if (pattern == Face) {
                    if (kind == Plumage::Goose) {
                        // Paired pale cheeks meet under the jaw, below the eye.
                        const float angle = -32.f * (it->z - .0005f);
                        const float mask = float(sm(-.042f, -.027f, it->z) * sm(.032f, .018f, it->z) *
                                                 sm(-.34f, .23f, angle - si));
                        tint = glm::mix(coal, down, mask);
                    } else if (kind == Plumage::Hen || kind == Plumage::Duckling) {
                        if (si > .55f)
                            tint = brown;
                        else if (si > -.17f && si < .18f && it->z < .039f)
                            tint = brown * .64f;
                        else if (si >= .18f)
                            tint = kind == Plumage::Hen ? buff * 1.3f : gold * 1.1f;
                    } else if (si > -.28f && si < .6f)
                        tint *= 1.24f;
                }
                if (pattern == Wing && detail && kind != Plumage::Drake && kind != Plumage::Duckling) {
                    const unsigned k = unsigned(it - sections.begin());
                    tint *= .74f + .52f * float(unit(k * 13 + j));
                }
                if (pattern == Back && kind == Plumage::Duckling && it->z < .12f && si > -.23f) {
                    const float spot = 1.f - float(sm(.015, .064, abs(double(it->z + .082f))));
                    tint = glm::mix(brown, down, spot * float(sm(.55, 0., abs(double(si)))) * .75f);
                }
                if (pattern == Back && kind == Plumage::Hen)
                    tint *= .55f + .72f * float(unit(unsigned(it - sections.begin()) * 41 + j));
                m.add(place(base + frame * point), normal, tint);
            }
            if (it != sections.begin()) {
                const unsigned k = unsigned(m.v.size()) - 2 * n;
                for (int j = 0; j < n; ++j) {
                    const unsigned l = k + j, r = k + (j + 1) % n;
                    // Follow the slope of the goose's cheek on both sides.
                    if (pattern == Face && kind == Plumage::Goose && ring[j].x > 0) {
                        m.face(l, r, l + n);
                        m.face(r, r + n, l + n);
                    } else {
                        m.face(l, r, r + n);
                        m.face(l, r + n, l + n);
                    }
                }
            }
        }
        const unsigned end = unsigned(m.v.size()) - n;
        for (int j = 2; j < n; ++j) {
            m.face(begin, begin + j, begin + j - 1);
            m.face(end, end + j - 1, end + j);
        }
    }

    void draw(const Bird &p) const {
        const bool goose = kind == Plumage::Goose, hen = kind == Plumage::Hen,
                   young = kind == Plumage::Duckling;
        const F breast = goose ? F(.83, .735, .624) : young ? F(.93f, .73f, .39f) : hen ? buff : cinnamon;
        const F flanks = goose ? F(.555, .465, .372) : young ? ochre : hen ? ochre : pewter;
        const F tail = goose ? down : young ? brown : hen ? buff : coal;
        const F crown = goose ? coal : young ? F(.94f, .727f, .335f) : hen ? buff * 1.16f : jade;
        const glm::mat3 straight(1.f);
        // Stern held above the water, rounded forward waterline, low back.
        loft({}, straight,
             {{young ? -.251f : -.283f, young ? .036f : .084f, .011f, .006f, young ? brown : coal},
              {-.229f, .046f, .045f, .036f, tail},
              {-.188f, .040f, .061f, .057f, tail},
              {-.149f, .034f, .071f, .067f, goose ? down : flanks},
              {-.110f, .035f, .078f, .071f, flanks},
              {-.075f, .035f, .084f, .072f, flanks},
              {-.04f, .035f, .086f, .072f, flanks},
              {.020f, .034f, .086f, .069f, flanks},
              {.062f, .034f, .083f, .066f, flanks},
              {.099f, .043f, .074f, .067f, breast},
              {.132f, .044f, .069f, .074f, breast},
              {.163f, .041f, .060f, .068f, breast},
              {.191f, .036f, .041f, .049f, breast},
              {.204f, .037f, .022f, .027f, breast},
              {.209f, .038f, .009f, .012f, breast}},
             Back);
        const F cover = goose ? sepia : hen ? brown : F(.415, .395, .375);
        if (detail && kind == Plumage::Drake) {
            // The drake's curled pair of black central tail feathers.
            for (float side : {-1.f, 1.f}) {
                const F x = X * (.009f * side);
                m.tubeBetween(place(x + F(0, .082, -.21)), place(x + F(0, .116, -.244)), .006f * scale, coal,
                              8, 0, .005f * scale);
                m.tubeBetween(place(x + F(0, .116, -.244)), place(x + F(0, .112, -.255)), .005f * scale, coal,
                              8, 0, .0045f * scale);
                m.tubeBetween(place(x + F(0, .112, -.255)), place(x + F(0, .098, -.251)), .0045f * scale,
                              coal, 8, 0, .002f * scale);
            }
        }
        if (!young)
            for (float sign : {-1.f, 1.f}) {
                const glm::mat3 tilt = turn(-sign * .31f, Z);
                const F shoulder{sign * .042f, .081f, 0};
                const F speculum = goose ? cover * .69f : F(.115, .188, .397);
                const F trim = goose ? sepia : down;
                loft(shoulder, tilt,
                     {{-.25f, .004f, .008f, .004f, coal},
                      {-.148f, .008f, .031f, .018f, cover},
                      {-.127f, .008f, .037f, .022f, cover},
                      {-.115f, .007f, .041f, .024f, trim},
                      {-.103f, .007f, .043f, .025f, speculum},
                      {-.076f, .006f, .049f, .03f, speculum},
                      {-.067f, .005f, .052f, .031f, trim},
                      {-.056f, .004f, .053f, .031f, cover},
                      {.012f, .002f, .049f, .032f, cover},
                      {.063f, .0f, .038f, .021f, cover},
                      {.079f, .0f, .01f, .009f, cover}},
                     Wing);
                if (detail) {
                    // Folded, overlapping scapulars long enough to shelter the upper
                    // edge of the speculum. Vary the shaft and the tips individually.
                    for (int j = 0; j < 4; ++j) {
                        const float x = sign * (-.024f + j * .013f);
                        const F feather = cover * (.88f + .09f * j);
                        const F rim = goose ? buff : hen ? ochre : pewter;
                        const float y = .026f - .004f * abs(float(j) - 1.f);
                        loft(shoulder + tilt * F(x, y, 0), tilt,
                             {{-.174f + .009f * j, -.006f, .003f, .002f, rim},
                              {-.155f + .009f * j, -.001f, .01f, .003f, feather},
                              {-.076f, .013f, .014f, .005f, feather},
                              {-.01f, .009f, .012f, .004f, feather},
                              {.035f, .001f, .006f, .002f, feather}},
                             Plain, 6);
                    }
                }
            }
        const float reach = goose ? .071f : young ? .009f : 0.f;
        const float headHeight = .177f + reach + p.lift - (.074f + .82f * reach) * p.dip;
        const float headFore = .177f + (goose ? .028f : 0.f) + (.061f + .8f * reach) * p.dip;
        const F head{.018f * sinf(p.look), headHeight, headFore};
        const F neck = goose ? coal : young ? breast : hen ? buff : jade * .77f;
        const F collar = goose ? coal : hen || young ? breast : down;
        const float base = .088f;
        const float rise = headHeight - base;
        const glm::mat3 upright(X, -Z, U);
        loft({}, upright,
             {{.032f, -.127f, .054f, .056f, breast},
              {base, -.137f, .048f, .046f, breast},
              {base + .22f * rise, -.141f, .042f, .040f, breast},
              {base + .26f * rise, -.142f, .041f, .039f, collar},
              {base + .32f * rise, -.143f, .039f, .037f, collar},
              {base + .35f * rise, -.143f, .038f, .036f, neck},
              {base + .59f * rise, -(.123f * .63f + headFore * .37f), .031f, .033f, neck},
              {base + .76f * rise, -(.122f * .44f + headFore * .56f), .029f, .032f, neck},
              {base + .86f * rise, -(headFore - .025f), .031f, .033f, neck},
              {headHeight, -(headFore - .012f), .031f, .034f, neck}});
        const float cranial = young ? 1.19f : goose ? .92f : 1.f;
        const glm::mat3 face = turn(p.look) * turn(.07f + .88f * p.dip, X);
        loft(head, face,
             {{-.056f * cranial, .002f, .012f, .012f, crown},
              {-.051f * cranial, .004f, .024f, .026f, crown},
              {-.041f * cranial, .005f, .034f, .039f, crown},
              {-.030f * cranial, .004f, .039f, .046f, crown},
              {-.017f * cranial, .003f, .042f, .050f, crown},
              {-.005f * cranial, .002f, .043f, .051f, crown},
              {.003f * cranial, .002f, .043f, .049f, crown},
              {.020f * cranial, .001f, .040f, .043f, crown},
              {.030f * cranial, 0, .036f, .037f, crown},
              {.041f * cranial, -.006f, .026f, .027f, crown},
              {.052f * cranial, -.012f, .015f, .015f, crown}},
             Face);
        const F bill = goose ? coal : hen ? F(.841, .407, .124) : young ? F(.272, .178, .114) : gold;
        const float length = goose ? 1.10f : young ? .87f : 1.f;
        loft(head, face,
             {{.027f, -.015f, .021f, .017f, hen ? brown : bill},
              {.053f, -.021f, .021f, .015f, bill},
              {.080f * length, -.029f, .017f, .008f, bill},
              {.102f * length, -.032f, goose ? .012f : .019f, .006f, bill},
              {.113f * length, -.033f, .009f, .004f, goose || young ? bill : coal}},
             Plain, detail ? 10 : 6);
        if (detail)
            for (float side : {-1.f, 1.f}) {
                const F eye = head + face * F(side * .039f, .008f, .019f * cranial);
                const glm::mat3 profile = face * turn(side * float(pi * .5));
                loft(eye, profile,
                     {{-.004f, 0, .006f, .0056f, ochre},
                      {.002f, 0, .0056f, .0052f, brown},
                      {.004f, 0, .0045f, .0044f, coal * .31f},
                      {.005f, 0, .002f, .002f, coal * .45f}},
                     Plain, 8);
            }
    }
};

// Tapered bands follow the *previous* swimming path, so wakes do not swing
// rigidly about the centre of a bird as it rounds the bend. The shader's
// contact layer is translucent and omitted from the moving shadow map.
inline void wake(Mesh &mesh, const Water &site, unsigned i, double t, const Bird &bird, float weight) {
    if (weight < .08f)
        return;
    constexpr int steps = 17;
    const float s = bird.size;
    const float phase = float(std::fmod(t * 3.4, 2. * pi)) + 1.71f * i;
    const F lateralNow = glm::cross(U, bird.swim.front);
    // A soft contact directly below the belly. Keep it separate from both
    // crests and on the water plane, including during the breathing cycle.
    auto contact = bird.swim.position + .003f * U;
    unsigned center = mesh.add(contact, U, F(.021, .055, .048), 5);
    for (int j = 0; j < 14; ++j) {
        float a = float(pi * j / 7.);
        F edge = .171f * cosf(a) * bird.swim.front + .082f * sinf(a) * lateralNow;
        mesh.add(contact + s * edge, U, F(.058, .093, .091), 5);
    }
    for (unsigned j = 0; j < 14; ++j)
        mesh.face(center, center + 1 + j, center + 1 + (j + 1) % 14);
    // Two bands per side, with a bright front edge and a dimmer secondary
    // crest. Sample the past centreline once per station for all four strips.
    for (int k = 0; k <= steps; ++k) {
        const float u = k / float(steps);
        const auto prior = swim(site, i, t - (1.97 * u - .146) * s);
        const F lateral = glm::cross(U, prior.front);
        for (float side : {-1.f, 1.f})
            for (int line = 0; line < 2; ++line) {
                float wave = 12.4f * u - phase + side * .74f + line * 1.72f;
                float scallop = .014f * sinf(wave) + .005f * cosf(28.f * u + .63f * phase);
                float spread = .111f + .391f * u * (.66f + .48f * bird.swim.speed) + .048f * sinf(4.14f * u) +
                               u * scallop - line * (.035f + .048f * u);
                float fade = (.125f + .875f * sinf(float(pi) * u)) * (1.f - .47f * u);
                float width = s * weight * fade * (line ? .009f : .015f) * (1.f + .29f * sinf(wave));
                const F p = prior.position + U * .008f + side * (spread * s) * lateral;
                float light = (line ? .32f : .54f) + .115f * sinf(wave);
                unsigned a = mesh.add(p - lateral * width, U, F(.56, .69, .74) * light, 5);
                mesh.add(p + lateral * width, U, F(.65, .76, .81) * light, 5);
                if (k) {
                    mesh.face(a - 8, a - 7, a);
                    mesh.face(a - 7, a + 1, a);
                }
            }
    }
}
inline unsigned append(Mesh &mesh, F eye, double elapsed, int weather, int quality,
                       const paris_walk::Aircraft &drone) {
    const float horizon = quality >= 2 ? 75.f : quality ? 59.f : 40.f;
    unsigned count = 0;
    for (const auto &site : sites) {
        const F v = eye - site.origin;
        if (glm::dot(v, v) > sq(horizon + 6.f))
            continue;
        for (unsigned i = 0; i < population(site, weather); ++i) {
            const auto b = pose(site, i, elapsed, drone);
            const auto &p = b.swim;
            const float dist = glm::length(p.position - eye);
            const float limit = horizon * min(1.f, .48f + .53f * b.size);
            if (dist >= limit)
                continue;
            const float fade = float(sm(limit, limit - 10.f, dist));
            if (fade < .09f)
                continue;
            const float scale = b.size * fade;
            const glm::mat3 axes(glm::cross(U, p.front), U, p.front);
            const glm::mat3 body = axes * turn(b.pitch, X) * turn(b.roll, Z);
            const float normalized = dist / min(1.25f, b.size + .3f);
            const bool detail = normalized < 13.f + .8f * quality;
            Sculpt figure{mesh,  p.position + U * (b.bob * scale),        body,
                          scale, detail ? 12 : normalized < 28.f ? 8 : 6, b.kind,
                          detail};
            figure.draw(b);
            wake(mesh, site, i, elapsed, b, float(sm(20., 9., normalized)));
            ++count;
        }
    }
    return count;
}
} // namespace ik::quais_oiseaux
