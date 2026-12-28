#pragma once
#include "city_walks.hpp"

// CPU poses shared by both render paths and by drone contacts. Coordinates
// are local Lambert-93 metres, increasing X downstream to upstream.
namespace ik::quais_pietons {
using city_walks::Person;
using city_walks::Role;

struct Way {
    city_walks::Course route;
    unsigned runners;
    int side; // Water is to the right (+1) or left (-1) along the axis.
};

constexpr Way way(F2 start, F2 axis, float length, float width, unsigned people, unsigned runners,
                  unsigned first, unsigned count, int side, bool covered = false) {
    // When the quay is wide enough, runners have the outer line on both
    // straights and turns. Walkers can shorten their loop without crossing it.
    float radius = runners ? width - 1.08f : width;
    return {{start, axis, length, radius, width, city_walks::Kind::Visitors, people, first, count, covered},
            runners, side};
}

#include "quais_pietons_profils.inc"

inline constexpr unsigned firstSeed = 7901003, interval = 3001, step = 41;

inline bool nearQuay(const city_walks::Course &c, F eye, float r) {
    F2 delta = F2(eye.x, eye.z) - c.start;
    delta -= c.axis * clamp(glm::dot(delta, c.axis), 0.f, c.length);
    return glm::dot(delta, delta) <= sq(r + c.width + .01f);
}

// Integrate a cubic speed ramp at each end of the straight. The return
// is taken at a lower, constant speed. Stride and velocity are continuous
// even when the simulation seeks into the turn, with no per-frame state.
inline void jog(const Way &w, unsigned first, double t, F eye, float r, const paris_walk::Aircraft &drone,
                auto &callback) {
    auto c = w.route;
    c.radius = c.width - .07f;
    constexpr double ramp = 3.6;
    const double ratio = c.radius > 2.f ? .70 : .61;
    double straight = c.length + ramp * (1. - ratio);
    double half = straight + pi * c.radius / ratio;
    double pace = 2.71 + .42 * unit(first + 117);
    for (unsigned j = 0; j < w.runners; ++j) {
        unsigned seed = first + step * (c.parties + j);
        // Keep both arms free, and leave the delivery pack at home.
        while (unit(seed + 6) < .39)
            ++seed;
        double beat = t * .58 + 2. * pi * unit(seed);
        double offset = 2. * half * (unit(first + 15) + (j + .52 * unit(seed + 8)) / w.runners);
        double clock = t * pace + offset + .27 * sin(beat);
        double speed = pace + .1566 * cos(beat);
        double k = floor(clock / half);
        double s = clock - k * half;
        double distance;
        if (s >= straight) {
            distance = c.length + ratio * (s - straight);
            speed *= ratio;
        } else {
            double u = std::min(s, straight - s);
            double f = std::min(1., u / ramp);
            double a = u - (1. - ratio) * ramp * (f - f * f * f * (1. - .5 * f));
            distance = s < .5 * straight ? a : c.length - a;
            speed *= std::lerp(ratio, 1., f * f * (3. - 2. * f));
        }
        double walk = k * city_walks::half(c) + distance;
        auto path = city_walks::locate(c, walk).path;
        auto p = city_walks::ground(c, path, grades);
        F delta = p.point - eye;
        if (glm::dot(delta, delta) > r * r)
            continue;
        p.speed = speed;
        auto &m = p.manner;
        m = paris_walk::manner(seed, t, 1., 0);
        m.running = true;
        m.swing = .85f + .19f * float(unit(seed + 20));
        m.phone = false;
        m.gaze *= .57f;
        m.lookUp -= .063f;
        Person runner{p, seed, Role::Runner, walk / paris_walk::runStride, walk, c.covered, j};
        runner.place.manner = paris_walk::react(p, drone, seed, c.covered, runner.scale());
        callback(runner);
    }
}

inline void watch(const Way &w, Person &person) {
    auto &p = person.place;
    auto &m = p.manner;
    m.phone = false;
    // Keep companions in conversation while walking. Face the river only
    // at a planned stop, never when yielding to a slower party.
    const float rest = (1.f - m.moving) * (1.f - p.yielding);
    if (rest <= 0.f)
        return;
    float side = glm::dot(F2(p.forward.x, p.forward.z), w.route.axis) > 0.f ? w.side : -w.side;
    person.bodyTurn = side * rest * (person.role == Role::Camera ? 1.54f : 1.20f);
    p.forward = cosf(person.bodyTurn) * p.forward + sinf(person.bodyTurn) * person.side();
    m.gaze = std::lerp(m.gaze, side * (.31f + .11f * m.breath), rest);
    m.lookUp = std::lerp(m.lookUp, -.16f + .12f * m.weight, rest);
    if (person.role == Role::Camera) {
        m.photo = rest * float(sm(-.78, .35, sin(m.seconds * 1.23 + unit(person.seed) * 6.28)));
        m.gesture *= 1.f - m.photo;
        m.gaze *= 1.f - m.photo;
        m.lookUp *= 1.f - m.photo;
    } else if (person.role == Role::Guide)
        m.gesture = std::max(m.gesture, rest * (.72f + .21f * m.emphasis));
}

inline void visit(bool paris, F eye, double seconds, float r, const paris_walk::Aircraft &drone,
                  auto callback) {
    if (!paris || eye.x < 425.f - r || eye.x > 5170.f + r || eye.z < -699.f - r || eye.z > 580.f + r ||
        std::abs(eye.y - 2.f) > r + 2.f)
        return;
    for (unsigned i = 0; i < std::size(ways); ++i) {
        const auto &w = ways[i];
        const auto &c = w.route;
        if (!nearQuay(c, eye, r))
            continue;
        const unsigned first = firstSeed + i * interval;
        const bool wide = c.radius >= .75f;
        paris_walk::circuit(
            eye, seconds, r, c.length, c.radius, wide ? .77f : .12f, int(c.parties), first, step,
            unit(first), 1.04 + .30 * unit(first + 1), c.covered,
            [&](paris_walk::Track path) {
                // A passing walker sidesteps while still looking ahead. The instantaneous
                // lateral velocity can change sign between two neighbours. Keep that
                // full velocity for the feet without snapping the torso sideways.
                if (std::abs(path.dx) >= .99999f)
                    path.dy *= .10f;
                return city_walks::ground(c, path, grades);
            },
            [&](const paris_walk::Place &place, double walk, unsigned seed, bool covered) {
                unsigned j = (seed - first) / step;
                bool leader = wide && j % 5 == 0 && j + 1 < c.parties;
                Role role = leader ? Role::Guide : j % 5 == 2 ? Role::Camera : Role::Tourist;
                Person person{place, seed, role, walk, walk, covered, j};
                watch(w, person);
                auto &p = person.place;
                p.manner = paris_walk::react(p, drone, seed, person.covered, person.scale());
                callback(person);
            }, 3.4f);
        if (w.runners)
            jog(w, first, seconds, eye, r, drone, callback);
    }
}
} // namespace ik::quais_pietons
