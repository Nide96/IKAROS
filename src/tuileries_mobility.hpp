#pragma once
#include "city_walks.hpp"
#include "tuileries_space.hpp"

namespace ik::tuileries_mobility {
// A nested pair of stadium circuits. The runners turn on the open ramps,
// leaving a clear turning circle for the bikes inside their own lanes.
struct Loop {
    double west, east, lane, pace, ratio, ease;
    constexpr double length() const { return east - west; }
    constexpr double straight() const { return length() + ease * (1. - ratio); }
    constexpr double leg() const { return length() + pi * lane; }
    constexpr double half() const { return straight() + pi * lane / ratio; }
};
constexpr Loop cycle{14., 892., 1.32, 5.08, .32, 13.};
constexpr Loop run{7., 899., 2.74, 2.93, .69, 4.};
constexpr double bikes[]{65, 141, 263, 387, 554, 693, 805, -92, -250, -405, -508, -566, -677, -834};
constexpr double runners[]{47,  127,  134,  211,  313,  453,  533,  623,  715,  846,
                           -79, -175, -261, -342, -415, -487, -559, -637, -781, -857};
constexpr unsigned firstBike = 8249, firstRunner = 163124;

struct Travel {
    double u, v, du, dv, metres, speed;
};

// Signed starting station (negative for westbound). Integrate a smooth
// braking envelope so cadence follows actual travel through each hairpin.
inline Travel travel(const Loop &c, double start, unsigned index, double seconds) {
    double lag = .5 * c.ease * (1. - c.ratio);
    double origin = (start > 0. ? start - c.west : c.half() + c.east + start) + lag;
    double phase = 2.37 * index, beat = .36 * seconds + phase;
    double clock = origin + c.pace * seconds + .39 * (sin(beat) - sin(phase));
    double speed = c.pace + .1404 * cos(beat);
    double k = floor(clock / c.half());
    double s = clock - k * c.half(), sign = fmod(k, 2.) == 0. ? 1. : -1.;
    if (s >= c.straight()) {
        double arc = (s - c.straight()) * c.ratio, a = arc / c.lane;
        double dx = sign * cos(a), dy = -sign * sin(a);
        return {(sign > 0. ? c.east : c.west) - dy * c.lane,
                c.lane * dx,
                dx,
                dy,
                k * c.leg() + c.length() + arc,
                speed * c.ratio};
    }
    double t = std::min(s, c.straight() - s), f = std::min(1., t / c.ease);
    double d = t - (1. - c.ratio) * c.ease * (f - f * f * f * (1. - .5 * f));
    if (s > c.straight() * .5)
        d = c.length() - d;
    speed *= std::lerp(c.ratio, 1., f * f * (3. - 2. * f));
    return {sign > 0. ? c.west + d : c.east - d, sign * c.lane, sign, 0., k * c.leg() + d, speed};
}

inline V pavement(double u, double v) {
    // Match the gentle crossfall of the original western ramp and its
    // two-metre blend into the flat extension.
    double crossfall = .006 * v * std::clamp((88.18 - u) * .5, 0., 1.);
    if (u < 30.) {
        // The open ramp has two shallow gutters and a small rise at its toe.
        double crown = .002 + .006 * std::abs(v);
        if (v < 0.)
            crown -= .009 * std::max(0., 1. - std::abs(v + 1.32) / 1.32);
        crossfall += crown * std::min(1., (30. - u) / 3.) + .012 * std::max(0., 1. - std::abs(u - 27.) / 3.);
    }
    return tuileries::point(u, v, crossfall);
}
inline paris_walk::Place position(const Travel &t) {
    V a = pavement(t.u + .4, t.v) - pavement(t.u - .4, t.v);
    V b = pavement(t.u, t.v + 1.) - pavement(t.u, t.v - 1.);
    V dx = glm::normalize(V(a.x, 0, a.z)), dz = glm::normalize(V(b.x, 0, b.z));
    V forward = glm::normalize(t.du * dx + t.dv * dz);
    return {F(pavement(t.u, t.v)), F(forward), F(dx * (a.y / .8) + dz * (b.y * .5)), t.speed};
}

inline bool near(F eye, float reach) {
    if (eye.x < 2844.f - reach || eye.x > 3689.f + reach || eye.z < -490.f - reach ||
        eye.z > -180.f + reach || eye.y > 9.f || eye.y < -.5f)
        return false;
    if (tuileries::locate(V(eye)))
        return true;
    // At either portal include the open ramp and the turn onto the return leg.
    auto ramp = [&](double u, float half) {
        F delta = eye - F(tuileries::point(u));
        return glm::dot(delta, delta) < sq(half + reach);
    };
    return ramp(19., 19.f) || ramp(898., 8.f);
}

inline void visit(F eye, double seconds, float range, const paris_walk::Aircraft &aircraft, auto bike,
                  auto jogger) {
    if (aircraft.trial || !near(eye, range))
        return;
    auto each = [&](const Loop &loop, const auto &starts, auto emit) {
        for (unsigned j = 0; j < std::size(starts); ++j) {
            Travel t = travel(loop, starts[j], j, seconds);
            F delta = F(pavement(t.u, t.v)) - eye;
            float d2 = glm::dot(delta, delta);
            if (d2 <= range * range)
                emit(t, j, d2);
        }
    };
    each(cycle, bikes, [&](const Travel &t, unsigned j, float d2) {
        auto p = position(t);
        bike(p.point, p.forward, p.gradient, t.metres, firstBike + j, d2, t.speed);
    });
    each(run, runners, [&](const Travel &t, unsigned j, float) {
        unsigned seed = firstRunner + 17 * j;
        auto p = position(t);
        p.manner = paris_walk::manner(seed, seconds, 1., 0);
        auto &m = p.manner;
        m.running = true;
        m.phone = false;
        m.swing = .83f + .21f * float(unit(seed + 20));
        m.lookUp -= .06f;
        city_walks::Person runner{
            p, seed, city_walks::Role::Runner, t.metres / paris_walk::runStride, t.metres, true, j};
        runner.place.manner = paris_walk::react(p, aircraft, seed, true, runner.scale());
        jogger(runner);
    });
}
} // namespace ik::tuileries_mobility
