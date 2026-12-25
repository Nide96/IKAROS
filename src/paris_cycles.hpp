#pragma once
#include "paris_walk.hpp"
#include "cycle_pose.hpp"

namespace ik::cycles {
struct Bike : paris_walk::Figure {
    // The tubes meet inside the frame or the rider's hands. Share their
    // side vertices and omit the invisible caps rather than tessellating
    // every cable, spoke and lever as a pair of solid discs.
    void bar(F a, F b, float radius, F tint) {
        F d = b - a;
        F axis = glm::normalize(x * d.x + U * d.y + z * d.z);
        F u = glm::normalize(glm::cross(axis, abs(axis.y) < .85f ? U : x)), v = glm::cross(axis, u);
        unsigned first = m.v.size();
        int n = detail == 2 && radius > .01f ? 6 : 4;
        a = world(a);
        b = world(b);
        constexpr F2 hex[]{{1, 0},  {.5, .8660254},   {-.5, .8660254},
                           {-1, 0}, {-.5, -.8660254}, {.5, -.8660254}};
        constexpr F2 box[]{{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
        for (int j = 0; j < n; ++j) {
            F2 q = n == 4 ? box[j] : hex[j];
            F radial = q.x * u + q.y * v;
            m.add(a + radius * radial, radial, tint);
            m.add(b + radius * radial, radial, tint);
            unsigned k = first + 2 * j, l = first + 2 * ((j + 1) % n);
            m.face(k, l, l + 1);
            m.face(k, l + 1, k + 1);
        }
    }

    void wheel(F hub, float roll, bool city) {
        unsigned n = detail == 2 ? 28 : detail ? 16 : 12;
        float width = detail == 2 ? (city ? .024f : .0205f) : .03f;
        unsigned base = m.v.size();
        F tyre{.066f, .067f, .072f};
        for (unsigned i = 0; i < n; ++i) {
            float a = float(2 * pi * i / n);
            F dir = U * cosf(a) + Z * sinf(a);
            F radial = U * dir.y + z * dir.z;
            F rim = hub + dir * (.34f - width);
            for (float s : {1.f, -1.f}) {
                m.add(world(rim + s * width * dir), s * radial, tyre);
                m.add(world(rim + s * width * X), s * x, tyre);
            }
            unsigned j = base + 4 * i, k = base + 4 * ((i + 1) % n);
            for (unsigned l = 0; l < 4; l++) {
                unsigned r = (l + 1) % 4;
                m.face(j + l, k + r, k + l);
                m.face(j + l, j + r, k + r);
            }
        }
        if (detail != 2)
            return;

        F center = world(hub);
        float radius = .34f - 2 * width;
        for (float s : {-1.f, 1.f})
            m.band(center + s * .011f * x, U, -s * z, radius - .012f, radius + .014f, chrome, 0, n);
        m.tubeBetween(center - .057f * x, center + .057f * x, .026f, chrome, 6);
        for (int i = 0; i < 16; ++i) {
            float a = roll + float(2 * pi * i / 16.);
            F dir = U * cosf(a) + Z * sinf(a);
            F tangent = U * dir.z - Z * dir.y;
            float s = i % 2 ? -1.f : 1.f;
            // Flat bladed spokes avoid dozens of subpixel caps at speed.
            F p = hub + s * (.026f * X + .017f * tangent), q = hub + radius * dir;
            F w = .0024f * tangent;
            m.quad(world(p - w), world(q - w), world(q + w), world(p + w), chrome);
            if (i % 8 == 0)
                bar(hub + .183f * dir, hub + .251f * dir, .012f, amber);
        }
        if (city) {
            // Light metal guards sit just outside the tyre envelope.
            float a = hub.z > 0 ? -1.12f : -.68f;
            for (int i = 0; i < 8; ++i) {
                auto edge = [&](float angle) { return hub + .353f * (cosf(angle) * U + sinf(angle) * Z); };
                F l = edge(a), r = edge(a + .214f), w = .031f * X;
                m.quad(world(l - w), world(l + w), world(r + w), world(r - w), slate);
                a += .214f;
            }
        }
    }

    void drive(F pedal) {
        constexpr F side = .071f * X;
        const F chainring = world(crank + side);
        m.band(chainring, U, -z, .065f, .085f, slate, 0, 14);
        m.band(world(back + side), U, -z, .018f, .041f, chrome, 0, 10);
        F radial = glm::normalize((pedal - crank) * F(0, 1, 1));
        for (float s : {-1.f, 1.f}) {
            bar(back + side + s * .041f * U, crank + side + s * .085f * U, .0055f, slate);
            for (F d : {radial, glm::cross(X, radial)})
                bar(crank + side, crank + side + s * .077f * d, .010f, chrome);
        }
    }

    void portrait(F head, unsigned seed, F skin, F tint, float glance, bool sport) {
        const unsigned begin = m.v.size();
        int n = detail ? 8 : 4;
        shape(head, skin,
              {{-.134, .046, .048, .045},
               {-.090, .078, .096, .018},
               {-.034, .087, .109, .006},
               {.037, .088, .101}},
              n);
        shape(head, tint,
              {{.013, .102, .127, -.011},
               {.049, .110, .138, -.016},
               {.086, .088, .116, -.022},
               {.109, .046, .074, -.023}},
              n);
        if (!detail)
            return;
        F hair = seed % 4 ? F(.139, .086, .057) : F(.37, .22, .11);
        shape(head, hair, {{-.093, .069, .049, -.048}, {-.035, .095, .073, -.044}, {.024, .100, .091, -.033}},
              8);
        if (sport)
            shape(head, F(.27, .39, .46),
                  {{-.052, .055, .024, .094}, {-.046, .090, .05, .077}, {-.024, .092, .047, .074}}, 8);
        if (detail != 2)
            return;
        F darker = .74f * skin;
        // A projecting bridge, ears and a small lip catch light at a
        // grazing angle, even with no facial texture atlas.
        shape(head + F(0, -.062, .109), skin,
              {{-.011, .016, .018, .006}, {.008, .012, .016}, {.031, .01, .011, -.003}}, 4);
        bar(head + F(-.022, -.093, .110), head + F(.022, -.093, .110), .0042f, darker * .68f);
        for (float s : {-1.f, 1.f}) {
            shape(head + F(s * .085, -.055, -.007), skin,
                  {{-.02, .009, .013}, {.006, .013, .017}, {.019, .009, .012}}, 4);
            if (!sport) {
                bar(head + F(s * .022, -.039, .111), head + F(s * .05, -.040, .095), .005f, ink);
                bar(head + F(s * .017, -.025, .112), head + F(s * .055, -.025, .094), .004f, hair);
            }
            F buckle = head + F(s * .056, -.127, .011);
            F underEar = head + F(s * .088, -.087, -.001);
            bar(head + F(s * .098, .025, .049), underEar, .0052f, ink);
            bar(head + F(s * .095, .024, -.080), underEar, .0052f, ink);
            bar(underEar, buckle, .0052f, ink);
            if (sport)
                bar(head + F(s * .088, -.03, .076), head + F(s * .093, -.035, -.035), .007f, ink);
            // Recesses in the shell follow its crown, not the world axes.
            bar(head + F(s * .048, .077, -.093), head + F(s * .048, .104, -.027), .011f, slate);
            bar(head + F(s * .048, .104, -.027), head + F(s * .048, .076, .064), .011f, slate);
        }
        bar(head + F(-.059, .013, .105), head + F(.059, .013, .105), .006f, ink);
        F center = world(head);
        glm::mat3 look = turn(glance, U);
        for (size_t i = begin; i < m.v.size(); ++i) {
            auto &v = m.v[i];
            v.p = center + look * (v.p - center);
            v.n = look * v.n;
        }
    }
    void draw(unsigned seed, double d, F2 reaction = {}) {
        constexpr F colors[]{{.94, .39, .08}, {.94, .73, .11}, {.05, .46, .54}, {.72, .11, .14},
                             {.17, .23, .47}, {.6, .69, .38},  {.86, .83, .68}, {.28, .16, .34}};
        constexpr F skin[]{{.88, .62, .44}, {.39, .24, .14}, {.69, .45, .28}, {.9, .68, .56}};
        const bool sport = seed % 3 == 1, city = seed % 3 == 0, high = detail == 2;
        F coat = colors[seed % 8], paint = colors[(seed / 7) % 8], face = skin[(seed / 11) % 4];
        F accent = seed % 4 ? ivory : amber;
        F jeans = sport ? F(.078, .106, .155) : seed & 1 ? F(.10, .15, .23) : F(.18, .17, .19);
        float spin = float(fmod(d / .34, 2 * pi));
        wheel(back, spin, city);
        wheel(front, spin, city);
        bar(crank, seat, .024, paint);
        bar(seat - .096f * U, stem, .024, paint);
        bar(crank, stem - .13f * U, sport ? .032 : .028, paint);
        bar(stem - .13f * U, handle, .021, chrome);
        bar(handle - .278f * X, handle + .278f * X, .018, ink);
        if (high) {
            for (float q : {.37f, .48f})
                bar(glm::mix(crank, stem - .13f * U, q), glm::mix(crank, stem - .13f * U, q + .064f),
                    sport ? .033f : .029f, accent);
            bar(seat - .096f * U, seat - .055f * U, .028f, ink);
        }
        for (float s : {-1.f, 1.f}) {
            if (!detail && s < 0)
                continue;
            F fork = .046f * s * X;
            bar(back + fork, crank, .016, paint);
            bar(back + fork, seat - .096f * U, .015, paint);
            bar(front + fork, stem - .128f * U, .018, paint);
            if (high) {
                F grip = handle + s * .183f * X, lever = grip + F(s * .054, -.057, .042);
                bar(grip, lever, .009f, chrome);
                bar(lever, lever + s * .053f * X, .009f, chrome);
                F arc = grip + F(-s * .076, -.084, .089);
                bar(grip, arc, .004f, ink);
                bar(arc, stem + F(s * .02, -.087, .015), .004f, ink);
            }
        }
        int n = detail ? 8 : 4;
        if (detail) {
            shape(seat, ink, {{-.023, .087, .114}, {.026, .085, .139}}, n);
            bar(crank - .13f * X, crank + .13f * X, .036, slate);
            m.tubeBetween(world(seat - .115f * Z), world(seat - .147f * Z), .026f, red, 6);
            F light = stem + .034f * U;
            m.tubeBetween(world(light), world(light + .083f * Z), .036f, slate, 6);
            m.tubeBetween(world(light + .082f * Z), world(light + .091f * Z), .031f, ivory, 6);
        }
        const auto [hip, head, sides] = rider(seed, d, reaction);
        F lean = head - hip - F(0, .52f, .37f);
        auto torso = [&](Ring ring, float amount) {
            F offset = lean * amount;
            ring.lateral += offset.x;
            ring.height += offset.y;
            ring.offset += offset.z;
            return ring;
        };
        shape(hip, coat,
              {{-.06, .147, .129},
               torso({.068, .155, .133, .035}, .13f),
               torso({.152, .142, .126, .082}, .31f),
               torso({.325, .188, .144, .208}, .68f),
               torso({.384, .187, .134, .242}, .78f),
               torso({.417, .109, .089, .273}, .85f)},
              n);
        if (high) {
            drive(sides[1].pedal);
            shape(hip, accent, {torso({.238, .167, .138, .145}, .49f), torso({.266, .176, .143, .167}, .56f)},
                  n);
            F neck = hip + F(0, .411, .27) + .86f * lean;
            bar(neck, head - F(0, .075, .031), .055f, face);
            shape(hip, jeans, {torso({.385, .114, .10, .269}, .79f), torso({.43, .094, .084, .28}, .88f)}, n);
            if (!city) {
                F bottom = hip + F(0, .103, .188) + .205f * lean, top = hip + F(0, .339, .364) + .71f * lean;
                bar(bottom, top, .005f, ink);
            }
        }
        if (detail && city) {
            shape(hip, slate,
                  {torso({.077, .129, .072, -.084}, .15f), torso({.32, .154, .086, .041}, .64f),
                   torso({.376, .119, .052, .09}, .77f)},
                  8);
            if (high) {
                shape(hip, ink, {torso({.104, .102, .049, -.113}, .2f), torso({.20, .12, .068, -.061}, .40f)},
                      8);
                shape(hip, ivory,
                      {torso({.169, .108, .062, -.083}, .34f), torso({.182, .112, .066, -.076}, .37f)}, 8);
                for (float s : {-1.f, 1.f}) {
                    F seam = hip + F(s * .108f, .393, .247) + .84f * lean;
                    bar(seam, hip + F(s * .12f, .331, .297) + .7f * lean, .019f, ink);
                    bar(seam, hip + F(s * .108f, .322, .053) + .66f * lean, .019f, ink);
                }
            }
        }
        // Brief, deterministic glances interrupted by an approaching drone.
        float glance = .28f * reaction.x;
        if (high) {
            float t = float(std::remainder(d * .19 + seed, 2 * pi));
            glance += float(.26 * sm(.54, .91, cosf(t))) * (seed & 1 ? 1.f : -1.f);
        }
        portrait(head, seed, face, city ? paint : accent, glance, sport);
        for (const auto &[socket, knee, foot, pedal, shoulder, elbow, hand] : sides) {
            if (sport && detail) {
                F thigh = glm::mix(socket, knee, .73f);
                limb(socket, thigh, .089, .078, jeans);
                limb(thigh, knee, .075, .064, face);
                F sock = glm::mix(knee, foot, .65f);
                limb(knee, sock, .063, .046, face);
                limb(sock, foot, .048, .041, accent);
                limb(shoulder, glm::mix(shoulder, elbow, .63f), .074, .063, coat);
                limb(glm::mix(shoulder, elbow, .63f), elbow, .06, .052, face);
                limb(elbow, hand, .055, .037, face);
            } else {
                limb(socket, knee, .086, .065, jeans);
                limb(knee, foot, .062, .041, jeans);
                limb(shoulder, elbow, .069, .055, coat);
                limb(elbow, hand, .055, .039, coat);
            }
            if (detail) {
                bar(crank + copysignf(.106f, pedal.x) * X, pedal, .014, chrome);
                F shoe = seed % 2 ? slate : ivory;
                shape(foot, shoe, {{-.064, .056, .117, .032}, {-.024, .053, .108, .028}, {.022, .045, .06}},
                      n);
                shape(hand, ink, {{-.034, .042, .053}, {.035, .037, .048}}, n);
                if (high) {
                    F sock = sport ? face : jeans;
                    shape(knee, sock, {{-.059, .044, .052}, {0, .066, .071}, {.059, .047, .048}}, n);
                    shape(elbow, sport ? face : coat, {{-.051, .033, .039}, {0, .054, .06}, {.05, .034, .04}},
                          n);
                    limb(glm::mix(shoulder, elbow, .38f), glm::mix(shoulder, elbow, .42f), .073f, .072f,
                         accent);
                    bar(glm::mix(elbow, hand, .81f), hand, .046f, ink);
                    shape(foot, shoe == ivory ? slate : ivory,
                          {{-.068, .055, .117, .032}, {-.053, .057, .118, .032}}, n);
                    bar(pedal - .041f * X, pedal + .041f * X, .014f, ink);
                }
            }
        }
        unsigned first = m.v.size();
        for (int i = 0; i < 12; ++i) {
            float a = float(2 * pi * i / 12), l = .232f * cosf(a), f = .79f * sinf(a);
            m.add(world({l, .027f + grade(l, f), f}), U, F(.045), 5);
            if (i >= 2)
                m.face(first, first + i - 1, first + i);
        }
    }
};
inline float drawRange(int quality) {
    return quality == 2 ? 130.f : quality ? 96.f : 63.f;
}
inline void drawBike(Mesh &mesh, double seconds, int quality, const paris_walk::Aircraft &aircraft, F p,
                     F forward, F gradient, double d, unsigned i, float d2, double speed = -1.) {
    int detail = d2 < sq(quality == 2 ? 31.f : 19.f) ? 2 : d2 < sq(quality ? 63.f : 39.f) ? 1 : 0;
    Bike bike{{mesh, p, glm::cross(forward, U), forward, gradient, 1.f, detail}};
    size_t first = mesh.v.size();
    bike.draw(riderSeed(i), d, response(p, forward, i, seconds, aircraft, speed));
    // Follow both contact patches, tapering the grade above wheel
    // height so the rider's torso stays upright on uneven paving.
    float slope = glm::dot(gradient, forward);
    for (size_t j = first; j < mesh.v.size(); ++j) {
        auto &v = mesh.v[j];
        if (v.mat == 0 && v.p.y < p.y + 1.18f)
            v.p.y += gradeOffset(v.p.y - p.y, glm::dot(v.p - p, forward), slope);
    }
}
inline void append(Mesh &mesh, F eye, double seconds, int quality, ActorRange riders = {},
                   const paris_walk::Aircraft &aircraft = {}) {
    visitWithDistance(
        eye, seconds, drawRange(quality),
        [&](auto... args) { drawBike(mesh, seconds, quality, aircraft, args...); }, riders);
}
} // namespace ik::cycles
