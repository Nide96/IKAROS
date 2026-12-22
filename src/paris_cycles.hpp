#pragma once
#include "paris_walk.hpp"
#include "cycle_pose.hpp"

namespace ik::cycles {
struct Bike : paris_walk::Figure {
    void bar(F a, F b, float r, F tint) { m.tubeBetween(world(a), world(b), r, tint, detail == 2 ? 7 : 4); }
    void wheel(F hub, float roll) {
        int n = detail == 2 ? 24 : detail ? 16 : 12;
        float width = detail == 2 ? .025f : .034f;
        unsigned base = m.v.size();
        for (int i = 0; i < n; ++i) {
            float a = float(2 * pi * i / n);
            F dir = U * cosf(a) + Z * sinf(a);
            F radial = U * dir.y + z * dir.z;
            F rim = hub + dir * (.34f - width);
            for (float s : {1.f, -1.f}) {
                m.add(world(rim + s * width * dir), s * radial, ink);
                m.add(world(rim + s * width * X), s * x, ink);
            }
            unsigned j = base + 4 * i, k = base + 4 * ((i + 1) % n);
            for (unsigned l = 0; l < 4; l++) {
                unsigned r = (l + 1) % 4;
                m.face(j + l, k + l, k + r);
                m.face(j + l, k + r, j + r);
            }
        }
        if (detail != 2)
            return;
        bar(hub - .06f * X, hub + .06f * X, .033f, chrome);
        for (int i = 0; i < 10; i++) {
            float a = roll + float(2 * pi * i / 10.);
            F dir = U * cosf(a) + Z * sinf(a);
            bar(hub, hub + .307f * dir, .0033f, chrome);
            if (i % 5 == 0)
                bar(hub + .205f * dir, hub + .254f * dir, .012f, amber);
        }
    }
    void draw(unsigned seed, double d, F2 reaction = {}) {
        constexpr F colors[]{{.94, .39, .08}, {.94, .73, .11}, {.05, .46, .54}, {.72, .11, .14},
                             {.17, .23, .47}, {.6, .69, .38},  {.86, .83, .68}, {.28, .16, .34}};
        constexpr F skin[]{{.88, .62, .44}, {.39, .24, .14}, {.69, .45, .28}, {.9, .68, .56}};
        F coat = colors[seed % 8], paint = colors[(seed / 7) % 8], face = skin[(seed / 11) % 4];
        F jeans = seed & 1 ? F(.10, .15, .23) : F(.18, .17, .19);
        float spin = float(fmod(d / .34, 2 * pi));
        wheel(back, spin);
        wheel(front, spin);
        bar(crank, seat, .024, paint);
        bar(seat - .096f * U, stem, .024, paint);
        bar(crank, stem - .13f * U, .028, paint);
        bar(stem - .13f * U, handle, .021, chrome);
        bar(handle - .278f * X, handle + .278f * X, .018, ink);
        for (float s : {-1.f, 1.f}) {
            if (!detail && s < 0)
                continue;
            F fork = .046f * s * X;
            bar(back + fork, crank, .016, paint);
            bar(back + fork, seat - .096f * U, .015, paint);
            bar(front + fork, stem - .128f * U, .018, paint);
        }
        int n = detail ? 8 : 4;
        if (detail) {
            shape(seat, ink, {{-.023, .098, .12}, {.026, .091, .143}}, 8);
            bar(crank - .13f * X, crank + .13f * X, .036, slate);
            bar(seat - .115f * Z, seat - .147f * Z, .035, red);
            bar(stem + .034f * U, stem + .034f * U + .087f * Z, .033, ivory);
            if (detail == 2) {
                for (float h : {-.043f, .043f})
                    bar(back + .069f * X + .55f * h * U, crank + .069f * X + h * U, .007, slate);
            }
        }
        const auto [hip, head, sides] = rider(seed, d, reaction);
        auto torso = [&](Ring ring, float amount) {
            F offset = duck(reaction) * amount;
            ring.lateral += offset.x;
            ring.height += offset.y;
            ring.offset += offset.z;
            return ring;
        };
        shape(hip, coat,
              {{-.060, .15, .131}, torso({.119, .14, .132, .068}, .2f),
               torso({.375, .192, .13, .243}, .77f), torso({.422, .139, .11, .27}, .85f)}, n);
        shape(head, face, {{-.134, .064, .083, -.022}, {-.076, .087, .113, .008}, {.038, .091, .105}}, n);
        shape(head, seed % 3 ? ivory : paint,
              {{-.007, .114, .139}, {.067, .109, .13, -.01}, {.101, .065, .09, -.02}}, n);
        if (detail) {
            shape(head, ink, {{-.050, .094, .069, .061}, {-.016, .098, .072, .062}}, 8);
            if (seed % 3 == 0)
                shape(hip, slate,
                      {torso({.077, .129, .072, -.084}, .15f), torso({.32, .154, .086, .041}, .64f),
                       torso({.376, .119, .052, .09}, .77f)}, 8);
            if (detail == 2)
                for (float s : {-1.f, 1.f})
                    bar(head + F(s * .043, .086, -.08), head + F(s * .043, .097, .054), .011, slate);
        }
        for (const auto &[socket, knee, foot, pedal, shoulder, elbow, hand] : sides) {
            limb(socket, knee, .086, .065, jeans);
            limb(knee, foot, .062, .041, jeans);
            limb(shoulder, elbow, .069, .055, coat);
            limb(elbow, hand, .055, .039, coat);
            if (detail) {
                bar(crank + copysignf(.106f, pedal.x) * X, pedal, .014, chrome);
                shape(foot, ivory, {{-.064, .056, .117, .032}, {-.018, .052, .103, .028}, {.022, .045, .06}},
                      n);
                shape(hand, ink, {{-.034, .042, .053}, {.035, .037, .048}}, n);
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
inline void append(Mesh &mesh, F eye, double seconds, int quality, ActorRange riders = {},
                   const paris_walk::Aircraft &aircraft = {}) {
    visitWithDistance(
        eye, seconds, drawRange(quality),
        [&](F p, F forward, F gradient, double d, unsigned i, float d2) {
            int detail = d2 < sq(quality == 2 ? 31.f : 19.f) ? 2 : d2 < sq(quality ? 63.f : 39.f) ? 1 : 0;
            Bike bike{{mesh, p, glm::cross(forward, U), forward, gradient, 1.f, detail}};
            size_t first = mesh.v.size();
            bike.draw(riderSeed(i), d, response(p, forward, i, seconds, aircraft));
            // Follow both contact patches, tapering the grade above wheel
            // height so the rider's torso stays upright on uneven paving.
            float slope = glm::dot(gradient, forward);
            for (size_t j = first; j < mesh.v.size(); ++j) {
                auto &v = mesh.v[j];
                if (v.mat == 0 && v.p.y < p.y + 1.18f)
                    v.p.y += gradeOffset(v.p.y - p.y, glm::dot(v.p - p, forward), slope);
            }
        },
        riders);
}
} // namespace ik::cycles
