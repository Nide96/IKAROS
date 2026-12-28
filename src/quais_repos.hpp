#pragma once
#include "city_walks.hpp"

// Recesses of the left bank outside the moving pedestrians' swept paths.
// Geometry is illustrative. Locations use the terrain and class-2 LiDAR
// the checked support heights along the promenade.
namespace ik::quais_repos {
struct Stop {
    furniture::Item seat;
    unsigned guests; // Zero denotes a planter.
    float floor;
    unsigned seed;
};
inline constexpr F glissant{.38815251f, 0, -.92159516f}, invalides{-.03782640f, 0, -.99928433f};
inline constexpr Stop sites[]{
    {{{2467.97916f, 1.85380f, -507.41366f}, glissant, furniture::Kind::Seat}, 2, -.009f, 621105},
    {{{2470.48488f, 1.85188f, -505.89173f}, glissant, furniture::Kind::Seat}, 0, -.009f, 254},
    {{{2485.83912f, 1.73790f, -503.96052f}, glissant, furniture::Kind::Seat}, 1, -.007f, 621493},
    {{{2482.97968f, 1.75701f, -504.51380f}, glissant, furniture::Kind::Seat}, 0, -.007f, 529},
    {{{1827.95537f, 2.10996f, -690.60611f}, invalides, furniture::Kind::Seat}, 2, -.009f, 622332},
    {{{1835.85917f, 2.12670f, -690.65512f}, invalides, furniture::Kind::Seat}, 0, -.012f, 316}};

inline bool nearby(F p, float r) {
    return std::abs(p.y - 2.f) < r + 2.f &&
           ((std::abs(p.x - 2477.f) < r + 12.f && std::abs(p.z + 506.f) < r + 5.f) ||
            (std::abs(p.x - 1832.f) < r + 7.f && std::abs(p.z + 691.f) < r + 2.f));
}

struct Step {
    F center, extent;
    unsigned beams;
};
inline constexpr Step tiers[]{
    {{0, .043f, -.207f}, {1.86f, .117f, .49f}, 6},
    {{-.14f, .234f, -.12f}, {1.56f, .074f, .405f}, 5},
    {{.05f, .384f, .012f}, {1.28f, .076f, .27f}, 3},
};
inline constexpr Step tub{{0, .348f, 0}, {.60f, .422f, .49f}, 0};

// Reuse the street bench skeleton, cup, gait-independent breath and head
// tracking. The companion alternates speaking and listening across the seat.
inline void visit(const Stop &s, double t, const paris_walk::Aircraft &drone, auto callback) {
    for (unsigned j = 0; j < s.guests; ++j) {
        unsigned seed = s.seed + j * 53;
        float offset = s.guests == 2 ? (j ? .45f : -.42f) : .22f;
        paris_walk::Place p{s.seat.at(offset, 0, .036f), s.seat.axis, {}};
        auto &m = p.manner;
        m.seated = m.bench = true;
        m.moving = 0.f;
        m.floorOffset = s.floor;
        paris_walk::inflect(m, seed, t);
        double beat = t * (.45 + .14 * unit(seed + 11)) + 2. * pi * unit(seed + 8);
        m.sip = float(sm(.76, .99, sin(beat)));
        m.gaze = .35f * float(sin(1.37 * beat));
        if (s.guests > 1) {
            auto turn = paris_walk::exchange(s.seed, t, j != 0);
            m.gaze = std::lerp(m.gaze, j ? .82f : -.81f, turn.attention);
            m.gesture = .74f * (1.f - m.sip) * turn.gesture;
            m.nod = turn.nod;
        }
        m.gaze *= 1.f - m.sip;
        m.lookUp = -.13f * m.sip + .067f * m.breath;
        m = paris_walk::react(p, drone, seed, false);
        callback(city_walks::Person{p, seed, city_walks::Role::Rest, 0., 0., false});
    }
}

inline ActorHit contact(V point, V radius, double seconds, int weather, const paris_walk::Aircraft &drone,
                        auto touchesWalker) {
    if (!nearby(F(point), 2.f))
        return {};
    for (const auto &s : sites) {
        const auto &seat = s.seat;
        V local = seat.local(point);
        if (std::abs(local.x) > 2.1 + radius.x || std::abs(local.z) > .88 + radius.z)
            continue;
        ActorProbe b{local, radius};
        auto hit = [&](const Step &block) { return b.box(V(block.center), V(block.extent)); };
        if (s.guests ? std::any_of(std::begin(tiers), std::end(tiers), hit) : hit(tub)) {
            V n = b.normal;
            return {"Impact avec le mobilier urbain", n.x * V(seat.right()) + n.y * up + n.z * V(seat.axis)};
        }
        ActorHit result;
        visit(s, seconds, drone, [&](const city_walks::Person &p) {
            if (!result.cause)
                result = city_walks::personContact(point, radius, p, weather, touchesWalker);
        });
        if (result.cause)
            return result;
    }
    return {};
}
} // namespace ik::quais_repos
