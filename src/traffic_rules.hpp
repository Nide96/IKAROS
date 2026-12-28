#pragma once
#include "pedestrian.hpp"
#include "sumo_queue.hpp"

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
// Phase samples exported by SUMO at 10 Hz. Both directions reference the
// same immutable clock, including when a replay seeks across its seam.
struct Signal {
    std::vector<uint8_t> states;
    double period() const { return states.size() * .1; }
    unsigned at(double seconds) const {
        return states[size_t(std::floor(wrap(seconds * 10., double(states.size())) + 1.e-9)) % states.size()];
    }
};

struct Footway {
    std::vector<double> departures;
    struct Errand {
        double start, length;
        int goal;
    };
    std::vector<Errand> errands;
    double distance = 0.;
    F forward{};
    std::array<float, 2> height{};
};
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
    std::shared_ptr<const Signal> signal{};
    unsigned shift = 0;
    // An amber clearance interval precedes an all-red interval. At a
    // pedestrian crossing both directions get the same green.
    Aspect aspect(double seconds, bool pedestrian) const {
        if (signal)
            return Aspect((signal->at(seconds) >> shift) & 3);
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
    std::shared_ptr<const sumo::Pair> profile{};

    static Motion recover(double delta, double elapsed, double duration) {
        double q = elapsed / duration;
        if (q >= 1. || delta <= 0.)
            return {};
        return {delta * (1. - q * q * (3. - 2. * q)), 1. + delta * 6. * q * (1. - q) / duration};
    }

    Motion calibrated(double u, double wait) const {
        // Anchor the profile to the exact stop, not the last rounded SUMO
        // timestamp. The original controller still determines right of way.
        const auto &down = profile->braking;
        const double t = u + down.advance();
        if (t <= 0.)
            return {};
        if (t < down.length) {
            const auto v = down.at(t);
            if (v.rate == 1.)
                return {};
            return {std::max(0., t - v.distance), v.rate, float(sm(0., .20, 1. - v.rate))};
        }
        if (u <= wait)
            return {u, 0., 1.f};
        const auto &start = profile->launch;
        if (u < wait + start.length) {
            const auto v = start.at(u - wait);
            return {u - v.distance, v.rate, float(1. - sm(0., .16, v.rate))};
        }
        return recover(wait + start.length - start.advance(), u - wait - start.length, recovery);
    }

    Motion leader(double u, double wait) const {
        if (profile)
            return calibrated(u, wait);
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
        return recover(wait + half, u - wait - ramp, recovery);
    }

    Motion following(double u) const {
        if (!profile || u <= -5.)
            return {};
        const auto &tail = profile->follower;
        double t = u + 5.;
        if (t >= tail.length)
            return recover(tail.length - tail.advance(), t - tail.length, 8.);
        const auto q = tail.at(t);
        const double slowing = tail.at(t - .15).rate - tail.at(t + .15).rate;
        const double delay = t - q.distance;
        return {delay > 1e-12 ? delay : 0., q.rate, float(sm(.004, .065, slowing))};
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
        constexpr double reaction = 1.55;
        // The FCD driver follows the simulated leader. Retain the geometric
        // safety floor on bends where the original road may be slower.
        const double width = profile ? .32 : 1.15;
        const auto ahead = leader(u + interval - reaction, wait - interval);
        auto own = following(u);
        own.following = own.delay > 0.;
        double limit = ahead.delay + gap + reaction - interval - own.delay;
        if (limit <= -width)
            return own;
        double weight = std::min(1., (limit + width) / (2. * width));
        double delay = limit >= width ? limit : width * weight * weight;
        return {own.delay + delay, std::lerp(own.rate, ahead.rate, weight),
                std::max(own.brake, float(weight) * ahead.brake), true};
    }
};

