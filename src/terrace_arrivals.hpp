#pragma once
#include "city_walks.hpp"
#include "terrace_paths.hpp"

namespace ik::cafe {
inline constexpr unsigned visitorSeed(bool paris) {
    return paris ? 79542u : 79553u;
}

// Two outside chairs share a meeting point. A visitor decides there and
// keeps the same route until back at the meeting point, including on seeks.
// Only fixed forecasts may change a reservation. A passing shower during a
// replay must not relocate anyone to a different table.
struct Arrival {
    paris_walk::Place body;
    V velocity{};
    unsigned seed, option, reserved;
    double walk = 0;
    float conversation = 0;
    bool covered = false;
};

inline F turnTo(F from, F to, double amount) {
    double angle = std::atan2(glm::dot(glm::cross(from, to), F(up)), glm::dot(from, to));
    return float(cos(amount * angle)) * from + float(sin(amount * angle)) * glm::cross(F(up), from);
}

// Interpolate the baked corridor by distance, not by Detour's sample index.
// Keep the exact tangent for impacts and look slightly ahead at bends.
inline F along(std::span<const ApproachPoint> path, float distance, F *tangent = nullptr) {
    auto b = std::lower_bound(path.begin() + 1, path.end() - 1, distance,
                              [](const auto &point, float arc) { return point.distance < arc; });
    auto a = b - 1;
    const float span = b->distance - a->distance;
    if (tangent)
        *tangent = (b->point - a->point) / span;
    return a->point + clamp((distance - a->distance) / span, 0.f, 1.f) * (b->point - a->point);
}

inline Arrival arrive(bool paris, double seconds, int weather, int light, bool variable, F axis) {
    const auto &district = city_walks::courses[paris ? 2 : 10];
    const bool wet = weather && !variable;
    const bool busy = !wet && city_walks::parties(district, weather, light, variable) == district.parties;
    const unsigned nearest = approach(paris, 1).back().distance < approach(paris).back().distance;
    // At peak occupancy the nearest chair has a regular diner. In quieter
    // hours both may be free. In rain the visitor seeks the closest shelter.
    const double period = paris ? 54. : 51.;
    const double clock = seconds + (paris ? 0. : 2.4);
    const double cycle = floor(clock / period);
    const unsigned option = busy ? 1 - nearest : wet ? nearest : unsigned(fmod(abs(cycle), 2.));
    const auto path = approach(paris, option);
    const auto corridor = path.first(path.size() - 1);
    const F forward = option ? -axis : axis;
    const F seat = path.back().point;
    const F threshold = corridor.back().point;
    const F home = path.front().point;
    const F middle = .5f * (approach(paris).back().point + approach(paris, 1).back().point);
    const F look = glm::normalize((middle - home) * F(1, 0, 1));

    // Symmetric arrival and departure. The last side step and the transfer
    // of weight onto the chair have their own clocks and planted feet.
    const double elapsed = clock - cycle * period;
    const bool leaving = elapsed > period * .5;
    const double t = min(elapsed, period - elapsed);
    const double speed = wet ? 1.48 : paris ? 1.32 : 1.24;
    constexpr double wait = 2.25, ramp = .72, pivot = .85, side = 1.48, lower = 1.4;
    const double length = corridor.back().distance;
    const double duration = length / speed + ramp;
    const double u = clamp(t - wait, 0., duration);
    const double edge = min(u, duration - u);
    const double pace = speed * min(1., edge / ramp);
    const double d = edge < ramp ? .5 * pace * edge : speed * (edge - .5 * ramp);
    const float arc = float(u <= duration * .5 ? d : length - d);
    const double atChair = t - wait - duration;
    F tangent{};
    F point = along(corridor, arc, &tangent);
    V velocity = V(tangent) * pace;
    const F chord = along(corridor, arc + .29f) - along(corridor, arc - .29f);
    F facing = glm::normalize(chord * F(1, 0, 1));
    if (leaving)
        facing = -facing;
    facing = turnTo(look, facing, sm(wait - 1.12, wait, t));
    facing = turnTo(facing, forward, sm(0., pivot, atChair));
    const double lateral = sat((atChair - pivot) / side);
    const double sit = sat((atChair - pivot - side) / lower);
    constexpr float offset = paris_walk::gesture::standOffset;
    const F stand = seat + offset * forward;
    if (atChair >= pivot) {
        point = threshold + float(sm(0, 1, lateral)) * (stand - threshold) -
                float(offset * sm(0, 1, sit)) * forward;
        velocity = (6. * lateral * (1. - lateral) / side) * V(stand - threshold) -
                   (offset * 6. * sit * (1. - sit) / lower) * V(forward);
    }
    const unsigned seed = visitorSeed(paris);
    Arrival a{{point, facing, {}}, leaving ? -velocity : velocity, seed, option, busy ? 1u << nearest : 0u};
    a.body.destination = int(option);
    a.body.speed = glm::length(velocity);
    auto &m = a.body.manner;
    m.seated = true; // Constant café rig and scale. sit is its support fraction.
    m.sit = float(sit);
    if (atChair >= pivot && sit <= 0.) {
        m.sideOffset = glm::dot(stand - threshold, glm::cross(forward, F(up)));
        m.sideProgress = float(sm(0., 1., lateral));
    }
    m.moving = float(sm(.02, speed, a.body.speed) * (1. - sm(0., 1., atChair - pivot - side)));
    m.gaze = float((.42 * sin(1.7 * seconds) * (1. - sm(0., wait, t)) + .19 * sin(1.1 * seconds)) *
                   (1. - sm(0., 1., sit)));
    a.conversation = float(sm(0., 1.1, atChair - pivot - side - lower));
    paris_walk::inflect(m, seed, seconds);
    a.covered = glm::distance(point, seat + .78f * forward) < 1.70f;
    const double distance = arc + glm::distance(stand, threshold) * sm(0, 1, lateral);
    // The café rig is life-size. Compensate for the normal walker scale
    // in phaseFor and advance the gait on both legs.
    a.walk = paris_walk::scaleFor(seed) *
             (leaving ? 2. * (length + glm::distance(stand, threshold)) - distance : distance);
    return a;
}
} // namespace ik::cafe
