#pragma once
#include "city_walks.hpp"

// Recesses on both banks outside the moving pedestrians' swept paths.
// Illustrative geometry. New positions use the shipped terrain and the
// same object coordinates for foot placement, rendering, and collision.
namespace ik::quais_repos {
struct Stop {
    furniture::Item seat;
    unsigned guests; // Zero for an unoccupied fixture.
    float floor;
    unsigned seed;
    bool books = false;
};
inline constexpr F glissant{.38815251f, 0, -.92159516f}, invalides{-.03782640f, 0, -.99928433f};
inline constexpr Stop sites[]{
    {{{2467.97916f, 1.85380f, -507.41366f}, glissant, furniture::Kind::Seat}, 2, -.009f, 621105},
    {{{2470.48488f, 1.85188f, -505.89173f}, glissant, furniture::Kind::Seat}, 0, -.009f, 254},
    {{{2485.83912f, 1.73790f, -503.96052f}, glissant, furniture::Kind::Seat}, 1, -.007f, 621493},
    {{{2482.97968f, 1.75701f, -504.51380f}, glissant, furniture::Kind::Seat}, 0, -.007f, 529},
    {{{1827.95537f, 2.10996f, -690.60611f}, invalides, furniture::Kind::Seat}, 2, -.009f, 622332},
    {{{1835.85917f, 2.12670f, -690.65512f}, invalides, furniture::Kind::Seat}, 0, -.012f, 316},
    {{{243.14001f, 1.340f, -317.02323f}, {-.703092f, 0, -.711099f}, furniture::Kind::Seat},
     2,
     -.012f,
     625111},
    {{{245.27331f, 1.342f, -319.13251f}, {-.703092f, 0, -.711099f}, furniture::Kind::Seat},
     0,
     -.012f,
     625692},
    {{{252.38430f, 1.349f, -326.16343f}, {-.703092f, 0, -.711099f}, furniture::Kind::Seat},
     1,
     -.012f,
     626273},
    {{{254.51760f, 1.354f, -328.27271f}, {-.703092f, 0, -.711099f}, furniture::Kind::Seat},
     0,
     -.012f,
     626854},
    // Promenade Édouard-Glissant near Orsay.
    {{{2556.98456f, 1.65424f, -457.50273f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     2,
     0.00157f,
     653101},
    {{{2559.55527f, 1.67394f, -455.87747f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     0,
     -0.01847f,
     653414},
    {{{2563.24165f, 1.67843f, -454.32486f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     0,
     -0.00365f,
     653727,
     true},
    {{{2566.00643f, 1.68937f, -453.16040f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     0,
     -0.00096f,
     654040,
     true},
    {{{2569.88689f, 1.68810f, -452.06859f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     0,
     -0.00745f,
     654353},
    {{{2573.57327f, 1.70213f, -450.51598f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     1,
     -0.00025f,
     654666},
    {{{2576.33806f, 1.72864f, -449.35152f}, {0.38815251f, 0, -0.92159516f}, furniture::Kind::Seat},
     0,
     -0.00162f,
     654979},
    // Hôtel de Ville, boxes open towards the path, seats overlook the Seine.
    {{{4585.78510f, 2.91837f, 232.35609f}, {-0.54685275f, 0, 0.83722880f}, furniture::Kind::Seat},
     1,
     -0.01533f,
     655292},
    {{{4587.88664f, 2.91847f, 234.62457f}, {-0.54685275f, 0, 0.83722880f}, furniture::Kind::Seat},
     0,
     -0.00810f,
     655605},
    {{{4592.49140f, 3.03004f, 237.63226f}, {-0.54685275f, 0, 0.83722880f}, furniture::Kind::Seat},
     2,
     0.00980f,
     655918},
    {{{4591.67496f, 2.99155f, 233.39629f}, {0.54685275f, 0, -0.83722880f}, furniture::Kind::Seat},
     0,
     0.01576f,
     656231,
     true},
    {{{4594.13196f, 3.00286f, 235.12058f}, {0.54685275f, 0, -0.83722880f}, furniture::Kind::Seat},
     0,
     0.00572f,
     656544,
     true},
    {{{4599.18923f, 3.03118f, 242.00708f}, {-0.54685275f, 0, 0.83722880f}, furniture::Kind::Seat},
     0,
     0.01094f,
     656857},
};

inline bool nearby(F p, float r) {
    return std::abs(p.y - 2.f) < r + 2.f &&
           ((std::abs(p.x - 2567.f) < r + 13.f && std::abs(p.z + 454.f) < r + 7.f) ||
            (std::abs(p.x - 4592.f) < r + 11.f && std::abs(p.z - 237.f) < r + 8.f) ||
            (std::abs(p.x - 249.f) < r + 10.f && std::abs(p.z + 323.f) < r + 10.f) ||
            (std::abs(p.x - 2477.f) < r + 12.f && std::abs(p.z + 506.f) < r + 5.f) ||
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

// Green booksellers' boxes. The drone can pass beneath the raised lid.
inline constexpr Step bookcase[]{
    {{0, .373f, 0}, {1.03f, .443f, .32f}, 0},
    {{0, .977f, 0}, {1.18f, .172f, .405f}, 0},
    {{0, 1.405f, -.374f}, {1.18f, .265f, .031f}, 0},
    {{0, 1.703f, .015f}, {1.225f, .038f, .452f}, 0},
};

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
        if (s.books    ? std::any_of(std::begin(bookcase), std::end(bookcase), hit)
            : s.guests ? std::any_of(std::begin(tiers), std::end(tiers), hit)
                       : hit(tub)) {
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
