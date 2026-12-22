#pragma once
#include "pedestrian.hpp"

namespace ik::traffic {
// The route clock measures travel in seconds at the free-flow speed. All
// rules are functions of arrival time, never of the previous video frame.
// This also gives random access during a replay or a swept impact query.
constexpr double interval = 8., period = 2. * interval;
inline double wrap(double t, double length = period) {
    return t - length * std::floor(t / length);
}
enum class Rule { Junction, GiveWay, Pelican, Zebra };
enum class Aspect { Red, Amber, Green };
struct Motion {
    double delay = 0., rate = 1.;
    float brake = 0.f;
    bool following = false;
};

struct Approach {
    unsigned route = 0, stop = 0, conflict = 0;
    F center{}, forward{}, post{};
    float grade = 0.f;
    double arrival = 0., release = 0., gap = 0.;
    // An amber clearance interval precedes an all-red interval. At a
    // pedestrian crossing both directions get the same green.
    Aspect aspect(double seconds, bool pedestrian) const {
        double t = wrap(seconds - release + .35);
        double green = pedestrian ? 6.5 : 5.85;
        return t < green ? Aspect::Green : t < green + 1.4 ? Aspect::Amber : Aspect::Red;
    }
};

// Retiming bounds the spatial query to this section and its predecessor.
// A follower sees its leader 1.55 s earlier, with a second, fixed allowance
// for the car length and standstill clearance. The smooth maximum avoids a
// step in speed when a driver catches up with or leaves a queue.
struct Driver {
    double station = 0., release = 0., gap = 0., recovery = 0.;
    bool yield = false;
    int emptySlot = -1;

    Motion leader(double u, double wait) const {
        constexpr double ramp = 3., half = ramp * .5;
        if (u <= -half)
            return {};
        if (u < half) {
            double q = (u + half) / ramp;
            return {half * q * q, 1. - q, float(sm(0., .20, q))};
        }
        if (u <= wait)
            return {u, 0., 1.f};
        if (u < wait + ramp) {
            double q = (u - wait) / ramp;
            return {u - half * q * q, q, float(1. - sm(0., .16, q))};
        }
        // Once clear, spread the return to cruising time across the road.
        double q = (u - wait - ramp) / recovery;
        if (q >= 1.)
            return {};
        const double lag = wait + half;
        return {lag * (1. - q * q * (3. - 2. * q)), 1. + lag * 6. * q * (1. - q) / recovery};
    }

    Motion motion(double u, double arrival) const {
        if (yield) {
            // Reserve a gap behind the main road. When the main road is
            // already clear the driver is free to maintain cruising speed.
            if (u <= -5. || u >= 1. + recovery || gap <= 0.)
                return {};
            bool approaching = u < 1.;
            double q = approaching ? (u + 5.) / 6. : (1. + recovery - u) / recovery;
            double change = gap * 6. * q * (1. - q);
            return {gap * q * q * (3. - 2. * q), 1. + change / (approaching ? -6. : recovery),
                    approaching ? float(sm(0., .35, q) * (1. - sm(.49, .64, q))) : 0.f};
        }
        double wait = wrap(release - arrival);
        if (emptySlot >= 0) {
            // Recover the same reservation for the leader and its follower,
            // even if the second car reaches the line after the release.
            double slot = std::round((arrival + wait - release) / period) - (wait >= interval);
            if (wrap(slot, 4.) == emptySlot)
                return {};
        }
        if (wait < interval)
            return leader(u, wait);
        constexpr double reaction = 1.55, width = 1.15;
        const auto ahead = leader(u + interval - reaction, wait - interval);
        double limit = ahead.delay + gap + reaction - interval;
        if (limit <= -width)
            return {};
        double weight = std::min(1., (limit + width) / (2. * width));
        double delay = limit >= width ? limit : width * weight * weight;
        return {delay, 1. + weight * (ahead.rate - 1.), float(weight) * ahead.brake, true};
    }
};

struct Site {
    Rule rule{};
    Approach a{}, b{};
    F start{}, end{};
    std::array<float, 13> floor{};
    double crossingStart = 0., duration = 0.;
    unsigned id = 0;
    bool pedestrian() const { return rule == Rule::Pelican || rule == Rule::Zebra; }
    bool lights() const { return rule == Rule::Junction || rule == Rule::Pelican; }
    bool paired() const { return b.route != ~0u; }
    void signs(auto visit) const {
        visit(a);
        if (paired() && rule != Rule::GiveWay)
            visit(b);
    }
    F point(float q) const {
        float s = std::clamp(q, 0.f, 1.f) * 12.f;
        int i = std::min(int(s), 11);
        F p = glm::mix(start, end, q);
        p.y = glm::mix(floor[i], floor[i + 1], s - float(i));
        return p;
    }
    // A walker sometimes stays on the pavement for an extra cycle. Only
    // unlit crossings allow traffic to pass without stopping in that slot.
    int emptySlot() const { return rule == Rule::Zebra ? int(unit(id + 7327) * 4.) : -1; }
    void walker(double seconds, auto visit) const {
        // Start and stop with a half-second speed ramp. Wait on the
        // pavement, then turn to face the return crossing without popping.
        double slot = std::floor((seconds - crossingStart) / period);
        int empty = emptySlot();
        bool waiting = wrap(slot, 4.) == empty;
        // Count completed trips, including negative replay times.
        double trips = slot - (empty < 0 ? 0. : std::floor((slot + 3 - empty) / 4.));
        bool returning = wrap(trips, 2.) > .5;
        double local = waiting ? 0. : wrap(seconds - crossingStart);
        constexpr double ramp = .50;
        const double left = std::max(0., duration - local);
        double speed = std::min({1., local / ramp, left / ramp});
        double q = local < ramp  ? .5 * local * speed
                   : left < ramp ? duration - ramp - .5 * left * speed
                                 : local - ramp * .5;
        q /= duration - ramp;
        F across = (end - start) * F(1, 0, 1);
        double length = glm::length(across);
        across /= float(length);
        float angle = float(pi * sm(duration + .45, duration + 2.1, local));
        F forward =
            (returning ? -1.f : 1.f) * (across * cosf(angle) + glm::cross(across, F(0, 1, 0)) * sinf(angle));
        float fraction = float(returning ? 1. - q : q);
        int i = std::clamp(int(12 * fraction), 0, 11);
        F grade = across * float((floor[i + 1] - floor[i]) * 12 / length);
        const unsigned seed = 937219u + 331u * id;
        paris_walk::Place place{point(fraction), forward, grade, speed * length / (duration - ramp),
                                paris_walk::manner(seed, seconds, speed)};
        place.yielding = waiting ? 1.f : 0.f;
        visit(place, (trips + q) * length, seed, false);
    }
};
} // namespace ik::traffic
