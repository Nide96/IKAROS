#pragma once
#include "actor_probe.hpp"
#include "city_walks_paths.hpp"
#include "furniture_layout.hpp"

namespace ik::city_walks {
using paris_walk::Aircraft;
using paris_walk::Place;
using paris_walk::Track;

enum class Role { Runner, Courier, Shopper, Guide, Tourist, Camera, Owner, Rest, Youth, Customer };

// Bench anchors, © OpenStreetMap contributors (ODbL 1.0), see
// furniture_data.inc. Match by location, independent of the tile order.
// Each anchor is assigned to one route to keep parallel partitions disjoint.
struct RestSpot {
    unsigned route;
    F center;
    float grade = 0.f;
};
inline constexpr RestSpot stops[]{
    {0, {3972.93262f, 9.10847f, -590.37677f}, -.001f},
    {0, {3992.18945f, 9.13302f, -588.17804f}},
    {1, {4012.46094f, 9.13511f, -640.35229f}},
    {2, {4146.78174f, 9.20178f, -595.98132f}},
    {10, {18.42750f, 2.40000f, -115.76916f}},
    {15, {383.29199f, 15.03482f, -800.71454f}, .00496f},
    {15, {387.35550f, 15.05278f, -799.02899f}, .00451f},
};
inline constexpr float seatedRange = 102.f;
inline bool nearby(const RestSpot &s, ActorRange part, F eye, float radius) {
    if (s.route < part.first || s.route >= part.end)
        return false;
    F d = eye - s.center;
    return glm::dot(d, d) <= sq(radius + .14f);
}

inline float range(int quality) {
    return quality == 2 ? 136.f : quality ? 97.f : 61.f;
}
inline ActorRange bounds(bool paris, ActorRange subset = {}) {
    return {std::max(subset.first, paris ? 0u : parisCount),
            std::min(subset.end, paris ? parisCount : unsigned(std::size(courses)))};
}
inline bool nearby(const Course &c, F eye, float radius) {
    // All cuts lie within four vertical metres of the first one.
    if (std::abs(eye.y - .001f * levels[c.first].height[3]) > radius + 4.f)
        return false;
    F2 delta = F2(eye.x, eye.z) - c.start;
    delta -= c.axis * clamp(glm::dot(delta, c.axis), 0.f, c.length);
    return glm::dot(delta, delta) <= sq(radius + c.width);
}
inline bool near(bool paris, F eye, int quality) {
    auto part = bounds(paris);
    for (unsigned i = part.first; i < part.end; ++i)
        if (nearby(courses[i], eye, range(quality)))
            return true;
    for (const auto &s : stops)
        if (nearby(s, part, eye, std::min(range(quality), seatedRange)))
            return true;
    return false;
}

// Bilinear lookup in the surveyed profile. Used by the person and the dog
// independently so the outside track can follow a different cross slope.
inline Place ground(const Course &c, Track p, const Level *profile = levels) {
    float station = 100.f * p.along;
    const auto *start = profile + c.first;
    const auto *b = std::lower_bound(start + 1, start + c.count - 1, station,
                                     [](const Level &row, float t) { return row.station < t; });
    const auto *a = b - 1;
    float ds = b->station - a->station;
    float f = clamp((station - a->station) / ds, 0.f, 1.f);
    float lane = clamp(3.f + 3.f * p.lane / c.width, 0.f, 6.f);
    int j = std::min(5, int(lane));
    float g = lane - j;
    auto height = [&](const Level *l) { return std::lerp(float(l->height[j]), float(l->height[j + 1]), g); };
    float h0 = height(a), h1 = height(b);
    float vertical = std::lerp(h0, h1, f) * .001f;
    float slope = .1f * (h1 - h0) / ds;
    float cross =
        .003f / c.width *
        std::lerp(float(a->height[j + 1] - a->height[j]), float(b->height[j + 1] - b->height[j]), f);
    F2 side(-c.axis.y, c.axis.x);
    F2 rise = c.axis * slope + side * cross;
    F2 at = c.start + c.axis * p.along + side * p.lane;
    F2 facing = glm::normalize(c.axis * p.dx + side * p.dy);
    return {{at.x, vertical, at.y}, {facing.x, 0, facing.y}, {rise.x, 0, rise.y}};
}

struct Trip {
    Track path;
    double angle; // Unwrapped, including the turns on all previous laps.
    bool turning;
};
inline double half(const Course &c) {
    return c.length + pi * c.radius;
}
inline Trip locate(const Course &c, double distance) {
    const double leg = half(c);
    double k = std::floor(distance / leg), s = distance - k * leg;
    const bool turn = s > c.length;
    const double a = turn ? (s - c.length) / c.radius : 0.;
    float sign = int64_t(k) % 2 == 0 ? 1.f : -1.f;
    float dx = sign * float(cos(a)), dy = -sign * float(sin(a));
    float along = turn       ? (sign > 0 ? c.length : 0.f) - c.radius * dy
                  : sign > 0 ? float(s)
                             : c.length - float(s);
    return {{along, c.radius * dx, dx, dy}, k * pi + a, turn};
}

// A shower in the changing forecast alters gestures and clothing only.
// A preset can choose a smaller roster, keeping each remaining party on
// its original clock. Graphics quality never selects who is present.
inline unsigned parties(const Course &c, int weather, int light, bool variable) {
    bool blue = light == 2, sun = light == 1;
    float share = 1.f;
    if (c.kind == Kind::Runners)
        share = sun ? .82f : 1.f;
    else if (c.kind == Kind::Visitors)
        share = blue ? .47f : sun ? 1.f : .76f;
    else if (c.kind == Kind::Market)
        share = blue ? .68f : 1.f;
    else
        share = blue ? .84f : 1.f;
    if (weather && !variable && !c.covered) {
        float rain = c.kind == Kind::Market ? .82f : c.kind == Kind::Dogs ? .64f : .52f;
        share *= weather == 2 ? .72f * rain : rain;
    }
    return std::max(1u, unsigned(std::round(c.parties * share)));
}

struct Person {
    Place place;
    unsigned seed;
    Role role;
    double walk, distance;
    bool covered;
    unsigned order = 0;
    // Younger companions take more steps over the same ground. Their
    // walking distance is normalised once, before the two pose consumers.
    float stature = 1.f;
    bool carriesBag = false;
    float bodyTurn = 0.f; // Angle from the direction of travel while coming to a stop.
    float phase() const { return paris_walk::phaseFor(walk, seed); }
    F hip() const { return paris_walk::hipAt(phase(), place.manner); }
    F side() const { return glm::cross(place.forward, F(up)); }
    F slope() const {
        return {glm::dot(place.gradient, side()), 0.f, glm::dot(place.gradient, place.forward)};
    }
    float scale() const { return place.manner.seated ? 1.f : stature * paris_walk::scaleFor(seed); }
    F world(F p) const { return place.point + scale() * (p.x * side() + p.y * F(up) + p.z * place.forward); }
    F camera() const {
        return glm::mix(hip() + F(0, .282f, .236f),
                        paris_walk::headAt(hip(), place.manner) + F(0, -.031f, .208f), place.manner.photo);
    }
    F pack() const { return hip() + F(0, .303f, -.245f); }
    F shoppingBag() const {
        auto arm =
            paris_walk::limbs(1, hip(), phase(), paris_walk::strideFor(seed), slope(), false, place.manner);
        return arm.hand + F(.052f, -.284f, -.028f);
    }
    bool stowUmbrella() const {
        return covered || carriesBag || role == Role::Runner || role == Role::Owner || role == Role::Camera ||
               role == Role::Courier || role == Role::Rest || role == Role::Customer || role == Role::Youth;
    }
};

// Distances and derivatives with respect to the unmodified walking clock.
// Integrate a short braking ramp, a stop and the same ramp on departure.
// Even a seek into the stop has exactly zero speed and a fixed foot phase.
struct Offset {
    double value, slope;
};
inline Offset wait(double x, double delay) {
    constexpr double ramp = .78;
    if (x <= 0.)
        return {0., 0.};
    if (x >= delay + ramp)
        return {delay, 0.};
    if (x < ramp)
        return {.5 * x * x / ramp, x / ramp};
    if (x <= delay)
        return {x - .5 * ramp, 1.};
    const double end = delay + ramp - x;
    return {delay - .5 * end * end / ramp, end / ramp};
}
inline Offset ease(double a, double b, double x) {
    const double u = sat((x - a) / (b - a));
    return {u * u * (3. - 2. * u), 6. * u * (1. - u) / (b - a)};
}

// The last visitor pauses independently before the meeting point. Take the
// same itinerary on a delayed clock so the guide stops first. Both visitors
// reach their original places at rest. Recover the lag over the next steps.
inline paris_walk::Pace rejoin(const Course &c, unsigned key, double station, double speed, double delta) {
    const Offset stop = wait(delta + 8.5, 1.67 + .20 * unit(key + 35));
    const Offset resume = ease(0., 9., delta);
    const double lag = stop.value * (1. - resume.value);
    const double rate = 1. - stop.slope * (1. - resume.value) + stop.value * resume.slope;
    auto pace = paris_walk::itinerary(key, station - lag, c.length, half(c), speed);
    pace.offset -= lag;
    pace.rate *= rate;
    return pace;
}

// On Murray Street plan a delivery around the first party, retained in
// every forecast. The courier starts 12 m behind its nominal position,
// gains 16 m, then checks the address while the party goes past again.
// Both ends match the normal clock, including across turns and lap changes.
struct Delivery {
    double station;
    int goal;
    double delta;
    paris_walk::Pace pace() const {
        const Offset pass = ease(-36., 2., delta);
        const Offset check = wait(delta - 4., 16.);
        return {-12. + 16. * pass.value - check.value, 1. + 16. * pass.slope - check.slope, goal};
    }
    Offset lane(double walk) const {
        const double x = walk - station + delta;
        const Offset enter = ease(-45., -31., x);
        const Offset leave = ease(13., 27., x);
        return {enter.value - leave.value, enter.slope - leave.slope};
    }
};

// One plan per party. On the straight the followers fan out and look
// towards the guide. At a turn they fall into single file first, so the
// inside traveller never cuts through the opposite flow.
inline void visit(bool paris, F eye, double seconds, float limit, int weather, int light, bool variable,
                  const Aircraft &drone, auto callback, ActorRange subset = {}) {
    const auto part = bounds(paris, subset);
    for (unsigned i = part.first; i < part.end; ++i) {
        const Course &c = courses[i];
        if (!nearby(c, eye, limit))
            continue;
        const double leg = half(c);
        const unsigned n = parties(c, weather, light, variable);
        const bool group = c.kind == Kind::Visitors;
        const bool run = c.kind == Kind::Runners;
        double speed = run ? 2.64 + .49 * unit(901 + i) : group ? 1.08 : c.kind == Kind::Market ? 1.48 : 1.23;
        const unsigned extras = group ? c.couriers : 0;
        Delivery delivery{};
        for (unsigned j = 0; j < n + extras; ++j) {
            bool separate = j >= n;
            const bool passing = j == n && c.passingLane > 0.f;
            unsigned id = separate ? c.parties + j - n : j;
            unsigned key = 208591u + i * 11357u + id * 347u;
            double offset = 2. * leg * (j + .28 + .21 * unit(key + 5)) / c.parties;
            if (separate)
                offset = 2. * leg * ((j - n) + .445 + .02 * unit(key + 5)) / extras;
            double station = seconds * speed + offset;
            double beat = seconds * .71 + 6.28 * unit(key);
            if (run)
                station += .31 * sin(beat);
            // On a long shopping street a courier checks the next address
            // at least once on each side before heading back.
            if (passing)
                station = delivery.station;
            paris_walk::StopWindow stop;
            auto plan = run ? paris_walk::Pace{0., 1. + .2201 * cos(beat) / speed, -1}
                        : passing
                            ? delivery.pace()
                            : paris_walk::itinerary(key, station, c.length, leg, speed, -1, !separate, &stop);
            if (!j && c.passingLane > 0.f) {
                // A through party is passed near the central address.
                const double middle = station - std::floor(station / leg) * leg - .5 * c.length;
                delivery = stop.hold ? Delivery{station, plan.destination, stop.progress}
                                     : Delivery{station, 1, middle};
            }
            unsigned count = group && !separate ? 3 + (j + i) % 2 : 1;
            for (unsigned k = 0; k < count; ++k) {
                const bool late =
                    count > 1 && k == count - 1 && stop.hold && stop.progress > -8.5 && stop.progress < 9.;
                const auto clock = late ? rejoin(c, key, station, speed, stop.progress) : plan;
                unsigned seed = key + k * 53u;
                Role role = separate               ? Role::Courier
                            : run                  ? Role::Runner
                            : c.kind == Kind::Dogs ? Role::Owner
                            : group                ? (k == 0   ? Role::Guide
                                                      : k == 1 ? Role::Camera
                                                               : Role::Tourist)
                            : j < c.couriers       ? Role::Courier
                                                   : Role::Shopper;
                // The courier carries the delivery box instead of a second
                // backpack. Runners always have both arms free.
                if (role == Role::Courier || run)
                    while (unit(seed + 6) < .39)
                        ++seed;
                double walk = station + clock.offset - 1.22 * k;
                Track path = locate(c, walk).path;
                float side = k ? (k % 2 ? 1.f : -1.f) : 0.f;
                double lateral = k ? .355 * side : .052 * sin(.17 * walk + unit(key) * 6.28);
                double s = std::min(path.along, c.length - path.along);
                double u = sat(s / 3.);
                double width = sm(0., 1., u);
                double dw = width * (k ? 0. : .052 * .17 * cos(.17 * walk + unit(key) * 6.28)) +
                            lateral * 2. * u * (1. - u) * (path.along < .5f * c.length ? path.dx : -path.dx);
                lateral *= width;
                const Offset lane = passing ? delivery.lane(walk) : Offset{};
                if (lane.value > 0.) {
                    const double shift = c.passingLane - c.radius;
                    dw = dw * (1. - lane.value) + (shift - lateral) * lane.slope;
                    lateral = std::lerp(lateral, shift, lane.value);
                }
                path.lane += float(lateral) * path.dx;
                path.dy += float(dw) * path.dx;
                Place p = ground(c, path);
                F delta = p.point - eye;
                if (glm::dot(delta, delta) > limit * limit)
                    continue;
                p.speed = speed * clock.rate * std::sqrt(1. + dw * dw);
                p.destination = clock.destination;
                p.passing = float(lane.value);
                p.manner = paris_walk::manner(seed, seconds, clock.rate, k ? -int(side) : 0);
                auto &m = p.manner;
                float rest = 1.f - m.moving;
                m.running = run;
                m.leash = role == Role::Owner;
                if (run) {
                    m.swing = .86f + .18f * float(unit(key + 20));
                    m.phone = false;
                    m.gaze *= .57f;
                    m.lookUp -= .063f;
                } else if (role == Role::Courier) {
                    m.phone = true;
                    m.gesture = rest;
                    m.gestureSide = -1;
                    m.swing *= .71f;
                } else if (m.leash) {
                    m.phone = false;
                    m.gestureSide = -1;
                    m.gaze = .34f * m.gaze + .62f * rest;
                    m.lookUp -= .41f * rest;
                } else if (group) {
                    m.phone = false;
                    m.lookUp += .19f * rest;
                    if (k == 0) {
                        m.gesture = std::max(m.gesture, rest * (.78f + .22f * m.emphasis));
                        m.gaze *= 1.34f;
                        if (std::abs(stop.progress) < stop.hold) {
                            // Turn towards the last visitor only during
                            // the flat part of the guide's scheduled stop.
                            const float attention = float(sm(0., .94, stop.hold - std::abs(stop.progress)));
                            const int flank = (count - 1) % 2 ? 1 : -1;
                            const float angle = 1.58f * flank * attention;
                            p.forward = cosf(angle) * p.forward + sinf(angle) * glm::cross(p.forward, F(up));
                            m.gaze = std::lerp(m.gaze, .94f * flank, attention);
                        }
                    } else if (role == Role::Camera) {
                        m.photo = rest * float(sm(-.78, .35, sin(seconds * 1.22 + unit(seed) * 6.28)));
                        m.gesture *= 1.f - m.photo;
                        m.lookUp *= 1.f - m.photo;
                        m.gaze *= 1.f - m.photo;
                    }
                }
                if (weather && !c.covered)
                    m.lookUp -= weather == 2 ? .057f : .098f;
                m = paris_walk::react(p, drone, seed, c.covered);
                callback(
                    c, Person{p, seed, role, run ? walk / paris_walk::runStride : walk, walk, c.covered, id});
            }
        }
    }
    // Look up the actual item only when a selected seat is in range.
    // Missing or replaced furniture cannot leave somebody in midair.
    for (unsigned j = 0; j < std::size(stops); ++j) {
        const auto &s = stops[j];
        if (!nearby(s, part, eye, limit))
            continue;
        const Course &c = courses[s.route];
        if ((!variable && weather && !c.covered) || (light == 2 && j % 2))
            continue;
        furniture::visit(paris, s.center, .095f, [&](const furniture::Item &seat) {
            if (!seat.bench())
                return;
            Place p{seat.at(0, 0, .036f), seat.axis, s.grade * seat.axis};
            F delta = p.point - eye;
            if (glm::dot(delta, delta) > limit * limit)
                return;
            const unsigned seed = 947331u + j * 157u;
            auto &m = p.manner;
            m.seated = m.bench = true;
            m.moving = 0.f;
            paris_walk::inflect(m, seed, seconds);
            double phase = seconds * (.41 + .18 * unit(seed + 13)) + 6.28 * unit(seed + 7);
            m.sip = float(sm(.69, .98, sin(phase)));
            m.gaze = (1.f - m.sip) * float(.69 * sin(1.31 * phase) + .21 * cos(2.4 * phase));
            m.lookUp = -.16f * m.sip + .08f * m.breath - (weather && !c.covered ? .14f : 0.f);
            m.gesture = (1.f - m.sip) * float(.45 * sm(.69, .97, cos(1.73 * phase)));
            m = paris_walk::react(p, drone, seed, c.covered);
            callback(c, Person{p, seed, Role::Rest, 0., 0., c.covered});
        });
    }
}

struct Dog {
    Place place;
    float size, wag, sniff, stride;
    F collar, tail, muzzle;
    F socket[4], knee[4], paws[4];
    F lead[4];
    F side() const { return glm::cross(place.forward, F(up)); }
    F world(F local) const {
        F xz = side() * local.x + place.forward * local.z;
        return place.point + size * (xz + F(up) * (local.y + glm::dot(place.gradient, xz)));
    }
};

// The outside path is longer than the owner's during a turn. Add the arc
// travelled at the extra radius before computing the diagonal trot phase.
inline Dog dog(const Course &c, const Person &owner) {
    Dog d{};
    constexpr float extra = .72f;
    double s = owner.distance + .54 + .15 * sin(.41 * owner.distance);
    auto step = locate(c, s);
    auto p = step.path;
    p.along -= extra * p.dy;
    p.lane += extra * p.dx;
    d.place = ground(c, p);
    d.place.speed = owner.place.speed * (1. + .0615 * cos(.41 * owner.distance)) *
                    (step.turning ? 1. + extra / c.radius : 1.);
    d.size = .83f + .23f * float(unit(owner.seed + 8));
    double time = owner.place.manner.seconds;
    double rhythm = time * (4.5 + 2.2 * unit(owner.seed + 23)) + unit(owner.seed + 33) * 6.28;
    d.wag = float(sin(rhythm));
    float rest = 1.f - owner.place.manner.moving;
    d.sniff = rest * float(sm(-.8, .25, cos(.29 * rhythm)));
    d.collar = F(.012f * d.wag, .485f - d.sniff * .179f, .254f);
    d.muzzle = d.collar + F(.028f * d.wag, .063f - .27f * d.sniff, .227f);
    d.tail = F(.142f * d.wag, .540f + .042f * float(sin(.68 * rhythm)), -.492f);
    double turns = (s + extra * step.angle) / (.811 * d.size);
    d.stride = float(turns - std::floor(turns));
    for (int i = 0; i < 4; ++i) {
        float fore = i >= 2 ? 1.f : -1.f, sign = i % 2 ? 1.f : -1.f;
        float phase = d.stride + .5f * float((i / 2) ^ (i % 2));
        phase -= floorf(phase);
        float swing = clamp((phase - .57f) / .43f, 0.f, 1.f);
        float lift = sinf(float(pi) * swing);
        float advance = .811f * (.285f - phase + swing * swing * (3.f - 2.f * swing));
        d.socket[i] = F(.086f * sign, .382f, .184f * fore);
        d.paws[i] = F(.095f * sign, .033f + (1.f - rest) * .095f * lift * lift,
                      .20f * fore + std::lerp(.037f * sign, advance, 1.f - rest));
        d.knee[i] = .5f * (d.socket[i] + d.paws[i]) + F(0, .022f, -fore * (.053f + .037f * lift));
    }
    auto hand = paris_walk::limbs(1, owner.hip(), owner.phase(), paris_walk::strideFor(owner.seed),
                                  owner.slope(), false, owner.place.manner)
                    .hand;
    d.lead[0] = owner.world(hand);
    d.lead[3] = d.world(d.collar);
    for (int i : {1, 2})
        d.lead[i] = glm::mix(d.lead[0], d.lead[3], i / 3.f) - F(up) * (.109f + .047f * rest);
    return d;
}

inline bool touchesDog(ActorProbe &body, const Dog &dog) {
    auto hit = [&](F a, F b, double radius) {
        return body.capsule(V(dog.world(a)), V(dog.world(b)), radius * dog.size);
    };
    if (hit({0, .39f, -.21f}, {0, .398f, .166f}, .146) || hit(dog.collar, dog.muzzle, .088) ||
        hit({0, .41f, -.224f}, dog.tail, .036))
        return true;
    for (int i = 0; i < 4; ++i)
        if (hit(dog.socket[i], dog.knee[i], .046) || hit(dog.knee[i], dog.paws[i], .036))
            return true;
    for (int i = 1; i < 4; ++i)
        if (body.capsule(V(dog.lead[i - 1]), V(dog.lead[i]), .008))
            return true;
    return false;
}
inline V velocity(const Place &p) {
    V v = p.speed * V(p.forward);
    v.y = glm::dot(v, V(p.gradient));
    return v;
}
inline V velocity(const Person &p) {
    if (p.bodyTurn == 0.f)
        return velocity(p.place);
    // A turn towards a window or a monument does not add lateral speed.
    V v = p.place.speed * V(cosf(p.bodyTurn) * p.place.forward - sinf(p.bodyTurn) * p.side());
    v.y = glm::dot(v, V(p.place.gradient));
    return v;
}

inline ActorHit personContact(V point, V radius, const Person &p, int weather, auto touchesWalker) {
    glm::dmat3 basis(V(p.side()), up, V(p.place.forward));
    double size = p.scale();
    ActorProbe body{glm::transpose(basis) * (point - V(p.place.point)) / size, radius / size};
    if (touchesWalker(body, p.place, p.walk, p.seed, weather, p.stowUmbrella()) ||
        (p.carriesBag && body.box(V(p.shoppingBag()), V(.066, .13, .123))) ||
        (p.role == Role::Courier && body.box(V(p.pack()), V(.204, .226, .139))) ||
        (p.role == Role::Camera && body.box(V(p.camera()), V(.084, .056, .075))))
        return {"Impact avec un passant", basis * body.normal, velocity(p)};
    return {};
}

inline ActorHit contact(V point, V radius, double seconds, bool paris, int weather, int light, bool variable,
                        const Aircraft &drone, auto touchesWalker) {
    ActorHit result;
    float reach = float(3.35 + std::max({radius.x, radius.y, radius.z}));
    visit(paris, F(point), seconds, reach, weather, light, variable, drone,
          [&](const Course &c, const Person &p) {
              if (result.cause)
                  return;
              result = personContact(point, radius, p, weather, touchesWalker);
              if (!result.cause && p.role == Role::Owner) {
                  ActorProbe test{point, radius};
                  auto d = dog(c, p);
                  if (touchesDog(test, d))
                      result = {"Impact avec un chien", test.normal, velocity(d.place)};
              }
          });
    return result;
}
} // namespace ik::city_walks
