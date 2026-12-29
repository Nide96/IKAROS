#pragma once
#include "street_motion.hpp"
#include "champs_lanes.hpp"
#include "actor_probe.hpp"
#include "quais_ports.hpp"
#include "storefront.hpp"
#include "terrace_arrivals.hpp"
#include <optional>
#include <span>

namespace ik::cafe {
constexpr float seat = .78f, top = .755f, radius = .451f, height = 2.62f, rim = 2.19f;
struct Table {
    F center, axis;
    unsigned seed;
    bool parasol = true;
    float grade = 0.f; // metres of rise per metre along the chair axis
    float pole() const { return parasol ? height : top; }
    glm::mat3 basis() const { return {glm::cross(F(up), axis), F(up), axis}; }
};
#include "champs_tables.inc"
inline std::span<const Table> avenueTables(bool paris, F eye, float range) {
    const F offset = eye - champs::origin;
    if (!paris || std::abs(glm::dot(offset, champs::side)) > range + 22.f)
        return {};
    const float s = glm::dot(offset, champs::axis);
    if (s < 275.f - range || s > 1130.f + range)
        return {};
    auto along = [](const Table &t) { return glm::dot(t.center - champs::origin, champs::axis); };
    auto first = std::lower_bound(std::begin(champsTables), std::end(champsTables), s - range - .01f,
                                  [&](const Table &t, float x) { return along(t) < x; });
    auto last = first;
    while (last != std::end(champsTables) && along(*last) <= s + range + .01f)
        ++last;
    return {first, last};
}
// Measured ground levels beside the gardens and on the Elizabeth Quay
// promenade. Keep the footprints clear of the pedestrian strips.
constexpr Table rivoli[]{{{2912.4207f, 6.8790f, -819.4031f}, cycles::axis, 2047},
                         {{2915.1025f, 6.8502f, -818.0587f}, cycles::axis, 2184},
                         {{2917.7844f, 6.8165f, -816.7143f}, cycles::axis, 2321}};
constexpr Table quay[]{{{38, 2.4f, -124}, {1, 0, 0}, 3256},
                       {{41, 2.4f, -124}, {1, 0, 0}, 3393},
                       {{44, 2.4f, -124}, {1, 0, 0}, 3530}};
// Both terraces lie on the walkable slabs around the basin. Groups are
// disjoint from the two pedestrian circuits and the fountain's rim.
constexpr Table stravinsky[]{
    {{4498.58109f, 9.52f, -257.75193f}, {-.475032f, 0, .879969f}, 4832},
    {{4497.03724f, 9.52f, -254.89203f}, {-.475032f, 0, .879969f}, 4969},
    {{4495.49338f, 9.52f, -252.03213f}, {-.475032f, 0, .879969f}, 5106},
    {{4496.14557f, 9.52f, -230.88387f}, {.879969f, 0, .475032f}, 5243},
    {{4499.00547f, 9.52f, -229.34002f}, {.879969f, 0, .475032f}, 5380},
    {{4501.86537f, 9.52f, -227.79616f}, {.879969f, 0, .475032f}, 5517},
};
// Two groups outside the walking circuits, east of the Innocents and
// south of the Palmier. Contacts and patrons use the same local datum.
constexpr Table coeur[]{
    {{4278.63282f, 8.46153f, -385.56355f}, {-0.37092047f, 0, 0.92866464f}, 9104},
    {{4277.45330f, 8.47584f, -382.61040f}, {-0.37092047f, 0, 0.92866464f}, 9241},
    {{4276.26635f, 8.49024f, -379.63867f}, {-0.37092047f, 0, 0.92866464f}, 9378},
    {{4201.08567f, 9.25835f, -24.45602f}, {0.99428096f, 0, 0.10679594f}, 9515},
    {{4204.14805f, 9.25089f, -24.12709f}, {0.99428096f, 0, 0.10679594f}, 9652},
    {{4207.21044f, 9.24200f, -23.79815f}, {0.99428096f, 0, 0.10679594f}, 9789},
};
// Place du Tertre. Ground heights follow the plane fitted to the eight
// ground sections in paris_tertre.py. Keep the centre clear for the artists.
constexpr Table tertre[]{
    {{3776.24996f, 99.57676f, -3276.00478f}, {-0.2437203f, 0, 0.9698456f}, 13001},
    {{3775.45787f, 99.47256f, -3272.85278f}, {-0.2437203f, 0, 0.9698456f}, 13138},
    {{3774.66091f, 99.36771f, -3269.68138f}, {-0.2437203f, 0, 0.9698456f}, 13275},
    {{3772.19446f, 99.04324f, -3259.86655f}, {-0.2437203f, 0, 0.9698456f}, 13412},
    {{3771.40237f, 98.93903f, -3256.71455f}, {-0.2437203f, 0, 0.9698456f}, 13549},
    {{3770.61028f, 98.83483f, -3253.56255f}, {-0.2437203f, 0, 0.9698456f}, 13686},
    {{3748.96308f, 98.58492f, -3282.63508f}, {-0.2437203f, 0, 0.9698456f}, 13823},
    {{3748.16855f, 98.48039f, -3279.47338f}, {-0.2437203f, 0, 0.9698456f}, 13960},
    {{3744.14961f, 97.95167f, -3263.48063f}, {-0.2437203f, 0, 0.9698456f}, 14097},
    {{3743.35264f, 97.84683f, -3260.30923f}, {-0.2437203f, 0, 0.9698456f}, 14234},
    {{3754.59486f, 98.95666f, -3288.67462f}, {0.9698456f, 0, 0.2437203f}, 14371},
    {{3757.64988f, 99.06714f, -3287.90690f}, {0.9698456f, 0, 0.2437203f}, 14508},
    {{3760.70489f, 99.17761f, -3287.13918f}, {0.9698456f, 0, 0.2437203f}, 14645},
    {{3763.75990f, 99.28808f, -3286.37146f}, {0.9698456f, 0, 0.2437203f}, 14782},
    {{3766.81492f, 99.39856f, -3285.60374f}, {0.9698456f, 0, 0.2437203f}, 14919},
    {{3769.86993f, 99.50903f, -3284.83602f}, {0.9698456f, 0, 0.2437203f}, 15056},
    {{3772.92494f, 99.61951f, -3284.06830f}, {0.9698456f, 0, 0.2437203f}, 15193},
};
// Pavement fitted at the centre and the two chair backs. The painted
// shopfronts and the overhanging fabric leave no room for parasols.
constexpr Table butte[]{
    {{3673.36286f, 85.30029f, -3432.08997f}, {.7608340f, 0, .6489466f}, 17131, false, .0974f},
    {{3675.31060f, 85.50252f, -3430.42867f}, {.7608340f, 0, .6489466f}, 17268, false, .0798f},
    {{3681.14199f, 85.63027f, -3431.73893f}, {-.0312348f, 0, -.9995121f}, 17679, false, -.1295f},
    {{3685.80097f, 96.09287f, -3331.54382f}, {-.2333730f, 0, .9723873f}, 18131, false, .0003f},
    {{3687.41182f, 96.11413f, -3325.70611f}, {.9682215f, 0, .2500941f}, 18405, false, .0043f},
    {{3692.25292f, 96.31585f, -3324.45564f}, {.9682215f, 0, .2500941f}, 18542, false, .0342f},
};
// Fixed footprints on the decks and terraces. The same row feeds seating, movement and impacts.
inline const auto &riverside() {
    static const auto tables=[]{
        std::array<Table,32> group{};
        unsigned i=0;
        auto pair=[&](int site,float x,float z,bool canopy,unsigned seed) {
            const auto &s=quais_ports::sites[site];
            group.at(i++)={s.at({x,s.deck,z}),s.axis(),seed,canopy};
        };
        for(int i=0;i<2;++i){
            pair(0,8.1f+3.45f*i,-2.36f,true,30140+548*i);
            pair(0,12.1f+3.46f*i,1.78f,false,31236+548*i);
            pair(2,8.9f+3.52f*i,-3.04f,true,32469+548*i);
            pair(2,12.08f+3.49f*i,2.26f,true,33565+548*i);
        }
        for(int j=0;j<2;++j) for(int i=0;i<3;++i)
            pair(3,.72f+3.70f*i,j?1.66f:-1.64f,!(i==1&&j),34250+548*(i+3*j));
        for(int site : {4,5,6}) for(int k=0;k<2;++k) {
            unsigned seed = 83300 + 3200 * (site-4) + 540 * k;
            pair(site,8.2f+3.45f*k,-2.36f,true,seed);
            pair(site,12.1f+3.46f*k,1.78f,site==5,seed+1080);
        }
        for(int j=0;j<2;++j) for(int k=0;k<3;++k)
            pair(8,.72f+3.70f*k,j?1.66f:-1.64f,!(k==1&&j),93750+548*(k+3*j));
        return group;
    }();
    return tables;
}
template <const auto &fronts> inline std::span<const Table> streetTables() {
    static const auto tables = [] {
        std::array<Table, std::count_if(std::begin(fronts), std::end(fronts),
                                        [](const auto &s) { return s.terrace; })>
            group{};
        unsigned i = 0;
        for (const auto &s : fronts) {
            if (s.terrace) {
                group[i] = {s.table(), s.axis(), 24001u + i * 137 + s.style};
                ++i;
            }
        }
        return group;
    }();
    return tables;
}
#include "quais_rambuteau_tables.inc"

inline void conversation(paris_walk::Manner &m, const Table &t, unsigned i, double time, float weight = 1.f) {
    // Each pair alternates talking and listening. A drink interrupts
    // the hand gesture and briefly brings the gaze back to the cup.
    unsigned seed = t.seed + 51 * i;
    double phase = time * (.62 + .18 * unit(t.seed)) + 2. * pi * unit(t.seed + 11) + i * pi;
    m.sip = weight * float(sm(.73, .98, sin(.73 * phase + 6.28 * unit(seed + 13))));
    auto turn = paris_walk::exchange(t.seed, time, i != 0);
    const float free = weight - m.sip;
    m.gesture = free * turn.gesture;
    m.nod = free * turn.nod;
    // Return the gaze to the other chair while listening. Between phrases
    // the two guests remain free to watch the street independently.
    m.gaze += free * (1.f - .84f * turn.attention) *
              float(.14 * sin(1.7 * phase) + .46 * sm(.66, 1., cos(.57 * phase)));
    m.lookUp = -.13f * m.sip + free * .055f * float(sin(3.2 * phase));
}
inline void visit(bool paris, F eye, float range, double time, auto table, auto guest, int weather = 0,
                  int light = 1, bool variableWeather = false, bool pedestrianOnly = false) {
    const bool nearBerths = paris && ((std::abs(eye.x - 1770.f) < range + 145.f &&
                                       std::abs(eye.z + 690.f) < range + 27.f) ||
                                      (std::abs(eye.x - 200.f) < range + 86.f &&
                                       std::abs(eye.z + 361.f) < range + 150.f));
    const bool nearRambuteau = paris && std::abs(eye.x - 4435.f) < range + 246.f &&
                               std::abs(eye.z + 532.f - (eye.x - 4435.f) * .351f) < 11.f + 1.07f * range;
    if (pedestrianOnly && !nearBerths && !nearRambuteau)
        return;
    const Table *row = paris ? coeur : quay;
    const auto first = approach(paris);
    // The person can be several metres outside the furniture query. Cull
    // their whole corridor first, then test the actual body separately.
    const F offset = first.front().point - eye;
    std::optional<Arrival> visitor;
    if (glm::dot(offset, offset) <=
        sq(range + max(first.back().distance, approach(paris, 1).back().distance) + 1.f))
        visitor = arrive(paris, time, weather, light, variableWeather, row->axis);
    for (std::span<const Table> tables :
         {std::span<const Table>(paris ? rivoli : quay, std::size(quay)),
          paris ? streetTables<storefront::paris>() : streetTables<storefront::perth>(),
          avenueTables(paris, eye, range),
          nearRambuteau ? std::span<const Table>(rambuteauTables) : std::span<const Table>{},
          nearBerths
              ? std::span<const Table>(riverside()) : std::span<const Table>{},
          std::span<const Table>(stravinsky, paris ? std::size(stravinsky) : 0),
          std::span<const Table>(coeur, paris ? std::size(coeur) : 0),
          std::span<const Table>(butte, paris && std::abs(eye.x - 3683.f) < range + 11.f &&
                                                std::abs(eye.z + 3378.f) < range + 55.f
                                            ? std::size(butte)
                                            : 0),
          std::span<const Table>(tertre, paris && std::abs(eye.x - 3757.87f) < range + 24.f &&
                                                 std::abs(eye.z + 3267.57f) < range + 25.f
                                             ? std::size(tertre)
                                             : 0)}) {
        if (pedestrianOnly && tables.data() != riverside().data() && tables.data() != rambuteauTables)
            continue;
        for (auto &t : tables) {
            F delta = t.center - eye;
            if (glm::dot(delta, delta) > range * range)
                continue;
            unsigned mobile = 0, vacant = 0;
            if (visitor && (&t == row || &t == row + 2)) {
                unsigned i = &t == row ? 0u : 1u;
                mobile = (1u << i) & ~visitor->reserved;
                if (visitor->option != i || !visitor->body.manner.hasCup())
                    vacant = mobile;
            }
            if constexpr (requires { table(t, vacant); })
                table(t, vacant);
            else
                table(t);
            for (unsigned i = 0; i < 2; ++i) {
                if (mobile & (1u << i))
                    continue;
                unsigned seed = t.seed + 51 * i;
                F forward = i ? -t.axis : t.axis;
                paris_walk::Place p{t.center - seat * forward, forward, t.grade * t.axis};
                auto &m = p.manner;
                m.seated = true;
                m.floorOffset = (i ? seat : -seat) * t.grade;
                m.moving = 0;
                paris_walk::inflect(m, seed, time);
                conversation(m, t, i, time);
                guest(p, 0., seed, true);
            }
        }
    }
    if (visitor) {
        auto &a = *visitor;
        const auto &t = row[2 * a.option];
        if (glm::distance(eye, a.body.point) <= range ||
            (a.body.manner.hasCup() && glm::distance(eye, t.center) <= range)) {
            conversation(a.body.manner, t, a.option, time, a.conversation);
            if constexpr (requires { guest(a.body, a.walk, a.seed, a.covered, a.velocity); })
                guest(a.body, a.walk, a.seed, a.covered, a.velocity);
            else
                guest(a.body, a.walk, a.seed, a.covered);
        }
    }
}

// Use the same dimensions, chair supports and canopy facets in both passes.
// Local +Z points along the seats, +Y up, the table is at the origin.
inline void legs(const Table &t, auto line) {
    for (float s : {-1.f, 1.f})
        for (float x : {-.179f, .179f})
            for (float z : {-.16f, .16f})
                line(F(x, -.034f + s * (seat + z) * t.grade, s * (seat + z)),
                     F(x, z < 0 ? .43f : .91f, s * (seat + z)), .017f);
}
inline void awning(auto panel) {
    constexpr int n = 16;
    auto edge = [](int i) {
        float a = float(2. * pi / n) * float(i % n);
        return F(1.218f * cosf(a), rim, 1.218f * sinf(a));
    };
    for (int i = 0; i < n; ++i)
        panel(F(0, height, 0), edge(i + 1), edge(i), i % 2);
}
inline ActorHit contact(const Table &t, V point, V reach, unsigned vacant = 0) {
    glm::dmat3 basis(t.basis());
    ActorProbe probe{glm::transpose(basis) * (point - V(t.center)), reach};
    auto disk = [&](float y, float r, float half) {
        V d = probe.point * V(1, 0, 1);
        d *= std::min(1., r / std::max(.0001, glm::length(d)));
        d.y = std::clamp(probe.point.y, double(y - half), double(y + half));
        return probe.resolve((probe.point - d) / reach, reach);
    };
    bool hit = probe.capsule(V(0), double(t.pole()) * up, .026) || disk(top, radius, .022f) ||
               disk(.034f, .237f, .034f);
    for (float s : {-1.f, 1.f}) {
        if (vacant & (s < 0 ? 1u : 2u)) {
            const F cup = paris_walk::saucerCup;
            const V at(s * cup.x, cup.y, s * (seat - cup.z));
            hit = hit || probe.capsule(at - .012 * up, at + .012 * up, .048);
        }
        hit = hit || probe.box({0, .433, s * seat}, {.218, .022, .196}) ||
              probe.box({0, .802, s * (seat + .16f)}, {.21, .11, .018});
    }
    legs(t, [&](F a, F b, float r) { hit = hit || probe.capsule(V(a), V(b), r); });
    if (t.parasol && !hit && probe.point.y + reach.y > rim - .09)
        awning([&](F a, F b, F c, bool) {
            V low = .09 * up;
            hit = hit || probe.triangle(V(a), V(b), V(c)) || probe.triangle(V(b), V(c), V(c) - low) ||
                  probe.triangle(V(b), V(c) - low, V(b) - low);
        });
    if (hit)
        return {"Impact avec la terrasse", basis * probe.normal, V(0)};
    return {};
}
} // namespace ik::cafe
