#pragma once
#include "world.hpp"
#include "gesture.hpp"
#include <span>

namespace ik::paris_walk {
// Every leg has a choice of three stopping places or a through trip.
// Positions are distances in the path sampler's units. A stop has a flat
// section, a linear velocity ramp and smooth catch-up on either side.
// Value and derivative match the unmodified path at both boundaries.
struct Pace {
    double offset = 0, rate = 1;
    int destination = -1;
};
inline unsigned tripKey(unsigned seed, int64_t leg) {
    return seed ^ (unsigned(leg) * 0x9e3779b9u);
}
inline int preference(unsigned key) {
    return int(unit(key + 49) * 4);
}
// A guide can share the actual halt with the rest of the party without
// repeating the destination rules. Distances use the unmodified leg clock.
struct StopWindow {
    double progress = 0., hold = 0.;
};
inline Pace itinerary(unsigned seed, double station, double straight, double half, double speed,
                      int reserved = -1, bool allowThrough = true, StopWindow *stop = nullptr) {
    double k = std::floor(station / half);
    unsigned key = tripKey(seed, int64_t(k));
    int goal = preference(key);
    if (goal == 3 && allowThrough) {
        if (stop)
            *stop = {};
        return {};
    }
    if (goal == 3)
        goal = 2;
    if (goal == reserved)
        goal = (goal + 1 + int(unit(key + 50) * 2)) % 3;
    double target = straight * (.27 + .23 * goal);
    double dt = (station - k * half) - target, d = std::abs(dt);
    double span = std::min(target, half - target);
    double hold = std::min(.174 * span, speed * (1. + 2.45 * unit(key + 51)));
    if (stop)
        *stop = {dt, hold};
    double ramp = std::min(.116 * span, speed * .86);
    if (d >= span)
        return {0., 1., goal};
    if (d <= hold)
        return {-dt, 0., goal};
    if (d < hold + ramp) {
        double u = (d - hold) / ramp;
        return {-std::copysign(d - .5 * ramp * u * u, dt), u, goal};
    }
    const double tail = span - hold - ramp, u = (d - hold - ramp) / tail;
    const double lag = hold + .5 * ramp;
    return {-std::copysign(lag * (1. - sm(0., 1., u)), dt), 1. + lag * 6. * u * (1. - u) / tail, goal};
}

// Shared between the renderer and fixed-step collision probes. Attention
// is a signed head turn. Companions walk abreast and turn towards one another.
struct Manner {
    float moving = 1, gaze = 0, gesture = 0;
    bool phone = false;
    float swing = 1;
    float lookUp = 0, flinch = 0, lean = 0, shield = 0;
    bool seated = false;
    float sip = 0;
    float breath = 0, weight = 0, emphasis = 0;
    int gestureSide = -1;
    double seconds = 0;
    // Optional activities for the city promenades. Zero keeps the ordinary
    // walk, including the original station, crossing and café actors.
    bool running = false, leash = false;
    float photo = 0;
    bool bench = false, metroPassenger = false;
    // Keep the café outfit and scale on the way to the chair. The seat
    // clock runs from standing (0) to sitting (1), backwards on departure.
    float sit = 1.f;
    float sideOffset = 0.f, sideProgress = 0.f;
    float sway = 1.f, armLag = 0.f, nod = 0.f;
    // A level seat may sit above or below the table's pavement datum.
    float floorOffset = 0.f;
    // On the Forum flights each step spans one tread, independent of stature.
    float stairStride = 0.f;
    float seatedFraction() const { return seated ? sit : 0.f; }
    bool hasCup() const { return seated && sit >= 1.f; }
};

// Keep a second, personal clock running at a red light, during a stop and
// at a café. Walk distance alone would freeze the entire upper body. These
// channels are functions of absolute time so a seek needs no prior frames.
inline void inflect(Manner &m, unsigned seed, double t) {
    m.seconds = t;
    double pulse = (.96 + .77 * unit(seed + 83)) * t + 2. * pi * unit(seed + 84);
    m.breath = float(sin(pulse));
    m.weight = (1.f - m.moving) * float(sin(.64 * pulse + 2. * pi * unit(seed + 85)));
    m.emphasis = float(sin(3.9 * pulse + 2. * pi * unit(seed + 86)));
    m.sway = .64f + .66f * float(unit(seed + 87));
    m.armLag = .086f * (float(unit(seed + 88)) - .5f);
}

// Both partners reconstruct the same phrases on a seek. A speaker's hand
// marks one or two beats, then the listener nods before taking the floor.
// All envelopes close before the next randomised phrase starts.
struct Exchange {
    float gesture, nod, attention;
};
inline Exchange exchange(unsigned pair, double t, bool second) {
    double clock = t / (3.15 + 1.53 * unit(pair + 91)) + 2. * unit(pair + 92);
    auto turn = int64_t(std::floor(clock));
    unsigned key = tripKey(pair + 93, turn);
    double u = clock - double(turn);
    float focus = float(sm(.02, .24, u) * (1. - sm(.74, .98, u)));
    if (bool(turn & 1) == second) {
        double a = .16 + .18 * unit(key + 94);
        double reach = sm(a, a + .17, u) * (1. - sm(.58, .81, u));
        double accent = sin((unit(key + 95) > .5 ? 13. : 23.) * (u - a));
        return {float((.73 + .24 * accent) * reach), 0.f, focus};
    }
    double reply = .61 + .15 * unit(key + 96);
    double nod = sm(reply - .09, reply, u) * (1. - sm(reply, reply + .11, u));
    return {0.f, float((.53 + .47 * unit(key + 97)) * nod), focus};
}
inline Manner manner(unsigned seed, double t, double rate, int companion = 0) {
    float moving = float(sm(.02, .94, rate));
    double rhythm = t * (.45 + .40 * unit(seed + 23)) + 6.28 * unit(seed + 24);
    float glance = float(sm(.32, .94, sin(rhythm)));
    float rest = 1.f - moving;
    float side = companion ? float(companion) : unit(seed + 25) < .5 ? -1.f : 1.f;
    bool phone = !companion && unit(seed + 26) < .42;
    // Let a pair exchange glances without raising both arms in unison.
    // At a stop, unpack the phone or make an occasional small gesture.
    float beat = float(sm(-.55, .81, cos(3.8 * rhythm)));
    float action = phone ? rest : companion ? (.57f + .43f * beat) * glance : rest * beat * .68f;
    const auto brake = gesture::stop(moving);
    float turn = brake.y + rest * .26f * glance + moving * glance * (companion ? .67f : .38f);
    Manner pose{moving, side * turn, action, phone, .65f + .62f * float(unit(seed + 27))};
    inflect(pose, seed, t);
    if (!phone)
        pose.gestureSide = int(side);
    pose.lookUp = (.017f + .025f * rest) * pose.breath - brake.z +
                  (companion ? .062f * pose.emphasis * glance : .107f * rest * glance);
    return pose;
}

struct Place {
    F point, forward, gradient;
    double speed = 0.;
    Manner manner{};
    int destination = -1;
    float yielding = 0, passing = 0;
};

// An immutable aircraft snapshot. Neither the position of a chase camera
// nor the order in which the two workers finish affects a reaction.
struct Aircraft {
    F position{}, velocity{};
    bool airborne = false;
    bool trial = false; // Time trials keep the Tuileries riding lanes reserved.
};
inline Manner react(const Place &p, const Aircraft &drone, unsigned seed, bool covered, float scale = 1.f) {
    Manner pose = p.manner;
    if (!drone.airborne)
        return pose;
    F delta = drone.position - p.point - F(0, scale * (1.58f - .35f * pose.seatedFraction()), 0);
    float d2 = glm::dot(delta, delta);
    if (d2 >= 32.f * 32.f || delta.y < -2.f || (covered && delta.y > 2.4f))
        return pose;
    // Predict closest approach to the head along the relative velocity.
    // Signed time retains a short recovery after a fly-by without mutable
    // per-camera history. A hover draws a glance, a low fast pass a duck.
    F v = drone.velocity - p.forward * float(p.speed);
    float t = std::clamp(-glm::dot(delta, v) / (glm::dot(v, v) + .01f), -.95f, .72f);
    F closest = delta + t * v;
    float miss = glm::length(closest);
    // Each walker recognises the approach and relaxes at their own pace.
    float envelope = float(sm(-.66 - .29 * unit(seed + 69), -.13, t) *
                           (1. - sm(.12, .55 + .17 * unit(seed + 67), t)) *
                           (1. - sm(18., 32., sqrtf(d2))));
    float threat = envelope * float((1. - sm(1., 4.4, miss)) * sm(1.8, 9., glm::length(drone.velocity)));
    // At a distance some walkers keep talking or checking their phones.
    // A close pass always takes priority over personal interest.
    float interest = float(1. - sm(3., 6.8 + 3.2 * unit(seed + 70), sqrtf(d2)));
    float attention = std::max(threat, interest);
    if (attention <= 0.f)
        return pose;
    F side = glm::cross(p.forward, F(0, 1, 0));
    float lateral = glm::dot(delta, side);
    float turn = atan2f(lateral, std::max(.9f, glm::dot(delta, p.forward)));
    float elevation = atan2f(delta.y, std::max(.9f, glm::length(F2(delta.x, delta.z))));
    pose.gaze = std::lerp(pose.gaze, std::clamp(turn, -1.15f, 1.15f), attention);
    pose.flinch = threat * (.72f + .28f * float(unit(seed + 65)));
    float offset = glm::dot(closest, side);
    pose.lean = std::lerp(pose.lean, -std::clamp(offset, -1.f, 1.f), pose.flinch);
    // Some people only duck. Others guard the exposed side of the face.
    // A personal bias breaks ties overhead without snapping between arms.
    float bias = unit(seed + 68) < .5 ? -.32f : .32f;
    pose.shield = float(sm(.23, .59, unit(seed + 66)) * sm(.10, .78, threat) *
                        (2. * sm(-.34, .34, offset + bias) - 1.));
    pose.lookUp = attention * std::clamp(elevation, -.4f, .78f) * (1.f - pose.flinch);
    pose.gesture *= 1.f - attention;
    pose.sip *= 1.f - attention;
    pose.photo *= 1.f - attention;
    pose.nod *= 1.f - attention;
    return pose;
}

// A course in local metres. The existing map-specific samplers provide
// height and slope for any point inside the surveyed strip.
struct Track {
    float along, lane, dx, dy;
};
inline Track track(float leg, float radius, float distance) {
    float half = leg + float(pi) * radius;
    float sign = distance < half ? 1.f : -1.f;
    float part = distance < half ? distance : distance - half;
    if (part <= leg)
        return {sign > 0 ? part : leg - part, sign * radius, sign, 0.f};
    float a = (part - leg) / radius;
    float dx = sign * cosf(a), dy = -sign * sinf(a);
    return {(sign > 0 ? leg : 0.f) - radius * dy, radius * dx, dx, dy};
}

// A companion pair is one road user for following purposes. Reserve space
// for both, then unfold them into individual walkers after resolving queues.
struct Party {
    unsigned seed;
    bool pair;
    double origin, desired, rate;
    int destination;
    double station, actual;
    float yielding;
};

// Evaluate the leading party's intended stop on this same leg, even
// when it has already moved on. Re-evaluating the choice from present
// positions would change goals halfway through a trip or after a seek.
inline void plan(std::span<Party> groups, double elapsed, double speed, double length, double half) {
    for (size_t i = 0; i < groups.size(); ++i) {
        auto &g = groups[i];
        bool wrap = i + 1 == groups.size();
        const auto &next = groups[wrap ? 0 : i + 1];
        double station = elapsed * speed + g.origin;
        double headway = (next.origin + (wrap ? 2. * half : 0.) - g.origin) / speed;
        int reserved = -1;
        if (groups.size() > 1 && headway < 7.) {
            int64_t k = int64_t(std::floor(station / half)) - (wrap ? 2 : 0);
            unsigned key = tripKey(next.seed, k);
            if (headway < 2. + 4.9 * unit(key + 51))
                reserved = preference(key);
        }
        auto wish = itinerary(g.seed, station, length, half, speed, reserved);
        g.station = g.desired = station + wish.offset;
        g.actual = g.rate = wish.rate;
        g.destination = wish.destination;
        g.yielding = 0;
    }
}

// A differentiable minimum keeps followers behind a slowing leader. The
// backward sweep crosses the loop seam, and is independent of camera culling.
inline void follow(std::span<Party> groups, double lap, double gap) {
    const int n = int(groups.size());
    if (n < 2)
        return;
    for (int j = 2 * n - 2; j >= 0; --j) {
        int i = j % n;
        auto &p = groups[i];
        const auto &next = groups[(i + 1) % n];
        double limit = next.station + (i + 1 == n ? lap : 0.) - gap - .55 * (p.pair + next.pair);
        constexpr double blend = 1.1;
        double u = std::clamp(.5 + .5 * (p.desired - limit) / blend, 0., 1.);
        p.station = std::lerp(p.desired, limit, u) - blend * u * (1. - u);
        p.actual = std::lerp(p.rate, next.actual, u);
        p.yielding = float(u);
    }
}

// Vary each U-turn within the measured clearance at the end of the strip.
// Accumulated cutbacks telescope, so stride distance stays continuous even
// when seeking directly to a later lap or replaying backwards.
struct Turn {
    double inset, prior;
};
inline Turn turn(unsigned seed, int64_t leg, double room) {
    double prev = unit(tripKey(seed, leg - 1) + 32), next = unit(tripKey(seed, leg) + 32);
    return {.5 * room * (1. + next - prev), .5 * room * (double(leg) + prev)};
}

struct Walker {
    Track path;
    double walk, speed, rate;
    unsigned seed;
    int companion, destination;
    float yielding;
};

// Read all neighbours from the same unmodified local snapshot, including
// people outside the camera cone. A solo walker keeps to the outside of
// the surveyed lane when passing someone. A waiting pedestrian stays put.
inline float pass(Track &path, const Walker &self, std::span<const Walker> walkers, float radius) {
    if (self.companion || std::abs(path.dx) < .99999f || self.rate <= .02)
        return 0.f;
    float amount = 0.f, slope = 0.f;
    for (const auto &other : walkers) {
        const Track &q = other.path;
        if (path.dx * q.dx >= -.55f)
            continue;
        float d = path.along - q.along;
        if (std::abs(d) >= 4.f)
            continue;
        float clearance = std::abs(path.lane - q.lane);
        float weight = float((1. - sm(1.45, 2.7, clearance)) * sm(.55, 1., -path.dx * q.dx));
        float t = 1.f - d * d / 16.f;
        // A maximum switches its slope abruptly between two approaching
        // walkers. Combine their influences continuously, remaining at
        // least as far out as either request without exceeding the lane.
        float influence = t * t * weight;
        float gradient = -.25f * d * t * weight * (path.dx - q.dx * float(other.speed / self.speed));
        slope = (1.f - influence) * slope + (1.f - amount) * gradient;
        amount += (1.f - amount) * influence;
    }
    float ease = .86f * float(sm(.02, .85, self.rate));
    float outward = path.dx * radius - path.lane;
    path.lane += outward * amount * ease;
    path.dy = path.dy * (1.f - amount * ease) + outward * slope * ease;
    return amount * ease;
}

inline void circuit(F eye, double elapsed, float limit, float length, float radius, float room, int count,
                    unsigned first, unsigned step, double phase, double speed, bool covered, auto sample,
                    auto callback, float clearance = 5.f) {
    if (count <= 0)
        return;
    room = std::min(room, std::max(0.f, radius - .42f));
    const double half = length + pi * radius, lap = 2. * half;
    const double cut = room > 0 ? std::min({double(clearance), .18 * length, .29 * lap / count}) : 0.;
    // Current routes have at most 18 walkers. Use the stack in the
    // fixed-step collision loop, while accepting larger future courses.
    constexpr int localCount = 20;
    std::array<Party, localCount> parties;
    std::array<Walker, localCount> people;
    std::vector<Party> moreParties;
    std::vector<Walker> morePeople;
    if (count > localCount) {
        moreParties.resize(count);
        morePeople.resize(count);
    }
    std::span<Party> groups(count > localCount ? moreParties.data() : parties.data(), count);
    std::span<Walker> walkers(count > localCount ? morePeople.data() : people.data(), count);
    int groupCount = 0;
    for (int i = 0; i < count;) {
        const unsigned seed = first + i * step;
        bool pair = radius >= .75f && room >= .32f && i % 5 == 0 && i + 1 < count;
        // Leave realistic gaps, including occasional faster followers.
        double slot = i + (pair ? .5 : i % 5 == 3 && i + 1 < count ? .54 : 0.) + .24 * (unit(seed) - .5);
        double origin = lap * (phase + slot / count);
        auto &g = groups[groupCount++];
        g.seed = seed;
        g.pair = pair;
        g.origin = origin;
        i += pair ? 2 : 1;
    }
    groups = groups.first(groupCount);
    plan(groups, elapsed, speed, length, half);
    follow(groups, lap, 1.65 + cut);
    int index = 0;
    for (auto &g : groups) {
        for (int member = 0; member <= int(g.pair); ++member) {
            unsigned seed = g.seed + member * step;
            int companion = g.pair ? (member ? -1 : 1) : 0;
            double station = g.station + .55 * companion;
            auto k = int64_t(std::floor(station / half));
            double u = station - double(k) * half;
            auto a = turn(g.seed, k - 1, cut), b = turn(g.seed, k, cut);
            double f = std::clamp(u / length, 0., 1.);
            double reduction = (a.inset + b.inset) * sm(0., 1., f);
            float advance = float(1. - 6. * f * (1. - f) * (a.inset + b.inset) / length);
            double walk = station - g.origin - a.prior - b.prior - reduction;
            float leg = float(length - a.inset - b.inset);
            float start = float(k % 2 ? b.inset : a.inset);
            float local = float(u - reduction);
            Track path = track(leg, radius, local + (k % 2 ? leg + float(pi) * radius : 0.f));
            float shift = 0.f;
            if (g.pair && room >= .75f && u < length) {
                float x = std::clamp(std::min(path.along, leg - path.along) / 5.f, 0.f, 1.f);
                shift = -.34f * companion * x * x * (3.f - 2.f * x);
                advance *= 1.f - .34f * companion * (path.along < .5f * leg ? 1.f : -1.f) * path.dx * 1.2f *
                                     x * (1.f - x);
                path.along += shift * path.dx;
            }
            if (u < length) {
                float edge = std::min(path.along, leg - path.along);
                float x = std::clamp(edge / 5.f, 0.f, 1.f);
                float fade = x * x * (3.f - 2.f * x);
                float slope = (path.along < .5f * leg ? 1.f : -1.f) * 1.2f * x * (1.f - x);
                float angle = float(std::fmod(walk * .24, 2. * pi)) + 6.28f * float(unit(g.seed + 21));
                float width = std::min({.51f, .38f * radius, room});
                float depth = g.pair ? (companion > 0 ? room : .025f) : width * (.55f + .45f * sinf(angle));
                float drift = g.pair ? 0.f : width * .45f * .24f * cosf(angle);
                path.lane -= path.dx * fade * depth;
                path.dy = -slope * depth - path.dx * fade * drift;
            }
            path.along += start;
            walkers[index++] = {path,          walk + shift, speed * g.actual * advance,
                                g.actual,      seed,         companion,
                                g.destination, g.yielding};
        }
    }
    for (const auto &w : walkers) {
        Track path = w.path;
        float passing = pass(path, w, walkers, radius);
        auto p = sample(path);
        F delta = p.point - eye;
        if (glm::dot(delta, delta) > limit * limit)
            continue;
        p.speed = w.speed * std::hypot(path.dx, path.dy);
        p.manner = manner(w.seed, elapsed, w.rate, w.companion);
        if (w.companion) {
            bool second = w.companion < 0;
            auto turn = exchange(second ? w.seed - step : w.seed, elapsed, second);
            auto &m = p.manner;
            m.gesture = .88f * turn.gesture;
            m.gaze = std::lerp(m.gaze, .63f * w.companion, .76f * turn.attention);
            m.nod = turn.nod;
        }
        p.manner.swing *= 1.f - .36f * passing;
        p.destination = w.destination;
        p.yielding = w.yielding;
        p.passing = passing;
        callback(p, w.walk, w.seed, covered);
    }
}
} // namespace ik::paris_walk