struct Site {
    Rule rule{};
    Approach a{}, b{};
    F start{}, end{};
    std::array<float, 13> floor{};
    double crossingStart = 0., duration = 0.;
    unsigned id = 0;
    std::shared_ptr<const Footway> path{};
    bool footOnly = false, closedA = false, closedB = false;
    bool pedestrian() const { return rule == Rule::Pelican || rule == Rule::Zebra; }
    bool lights() const { return rule == Rule::Junction || rule == Rule::Pelican; }
    bool paired() const { return b.route != ~0u; }
    void signs(auto visit) const {
        if (footOnly)
            return;
        if (!closedA && (rule != Rule::GiveWay || !closedB))
            visit(a);
        if (paired() && !closedB && rule != Rule::GiveWay)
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
    // The full journey starts and ends on the pavement. Consecutive
    // departures can be in separate all-red windows of unequal length.
    struct Trip {
        double age, interval, number;
        size_t index;
    };
    Trip trip(double seconds) const {
        const auto &events = path->departures;
        const double loop = a.signal->period(), now = wrap(seconds, loop);
        auto next = std::upper_bound(events.begin(), events.end(), now);
        double last = next == events.begin() ? events.back() - loop : *(next - 1);
        double until = next == events.end() ? loop + events.front() : *next;
        return {now - last, until - last,
                std::floor(seconds / loop) * events.size() + double(next - events.begin()) - 1.,
                next == events.begin() ? events.size() - 1 : size_t(next - events.begin() - 1)};
    }
    bool walkSignal(double seconds) const { return path && trip(seconds).age < duration; }
    void journey(double seconds, auto visit) const;
    void walker(double seconds, auto visit) const {
        if (path)
            return journey(seconds, visit);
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

// Use the promenade destination preference to choose how far to go along
// this kerb. Both arms were probed for two metres. An address check or a
// short look around consumes waiting time only, never the crossing margin.
inline void Site::journey(double seconds, auto visit) const {
    auto [age, span, number, event] = trip(seconds);
    const unsigned seed = 937219u + 331u * id;
    const bool back = wrap(number, 2.) > .5;
    const auto [startDistance, length, goal] = path->errands[event];
    F across = (end - start) * F(1, 0, 1);
    const double width = glm::length(across);
    across /= float(width);
    F heading = back ? -across : across;
    const double ramp = .50;
    double left = std::max(0., duration - age);
    double rate = std::min({1., age / ramp, left / ramp});
    double u = age < ramp    ? .5 * age * rate
               : left < ramp ? duration - ramp - .5 * left * rate
                             : age - ramp * .5;
    double q = u / (duration - ramp);
    float fraction = float(back ? 1. - q : q);
    int i = std::clamp(int(12 * fraction), 0, 11);
    F gradient = across * float((floor[i + 1] - floor[i]) * 12 / width);
    F p = point(fraction);
    double speed = rate * width / (duration - ramp);
    double walk = std::floor(number / path->errands.size()) * path->distance + startDistance + q * width;
    float waiting = 0.f;
    if (age >= duration) {
        double t = age - duration, hold = span - duration;
        const double leg = 1.1 * length;
        const double active = std::min(t, hold - t);
        const double f = std::clamp((active - .54) / leg, 0., 1.);
        const float side = float(length * sm(0., 1., f));
        float rise = .5f * (path->height[!back] - (back ? start.y : end.y));
        p += side * (path->forward + F(0, rise, 0));
        gradient = path->forward * rise;
        bool returnToKerb = t > hold * .5;
        speed = 6. * f * (1. - f) / 1.1;
        rate = speed / 1.36;
        // A half turn while at the destination, then face the crossing
        // again before stepping off. Smooth the turns only at rest.
        double angle =
            .5 * pi *
            (sm(0., .54, t) + 2. * sm(hold * .5 - .38, hold * .5 + .38, t) - sm(hold - .54, hold, t));
        heading = float(std::cos(angle)) * heading + float(std::sin(angle)) * path->forward;
        walk += returnToKerb ? 2. * length - side : side;
        waiting = float(1. - sm(.03, .93, speed));
    }
    auto pose = paris_walk::manner(seed, seconds, rate);
    pose.phone = waiting > .5f && goal == 1;
    paris_walk::Place place{p, heading, gradient, speed, pose, goal, waiting};
    visit(place, walk, seed, false);
}
} // namespace ik::traffic
