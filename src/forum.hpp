#pragma once
#include "city_walks.hpp"
#include "terrace.hpp"

// The lower gallery and ground-level pavilions share a simulation clock
// between the drawing and collision workers, including replay seeks.
namespace ik::forum {
using city_walks::Person;
using city_walks::Role;
using paris_walk::Place;
using paris_walk::Track;

inline constexpr unsigned shops = 7, passers = 8;
inline constexpr float patioFront = 63.f;
inline constexpr F into{.94215286f, 0, .33518351f}, across{-.33518351f, 0, .94215286f};
inline constexpr F origin{4146.f, 1.12f, -545.5f};
inline constexpr F at(float u, float v) {
    return origin + u * into + v * across;
}
inline constexpr float centre(unsigned i) {
    return -12.7f + (i + .5f) * (37.4f / shops);
}

// Local doorway and axis pointing into each shop. Generated together with
// the shop mesh so that a diagonal aisle does not drift from its displays.
struct Door {
    float u, v, du, dv, depth;
    constexpr F inward() const { return du * into + dv * across; }
    constexpr F right() const { return -dv * into + du * across; }
};
inline constexpr Door doors[]{
#include "forum_doors.inc"
};
inline constexpr unsigned firstDeck = shops + passers;
inline constexpr unsigned firstGuest = firstDeck + std::size(doors);

// Only the third table on each terrace has two saucers for animated cups.
// The other tables have their own fixed place settings in the static mesh.
inline constexpr float gardenSlope = -.01f / 102.f;
inline constexpr F table(float v) {
    auto p = at(-2.65f, v);
    p.y = 9.20f - 4.65f * gardenSlope;
    return p;
}
inline constexpr cafe::Table tables[]{{table(-43.2f), into, 2272741u, false, gardenSlope},
                                      {table(53.7f), into, 2273333u, false, gardenSlope}};

inline bool nearPatio(F eye, float r) {
    F d = eye - at(patioFront - .5f, 6.f);
    return std::abs(d.y) <= r && glm::dot(d, d) <= sq(r + 18.f);
}
inline bool nearDeck(F eye, float r) {
    F d = eye - (at(40.f, 6.f) + F(0, 8, 0));
    return std::abs(d.y) <= r + .6f && glm::dot(d, d) <= sq(r + 74.f);
}
inline bool near(bool paris, F eye, float r) {
    return paris && (nearPatio(eye, r) || nearDeck(eye, r));
}

// Preserve the velocity used for contact when a shopper turns towards a shelf.
inline void turn(Person &p, float angle) {
    p.bodyTurn = angle;
    p.place.forward = cosf(angle) * p.place.forward + sinf(angle) * p.side();
}

inline Person customer(unsigned i, double seconds) {
    const bool deck = i >= firstDeck;
    const Door door = deck ? doors[i - firstDeck] : Door{patioFront, centre(i), 1, 0, 3.55f};
    const unsigned seed = 2256017u + i * 241u;
    const float side = i % 2 ? -1.f : 1.f;
    // Leave room between the tops of the hairpins and the tills. Alternate
    // left and right displays. The two lanes meet in a continuous half-turn.
    constexpr float radius = .43f;
    const float start = deck ? -1.18f : -.93f;
    const float leg = deck ? door.depth - 1.94f - start : 2.91f;
    const double lap = 2. * (leg + pi * radius);
    const double pace = .77 + .26 * unit(seed + 11);
    const double browse = 3.5 + 3.2 * unit(seed + 12), pay = 2.6 + 1.6 * unit(seed + 13);
    const double period = lap / pace + browse + pay;
    const double clock = seconds + period * std::fmod(.11 + i * .38197, 1.);
    const double laps = std::floor(clock / period), t = clock - laps * period;
    // In the longer aisles a shopper may stop at the opposite display
    // on the way out. Split the browsing time so a seek needs no history.
    const unsigned key = seed + unsigned(int64_t(laps)) * 101u;
    const double second = deck && unit(key + 16) < .57 ? .44 * browse : 0.;
    const double display = deck ? 1.3 + .94 * unit(key + 17) - start : 1.71 + .26 * unit(seed + 14);
    // wait() integrates two 0.78 s ramps. Centre the end of the braking
    // distance on the merchandise and the checkout, respectively.
    auto shelf = city_walks::wait(t - display / pace + .39, browse - second);
    auto till = city_walks::wait(t - leg / pace - (browse - second) + .39, pay);
    city_walks::Offset other{};
    if (second > 0) {
        double back = 2 * leg + pi * radius - display;
        other = city_walks::wait(t - back / pace - (browse - second) - pay + .39, second);
    }
    const double distance = (t - shelf.value - till.value - other.value) * pace;
    const double walk = distance + laps * lap;
    auto q = paris_walk::track(leg, radius, float(distance));
    const double rate = 1. - shelf.slope - till.slope - other.slope;
    const float u = door.u + door.du * (start + q.along) - door.dv * side * q.lane;
    const float v = door.v + door.dv * (start + q.along) + door.du * side * q.lane;
    Place p{at(u, v),
            q.dx * door.inward() + side * q.dy * door.right(),
            {},
            pace * rate,
            paris_walk::manner(seed, seconds, rate)};
    if (deck) {
        // Same longitudinal survey cuts as Garden.height in paris_mandela.py.
        const float slope = u <= 62.f ? -.0015f : -.56f / 55.f;
        p.point.y = 9.11f + slope * (u - 62.f);
        p.gradient = slope * into;
    }
    // Keep purchases in hand between shops, including both ends of a lap.
    Person person{p, seed, Role::Shopper, walk, walk, true, i, 1.f, i % 3 != 1};
    auto &m = person.place.manner;
    float look = float(shelf.slope + other.slope), checkout = float(till.slope);
    look = look * look * (3.f - 2.f * look);
    turn(person, side * 1.24f * look);
    m.gaze = std::lerp(m.gaze, side * (.26f + .16f * m.breath), look) * (1.f - checkout);
    m.lookUp += (.16f * m.weight - .08f) * look - .27f * checkout;
    m.phone = checkout > 0 && i % 3 != 2;
    m.gestureSide = -1;
    m.gesture = look * (.45f + .23f * m.emphasis) + checkout * (m.phone ? 1.f : .78f);
    return person;
}

// Follow the inner edge of the two arcades rather than the old OSM axes through
// the shops. The existing short shopping loops occupy the outer western lanes.
// Two tangent bends carry the flow around the patio to the Lescot paving.
// Parameterise by metres along the centreline so turns do not stretch the gait.
namespace arcade {
inline constexpr float radius = 13.f, angle = .56f, bend = radius * angle;
inline constexpr float west = -6.5f, firstTurn = 41.f, first = firstTurn - west;
inline constexpr float wing = 32.15f, lescot = 8.6f;
inline constexpr float sine = .53118620f, cosine = .84725511f; // sin/cos(angle)
inline constexpr float link = (wing - lescot - 2.f * radius * (1.f - cosine)) / sine;
inline constexpr float east = firstTurn + 2.f * radius * sine + link * cosine;
inline constexpr float length = first + 2.f * bend + link + 112.f - east;
inline constexpr float lane = .48f;
inline constexpr unsigned people = 12, firstVisitor = firstGuest + 2 * std::size(tables);

inline Place sample(Track q, float side) {
    float t = q.along - first;
    float u, v, c = 1.f, s = 0.f;
    if (t <= 0.f) {
        u = west + q.along;
        v = wing;
    } else if (t < bend) {
        c = cosf(t / radius);
        s = sinf(t / radius);
        u = firstTurn + radius * s;
        v = wing - radius * (1.f - c);
    } else if (t <= bend + link) {
        c = cosine;
        s = sine;
        u = firstTurn + radius * s + (t - bend) * c;
        v = wing - radius * (1.f - c) - (t - bend) * s;
    } else if (t < 2.f * bend + link) {
        float a = (2.f * bend + link - t) / radius;
        c = cosf(a);
        s = sinf(a);
        u = east - radius * s;
        v = lescot + radius * (1.f - c);
    } else {
        u = east + t - (2.f * bend + link);
        v = lescot;
    }
    u += side * s * q.lane;
    F p = at(u, 6.f + side * v + c * q.lane);
    const float grade = u < 2 ? gardenSlope : u < 62 ? -.0015f : -.56f / 55.f;
    p.y = u < 2 ? 9.2f + grade * (u - 2.f) : 9.11f + grade * (u - 62.f);
    F forward = (c * q.dx + side * s * q.dy) * into + (c * q.dy - side * s * q.dx) * across;
    return {p, glm::normalize(forward), grade * into};
}

inline void visit(F eye, double seconds, float r, auto emit) {
    const float u = glm::dot(eye - origin, into);
    if (u < west - lane - r || u > 112.f + lane + r || std::abs(eye.y - 9.f) > r + .5f)
        return;
    // The diagonal chord deviates from the two fillets by less than 2 m.
    // Cull before constructing the parties, especially at the 480 Hz contact radius.
    float v = glm::dot(eye - origin, across) - 6.f;
    float chord = std::lerp(wing, lescot, std::clamp((u - firstTurn) / (east - firstTurn), 0.f, 1.f));
    for (float side : {-1.f, 1.f}) {
        if (std::abs(v - side * chord) > 1.2f * r + 3.f)
            continue;
        const unsigned base = side < 0 ? 2311987u : 2313983u;
        paris_walk::circuit(
            eye, seconds, r, length, lane, .05f, people, base, 83u, unit(base), side < 0 ? 1.24 : 1.13, true,
            [side](Track q) { return sample(q, side); },
            [&](const Place &place, double walk, unsigned seed, bool covered) {
                unsigned i = (seed - base) / 83u + (side < 0 ? 0u : people);
                Person p{place, seed, Role::Tourist, walk, walk, covered, firstVisitor + i};
                auto &m = p.place.manner;
                if (!m.phone) {
                    const bool window = glm::dot(place.forward, into) * side > 0;
                    const float rest = (1.f - m.moving) * (1.f - place.yielding);
                    turn(p, .68f * rest * rest);
                    m.gaze = std::lerp(m.gaze, .83f + .12f * m.breath, rest);
                    m.lookUp = std::lerp(m.lookUp, window ? .12f : -.39f, rest);
                    if (window && (seed & 1u))
                        m.gesture = std::lerp(m.gesture, .57f + .2f * m.emphasis, rest);
                }
                emit(p);
            },
            1.4f); // Vary the turns without skipping the entrances at either end.
    }
}
} // namespace arcade

inline void visit(bool paris, F eye, double seconds, float r, const paris_walk::Aircraft &drone,
                  auto callback) {
    if (!paris)
        return;
    auto emit = [&](Person p) {
        auto &m = p.place.manner;
        m = paris_walk::react(p.place, drone, p.seed, p.covered, p.scale());
        if (p.carriesBag) {
            m.gestureSide = -1;
            m.shield = -std::abs(m.shield);
            m.swing *= .54f;
        }
        callback(p);
    };
    if (nearPatio(eye, r)) {
        float along = glm::dot(eye - origin, across);
        for (unsigned i = 0; i < shops; ++i) {
            if (std::abs(along - centre(i)) > r + .44f)
                continue;
            Person p = customer(i, seconds);
            F d = p.place.point - eye;
            if (glm::dot(d, d) <= r * r)
                emit(p);
        }
        // A separate flow crosses in front of the shop entrances. Its innermost
        // lane is outside the hairpins and the old lower-patio promenade.
        constexpr unsigned first = 2259551u, step = 227u;
        paris_walk::circuit(
            eye, seconds, r, 30.f, .56f, .12f, passers, first, step, .15, 1.07, true,
            [](Track q) {
                return Place{at(patioFront - 2.86f - q.lane, -9.f + q.along),
                             glm::normalize(q.dx * across - q.dy * into),
                             {}};
            },
            [&](const Place &place, double walk, unsigned seed, bool) {
                unsigned j = (seed - first) / step;
                Person p{place, seed, Role::Shopper, walk, walk, true, shops + j, 1.f, j % 2 == 0};
                auto &m = p.place.manner;
                if (!m.phone) {
                    float side = -glm::dot(place.forward, across);
                    float rest = 1.f - m.moving;
                    turn(p, 1.08f * side * rest);
                    m.gaze = std::lerp(m.gaze, side * .47f, rest);
                    m.lookUp += .26f * rest;
                }
                emit(p);
            });
    }
    if (nearDeck(eye, r)) {
        arcade::visit(eye, seconds, r, emit);
        for (unsigned j = 0; j < std::size(doors); ++j) {
            const auto &door = doors[j];
            // Narrow the 480 Hz contact query to the nearby thresholds.
            if (std::abs(glm::dot(eye - at(door.u, door.v), door.right())) > r + .44f)
                continue;
            Person p = customer(firstDeck + j, seconds);
            F d = p.place.point - eye;
            if (glm::dot(d, d) <= r * r)
                emit(p);
        }
        for (unsigned j = 0; j < std::size(tables); ++j) {
            const auto &t = tables[j];
            F delta = t.center - eye;
            if (glm::dot(delta, delta) > sq(r + .68f))
                continue;
            for (unsigned i = 0; i < 2; ++i) {
                // Match the slightly turned chairs of paris_forum_terrasse.py.
                const float side = i ? 1.f : -1.f;
                F point = t.center + (.675f * side) * t.axis;
                F d = point - eye;
                if (glm::dot(d, d) > r * r)
                    continue;
                float angle = .11f * sinf(float(2 + 3 * j) + side);
                F forward = -side * (cosf(angle) * into + sinf(angle) * across);
                unsigned seed = t.seed + 51 * i;
                Place p{point, forward, t.grade * t.axis};
                auto &m = p.manner;
                m.seated = true;
                m.moving = 0;
                m.floorOffset = .675f * side * t.grade;
                paris_walk::inflect(m, seed, seconds);
                cafe::conversation(m, t, i, seconds);
                m.gaze -= angle;
                m.gesture *= .64f;
                emit({p, seed, Role::Customer, 0., 0., false, firstGuest + 2 * j + i});
            }
        }
    }
}
} // namespace ik::forum
