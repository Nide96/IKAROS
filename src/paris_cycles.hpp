#pragma once
#include "paris_walk.hpp"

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
    void draw(unsigned seed, double d) {
        constexpr F colors[]{{.94, .39, .08}, {.94, .73, .11}, {.05, .46, .54}, {.72, .11, .14},
                             {.17, .23, .47}, {.6, .69, .38},  {.86, .83, .68}, {.28, .16, .34}};
        constexpr F skin[]{{.88, .62, .44}, {.39, .24, .14}, {.69, .45, .28}, {.9, .68, .56}};
        F coat = colors[seed % 8], paint = colors[(seed / 7) % 8], face = skin[(seed / 11) % 4];
        F jeans = seed & 1 ? F(.10, .15, .23) : F(.18, .17, .19);
        float spin = float(fmod(d / .34, 2 * pi));
        float phase = float(fmod(d * (2 * pi / 4.64) + seed, 2 * pi));
        F back{0, .34, -.53}, front{0, .34, .53}, crank{0, .305, -.06}, seat{0, .91, -.165},
            stem{0, .86, .411};
        wheel(back, spin);
        wheel(front, spin);
        bar(crank, seat, .024, paint);
        bar(seat - .096f * U, stem, .024, paint);
        bar(crank, stem - .13f * U, .028, paint);
        bar(stem - .13f * U, stem + .147f * U, .021, chrome);
        bar(stem + .147f * U - .278f * X, stem + .147f * U + .278f * X, .018, ink);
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
        // Keep feet locked to the opposing cranks. Two equal .43 m leg
        // segments give the forward-facing knee by circle intersection.
        F hip = seat + .097f * U + .016f * sinf(phase) * X;
        F head = hip + F(0, .52f + .009f * cosf(2 * phase), .37f);
        shape(hip, coat,
              {{-.060, .15, .131}, {.119, .14, .132, .068}, {.375, .192, .13, .243}, {.422, .139, .11, .27}},
              n);
        shape(head, face, {{-.134, .064, .083, -.022}, {-.076, .087, .113, .008}, {.038, .091, .105}}, n);
        shape(head, seed % 3 ? ivory : paint,
              {{-.007, .114, .139}, {.067, .109, .13, -.01}, {.101, .065, .09, -.02}}, n);
        if (detail) {
            shape(head, ink, {{-.050, .094, .069, .061}, {-.016, .098, .072, .062}}, 8);
            if (seed % 3 == 0)
                shape(hip, slate,
                      {{.077, .129, .072, -.084}, {.32, .154, .086, .041}, {.376, .119, .052, .09}}, 8);
            if (detail == 2)
                for (float s : {-1.f, 1.f})
                    bar(head + F(s * .043, .086, -.08), head + F(s * .043, .097, .054), .011, slate);
        }
        for (float s : {-1.f, 1.f}) {
            F pedal = crank + s * (.137f * X + .165f * (U * cosf(phase) + Z * sinf(phase)));
            F foot = pedal + F(0, .067, -.048);
            F start = hip + .095f * s * X, delta = foot - start;
            F knee = start + .5f * delta +
                     glm::normalize(glm::cross(delta, X)) *
                         sqrtf(max(0.f, .43f * .43f - .25f * glm::dot(delta, delta)));
            limb(start, knee, .086, .065, jeans);
            limb(knee, foot, .062, .041, jeans);
            limb(hip + F(s * .155, .36, .225), hip + F(s * .232, .155, .352), .069, .055, coat);
            limb(hip + F(s * .232, .155, .352), stem + .147f * U + .24f * s * X, .055, .039, coat);
            if (detail) {
                bar(crank + .106f * s * X, pedal, .014, chrome);
                shape(foot, ivory, {{-.064, .056, .117, .032}, {-.018, .052, .103, .028}, {.022, .045, .06}},
                      n);
                shape(stem + .147f * U + .24f * s * X, ink, {{-.034, .042, .053}, {.035, .037, .048}}, n);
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
inline void append(Mesh &mesh, F eye, double seconds, int quality) {
    const float limit = quality == 2 ? 130.f : quality ? 96.f : 63.f;
    visitWithDistance(eye, seconds, limit, [&](F p, F forward, F gradient, double d, unsigned i, float d2) {
        int detail = d2 < sq(quality == 2 ? 31.f : 19.f) ? 2 : d2 < sq(quality ? 63.f : 39.f) ? 1 : 0;
        Bike bike{{mesh, p, glm::cross(forward, U), forward, gradient, 1.f, detail}};
        size_t first = mesh.v.size();
        bike.draw(3179 + 37 * i, d);
        // Follow both contact patches, tapering the grade above wheel
        // height so the rider's torso stays upright on uneven paving.
        float slope = glm::dot(gradient, forward);
        for (size_t j = first; j < mesh.v.size(); ++j) {
            auto &v = mesh.v[j];
            if (v.mat == 0 && v.p.y < p.y + 1.18f)
                v.p.y += min(1.f, 2.f * (p.y + 1.18f - v.p.y)) * slope * glm::dot(v.p - p, forward);
        }
    });
}
} // namespace ik::cycles
