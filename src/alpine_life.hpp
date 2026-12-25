#pragma once
#include "mesh.hpp"
#include "water_motion.hpp"

namespace ik::alpine_life {
struct Stats {
    unsigned walkers = 0, birds = 0, boats = 0, festive = 0;
};

inline void kayak(Mesh &m, Paddle boat, double t, F deck, bool detail) {
    F p = boat.center, z = boat.heading, x = glm::cross(U, z);
    // Flared bow, recessed cockpit and a V keel below the waterline.
    auto point = [&](float u, float v, float w) { return p + x * u + U * v + z * w; };
    for (float side : {-1.f, 1.f}) {
        for (unsigned i = 1; i < std::size(lines); ++i) {
            auto a = lines[i - 1], b = lines[i];
            F A = point(a.halfWidth * side, a.rise, a.aft), B = point(b.halfWidth * side, b.rise, b.aft);
            F C = point(a.halfWidth * side * .78f, .026f, a.aft),
              D = point(b.halfWidth * side * .78f, .026f, b.aft);
            m.quad(A, B, D, C, deck);
            m.quad(C, D, point(0, -.157f, b.aft), point(0, -.157f, a.aft), ink);
            m.quad(A, point(0, a.rise + .05f, a.aft), point(0, b.rise + .05f, b.aft), B, i == 3 ? ink : deck);
            if (detail) {
                m.tubeBetween(A, B, .013f, ivory, 4);
                if (i == 3)
                    m.tubeBetween(A + U * .022f, B + U * .022f, .038f, slate, 5);
            }
        }
    }
    const auto pose = stroke(boat, t);
    const auto &[hip, chest, center, shaft, phase] = pose;
    F jacket(.96f, .32f, .048f), cloth(.07f, .19f, .29f), skin(.8f, .55f, .34f);
    m.tubeBetween(hip, chest, .126f, jacket, 7, 0, .174f);
    m.tubeBetween(chest, chest + .082f * U, .16f, cloth, 6, 0, .085f);
    m.tubeBetween(chest + .07f * U, chest + .23f * U, .078f, skin, 6, 0, .098f);
    m.tubeBetween(chest + .193f * U, chest + .282f * U, .111f, deck, 7, 0, .071f);
    if (detail) {
        m.tubeBetween(hip + .109f * U, hip + .157f * U, .158f, ink, 8);
        m.tubeBetween(hip + .215f * U, hip + .248f * U, .17f, ivory, 8);
        m.tubeBetween(chest + .14f * U, chest + .179f * U, .103f, ink, 7);
        F front = glm::normalize(z - .32f * cosf(phase) * x);
        F brim = chest + .198f * U;
        m.tubeBetween(brim + .071f * front, brim + .148f * front, .021f, deck, 5, 0, .013f);
        m.tubeBetween(chest + .134f * U + .084f * front, chest + .121f * U + .109f * front,
                      .018f, skin, 4, 0, .011f);
    }
    // A single shaft with two blades. Hands remain on it as the paddler
    // alternates strokes and rotates the shoulders.
    m.tubeBetween(center - .87f * shaft, center + .87f * shaft, .017f, ink, 5);
    F width = .089f * glm::normalize(glm::cross(shaft, z));
    for (float side : {-1.f, 1.f}) {
        F outward = side * shaft;
        auto [shoulder, elbow, hand] = pose.arm(z, side);
        m.tubeBetween(shoulder, elbow, .069f, cloth, 5, 0, .047f);
        m.tubeBetween(elbow, hand, .047f, cloth, 5, 0, .035f);
        F end = center + 1.178f * outward, root = center + .81f * outward;
        m.quad(root - .29f * width, root + .29f * width, end + width, end - width, amber);
        if (detail)
            m.tubeBetween(hand - .038f * shaft, hand + .038f * shaft, .042f, skin, 5);
    }
}

struct Thermal {
    F center;
    float radius, period;
};
constexpr Thermal spirals[]{{{7, 29, -67}, 26, 17}, {{-24, 24, -184}, 36, 23}, {{1, 42, -265}, 29, 19}};
inline F flight(Thermal site, double t, F eye) {
    float a = float(fmod(t / site.period, 1.) * 2. * pi);
    F p = site.center + radial(a) * site.radius + U * (3.45f * sinf(a * 2.f));
    return p + U * float(4.5 * sm(23., 4., glm::distance(p, eye)));
}

inline void raptor(Mesh &m, Thermal site, double t, F eye, bool detail) {
    F p = flight(site, t, eye), f = glm::normalize(flight(site, t + .02, eye) - flight(site, t - .02, eye));
    F lateral = glm::normalize(glm::cross(U, f));
    // Outward wing rises in a bank. Long glides separate the power strokes.
    float bank = atanf(float(site.radius * sq(2. * pi / site.period) / gravity));
    F right = lateral * cosf(bank) + glm::cross(f, lateral) * sinf(bank), up = glm::cross(f, right);
    float phase = float(fmod(2. * pi * t * 2.47, 2. * pi));
    float effort = float(sm(.22, .91, sin(t * .94 + site.radius)));
    F mantle(.28, .183, .092), wing(.164, .114, .071), wingtips(.087, .07, .057);
    m.tubeBetween(p - .26f * f, p + .205f * f, .052f, mantle, 6, 0, .086f);
    m.tubeBetween(p + .162f * f, p + .314f * f, .079f, wing, 6, 0, .052f);
    if (detail)
        m.tubeBetween(p + .30f * f, p + .38f * f - .024f * up, .035f, amber, 5, 0, .005f);
    m.quad(p - .19f * f - .067f * right, p - .19f * f + .067f * right, p - .50f * f + .138f * right,
           p - .50f * f - .138f * right, wing);
    for (float side : {-1.f, 1.f}) {
        auto arm = [&](float a) { return right * (side * cosf(a)) + up * sinf(a); };
        F wrist = p + .54f * arm(.085f + effort * .52f * sinf(phase));
        F outer = arm(.02f + effort * .84f * sinf(phase - .61f));
        F tip = wrist + .39f * outer;
        m.quad(p + .139f * f, wrist + .208f * f, wrist - .137f * f, p - .204f * f, mantle);
        m.quad(wrist + .208f * f, tip + .129f * f, tip - .114f * f, wrist - .137f * f, wing);
        if (detail) {
            for (int j = 0; j < 6; ++j) {
                F a = tip + f * (.129f - .041f * j),
                  b = a + .137f * outer + f * (.012f - .016f * j) - up * (.008f * j);
                m.quad(a, b, b - .026f * f, a - .041f * f, wingtips);
            }
        } else
            m.tri(tip + .129f * f, tip + .143f * outer, tip - .114f * f, wingtips);
    }
}

inline void windsock(Mesh &m, F base, float length, double t, bool detail, const World &env) {
    F pole = base + U * length;
    m.tubeBetween(base, pole + U * .17f, .042f, chrome, 6, 0, .023f);
    m.disk(pole + U * .197f, .061f, .063f, amber, 6, 8);
    // Sample the same gusts as the drone. The mouth stays rigid, with slack
    // and a travelling wave increasing towards the trailing edge.
    F wind(env.wind(V(pole), t));
    float speed = glm::length(F2(wind.x, wind.z));
    F dir = speed > .01f ? F(wind.x, 0, wind.z) / speed : X;
    F side = glm::cross(dir, U);
    float lift = float(sm(.08, 1.32, speed));
    int n = detail ? 10 : 6;
    auto vertex = [&](int section, int j) {
        float u = section * .2f, radius = .197f - .109f * u;
        float a = float(2. * pi * j / n);
        float wave = float(sin(9. * t - 6. * u)) * lift;
        F p = pole + dir * (.295f + u * (.39f + lift * 1.54f)) -
              U * (u * u * (1.62f - 1.39f * lift) + .06f * u * wave);
        return p + side * (.14f * u * wave + radius * cosf(a)) + U * (radius * sinf(a));
    };
    for (int j = 0; j < n; ++j)
        for (int k = 0; k < 5; ++k)
            m.quad(vertex(k, j), vertex(k, j + 1), vertex(k + 1, j + 1), vertex(k + 1, j),
                   k % 2 ? ivory : F(1, .17, .028));
    for (int j = 0; j < 3; ++j)
        m.tubeBetween(pole, vertex(0, (n * j + 1) / 3), .008f, ink, 3);
}

inline void smoke(Mesh &m, F eye, F view, double t, F2 sky, int quality, const World &env) {
    struct Puff {
        F p;
        float radius, density, distance;
    };
    std::array<Puff, 48> plume;
    int count = 0;
    for (V s : stations) {
        F origin = F(s) + F(s.x > 0 ? 2 : -2, 6.17f, -1.7f);
        float d = glm::distance(eye, origin);
        if (d > 198.f || glm::dot(origin - eye, view) < -40.f)
            continue;
        int n = 12 + 6 * quality;
        for (int j = 0; j < n; ++j) {
            float age = float(fmod(t * .192 + double(j) / n + .35, 1.));
            if (age < 0)
                age += 1.f;
            float depth = float(sm(0, .08, age) * sm(1., .34, age) * sm(198., 152., d));
            // Advect each puff with the gust at emission, preserving the
            // chimney mouth even while the wind veers along the shore.
            F wind(env.wind(V(origin), t - age / .192));
            float curl = float(sin(t * 1.17 - age * 9.));
            F p = origin + U * (age * 5.45f) + age * (wind * 4.77f + Z * (.53f * curl));
            float radius = .242f + 1.31f * age;
            float dist = glm::distance(p, eye);
            float alpha = depth * (.22f + .094f * sky.y) * float(sm(radius, radius * 2.f, dist)) * 18.f / n;
            if (alpha > .004f)
                plume[count++] = {p, radius, alpha, dist};
        }
    }
    std::sort(plume.begin(), plume.begin() + count,
              [](const Puff &a, const Puff &b) { return a.distance > b.distance; });
    for (int i = 0; i < count; ++i) {
        auto [p, radius, alpha, d] = plume[i];
        F front = (p - eye) / d;
        F x = glm::normalize(glm::cross(front, abs(front.y) < .98f ? U : Z)) * radius;
        F y = glm::cross(x, front) * 1.13f;
        F color = glm::mix(F(.476, .50, .53), F(.855, .86, .873), min(1.f, (radius - .2f) * 1.25f));
        unsigned first = unsigned(m.v.size());
        for (float b : {-1.f, 1.f})
            for (float a : {-1.f, 1.f})
                m.add(p + a * x + b * y, F(a, b, alpha), color, 11);
        m.face(first, first + 1, first + 2);
        m.face(first + 1, first + 3, first + 2);
    }
}

inline Stats append(Mesh &people, std::array<glm::vec4, 4> &wakes, int &wakeCount, F eye, F view, double t,
                    F2 sky, int quality, bool christmas, World env = {}) {
    Stats stats;
    quality = clamp(quality, 0, 2);
    for (auto route : routes) {
        Paddle boat = position(route, t);
        float d = glm::distance(eye, boat.center);
        if (d > 230.f + quality * 65.f)
            continue;
        if (wakeCount < int(wakes.size()))
            wakes[wakeCount++] = {boat.center.x, boat.center.z, boat.heading.x, boat.heading.z};
        kayak(people, boat, t, route.x < -20 ? F(.99, .53, .025) : F(.05, .73, .68),
              d < 62.f + quality * 18.f);
        ++stats.boats;
    }
    for (auto site : spirals) {
        float d = glm::distance(flight(site, t, eye), eye);
        if (d > 218.f + quality * 50.f)
            continue;
        raptor(people, site, t, eye, d < 80.f + quality * 24.f);
        ++stats.birds;
    }
    if (glm::distance(eye, buoy) < 178.f) {
        F p = buoyAt(t);
        people.disk(p, .51f, .28f, ink, 12);
        people.disk(p + .225f * U, .42f, .17f, amber, 12);
        windsock(people, p + .28f * U, 3.8f, t, quality > 0, env);
    }
    for (V s : stations) {
        F dock(s);
        if (glm::distance(eye, dock) > 209.f)
            continue;
        float side = s.x > 0 ? 1.f : -1.f;
        F corner = dock + F(-6.40f * side, 0, 3.78f);
        windsock(people, corner + U * 1.293f, 3.85f, t, quality > 0, env);
        if (christmas) {
            auto before = people.idx.size();
            float limit = quality == 0 ? 76.f : 135.f;
            if (glm::distance(eye, dock) < limit) {
                F last{};
                for (int j = 0; j <= 10; ++j) {
                    F bulb = dock +
                             F((-6.40f + j * .32f) * side, 1.02f - .31f * sinf(float(pi * j / 10.)), -3.84f);
                    if (j)
                        people.tubeBetween(last, bulb, .01f, ink, 3);
                    people.disk(bulb, .044f, .09f, j % 3 ? F(1, .67, .18) : F(.27, .85, 1.), 4, 8);
                    last = bulb;
                }
            }
            stats.festive += unsigned((people.idx.size() - before) / 3);
        }
    }
    smoke(people, eye, view, t, sky, quality, env);
    return stats;
}
} // namespace ik::alpine_life
