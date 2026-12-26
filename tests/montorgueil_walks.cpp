// CPU only. Exercise the same trajectories and poses as impact detection.
#include "montorgueil_walks.hpp"
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iomanip>
#include <iostream>
#include <optional>
#include <string_view>

using namespace ik;
namespace district = ik::montorgueil_walks;
namespace cw = ik::city_walks;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

// Offline sampling for tools/paris_montorgueil_walks.py. Start just above
// local terrain, below any projecting balconies or glazed roofs.
static void survey() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    const auto &map = perthMap(true);
    const auto &roads = roadTraffic(true);
    Bounds area{{3790, -50, -1600}, {4420, 150, -615}};
    CollisionMesh terrain;
    for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
        const auto &b = map.metro.blocks[i];
        if (b.layer == 0 && area.overlaps(b)) {
            auto v = map.metro.load(i);
            terrain.vertices.insert(terrain.vertices.end(), v.begin(), v.end());
        }
    }
    terrain.buildIndex();
    std::cout << std::fixed << std::setprecision(5);
    double x, z;
    while (std::cin >> x >> z) {
        Surface ground;
        double low = 0;
        terrain.lower(V(x, 125., z), low, ground);
        check(bool(ground), "Missing terrain");
        auto g = map.below(ground.point + 2.35 * up, 3.);
        V o = g.point;
        bool blocked = map.intersects(o + .24 * up, o + 2.17 * up, {.51, .15, .51}) ||
                       furniture::blocked(true, o, .55) ||
                       storefront::contact(true, o + up, V(.54, .91, .54)).cause ||
                       roads.signalContact(o + up, V(.45, .86, .45)).cause;
        bool car = roads.vehicleContact(o + .8 * up, 0., V(.68, .77, .68)).cause;
        std::cout << "g " << x << " " << z << " " << o.y << " " << int(g.kind) << " " << g.supports() << " "
                  << blocked << " " << car << "\n";
    }
}

int main(int argc, char **argv) try {
    if (argc == 2 && std::string_view(argv[1]) == "--survey") {
        survey();
        return 0;
    }
    constexpr F centre{4100, 11, -1100};
    constexpr float range = 650.f;
    const auto &map = perthMap(true);
    const auto &roads = roadTraffic(true);
    unsigned cuts = 0, total = 0;
    for (const auto &w : district::ways) {
        const auto &c = w.route;
        check(c.first == cuts && c.count >= 2 && cuts + c.count <= std::size(district::grades),
              "Invalid survey index");
        auto *p = district::grades + cuts;
        check(p->station <= -100 * c.radius + .05f &&
                  p[c.count - 1].station >= 100 * (c.radius + c.length) - .05f,
              "Turns outside the surveyed street");
        for (unsigned j = 1; j < c.count; ++j)
            check(p[j].station > p[j - 1].station, "Unordered street profile");
        check(c.parties <= 20, "Large circuit would allocate in the physics loop");
        cuts += c.count;
        total += c.parties;
    }
    check(cuts == std::size(district::grades) && total == 774, "Street survey size");
    check(!district::near(false, centre, range) && !district::near(true, {5454, 10, -1764}, 140),
          "Walks leak into another district");
    district::visit(false, centre, 0., range, {}, [](const auto &) { check(false, "Paris walk in Perth"); });

    // Keep the triangle cache local. During the clock sweep record planted
    // feet and parcels, then check all the samples from one street together.
    struct Pose {
        F at{};
        std::optional<F> bag;
        std::array<F, 2> feet{};
        unsigned planted = 0;
    };
    std::array<std::vector<Pose>, std::size(district::ways)> byStreet;
    std::vector<F> previous(total), first(total);
    std::vector<std::pair<F, unsigned>> current;
    float closest = 100.f;
    double worstFoot = 0., worstGround = 0.;
    unsigned bodies = 0, soles = 0, bags = 0, pauses = 0, contacts = 0, nods = 0, youth = 0, packs = 0;
    for (int tick = 0; tick < 1200; ++tick) {
        double seconds = tick * .1;
        unsigned n = 0;
        current.clear();
        district::visit(true, centre, seconds, range, {}, [&](const cw::Person &p) {
            unsigned i = (p.seed - district::firstSeed) / district::interval;
            const auto &q = p.place;
            const auto &m = q.manner;
            const F at = q.point;
            check(!tick || glm::distance(previous.at(n), at) < .24f, "Discontinuous street walk");
            check(std::abs(glm::length(q.forward) - 1.f) < 1.e-5 && std::isfinite(p.walk), "Invalid pose");
            if (!tick)
                first.at(n) = at;
            previous.at(n++) = at;
            current.emplace_back(at, i);
            nods += m.nod > .5f;
            youth += p.role == cw::Role::Youth;
            packs += p.role == cw::Role::Courier;
            if (q.speed == 0. && q.yielding == 0.f && p.bodyTurn != 0.f) {
                F facing = cosf(m.gaze) * q.forward + sinf(m.gaze) * p.side();
                bool close = false, looking = false;
                for (auto target : district::ways[i].windows) {
                    F d(target.x - at.x, 0.f, target.y - at.z);
                    if (glm::length(d) <= 4.8f) {
                        close = true;
                        looking |= glm::dot(glm::normalize(d), facing) > .999f;
                    }
                }
                check(!close || looking, "Looking away from a nearby display");
                pauses += looking;
            }
            if (!tick || tick == 503) {
                check(district::near(true, at, .02f), "Missed a nearby walker");
                bool found = false;
                paris_walk::Aircraft pass{at + 1.58f * p.scale() * U, {9.f, 0.f, 0.f}, true};
                district::visit(true, at, seconds, .02f, pass, [&](const cw::Person &other) {
                    check(p.seed == other.seed && at == other.place.point && other.place.manner.flinch > .6f,
                          "Camera culling or drone response displaced a walker");
                    found = true;
                });
                check(found, "Narrow pedestrian query failed");
                auto test = [&](F point) {
                    auto h = streetContact(V(point), V(.041), seconds, true, true, false, 0);
                    check(h.cause && std::string_view(h.cause) == "Impact avec un passant" &&
                              glm::distance(h.velocity, cw::velocity(p)) < .001,
                          "Contact clock differs from promenade");
                    ++contacts;
                };
                test(p.world(p.hip() + .21f * U));
                if (p.carriesBag)
                    test(p.world(p.shoppingBag()));
                if (p.role == cw::Role::Courier)
                    test(p.world(p.pack()));
            }
            if (tick % 6)
                return;
            check(!roads.vehicleContact(V(at) + .8 * up, seconds, V(.52, .78, .52)).cause,
                  "Pedestrian in traffic");
            auto &sample = byStreet.at(i).emplace_back();
            sample.at = at;
            if (p.carriesBag)
                sample.bag = p.world(p.shoppingBag());
            for (int leg = 0; leg < 2; ++leg) {
                float phase = p.phase() + leg * .5f;
                if (phase - floorf(phase) > paris_walk::gesture::stance)
                    continue;
                auto limb = paris_walk::limbs(leg, p.hip(), p.phase(), paris_walk::strideFor(p.seed),
                                              p.slope(), false, m);
                sample.feet[sample.planted++] = p.world(limb.ankle - .087f * U);
            }
        });
        check(n == total, "Missing walker");
        auto other = [&](const paris_walk::Place &p, double, unsigned, bool, auto...) {
            current.emplace_back(p.point, unsigned(std::size(district::ways)));
        };
        roads.crossings(centre, seconds, range, other);
        paris_walk::visit(centre, seconds, range, false, other);
        cw::visit(true, centre, seconds, range, 0, 1, false, {},
                  [&](const auto &, const cw::Person &p) { other(p.place, p.walk, p.seed, p.covered); });
        halles_social::visit(true, centre, seconds, range, other);
        voyageurs::visit(true, centre, seconds, range, other);
        std::sort(current.begin(), current.end(),
                  [](const auto &a, const auto &b) { return a.first.x < b.first.x; });
        for (auto a = current.begin(); a != current.end(); ++a)
            for (auto b = a + 1; b != current.end() && b->first.x - a->first.x < closest; ++b)
                if (a->second != std::size(district::ways) || b->second != std::size(district::ways))
                    closest = std::min(closest, glm::distance(a->first, b->first));
    }
    for (const auto &street : byStreet)
        for (const auto &sample : street) {
            V o(sample.at);
            auto floor = map.below(o + 2.2 * up, 2.7);
            worstGround = std::max(worstGround, std::abs(floor.point.y - o.y));
            check(floor.supports() && std::abs(floor.point.y - o.y) < .014, "Walk off the pavement");
            check(!map.intersects(o + .245 * up, o + 2.19 * up, V(.46, .15, .46)) &&
                      !furniture::blocked(true, o, .48) &&
                      !storefront::contact(true, o + up, V(.46, .91, .46)).cause,
                  "Blocked pedestrian lane");
            if (sample.bag) {
                V bag(*sample.bag);
                check(!map.intersects(bag - .13 * up, bag + .13 * up, V(.14, .02, .14)) &&
                          !storefront::contact(true, bag, V(.14)).cause,
                      "Shopping bag inside a storefront");
                ++bags;
            }
            ++bodies;
            for (unsigned j = 0; j < sample.planted; ++j) {
                V sole(sample.feet[j]);
                auto ground = map.below(sole + .31 * up, .62);
                worstFoot = std::max(worstFoot, std::abs(sole.y - ground.point.y));
                check(ground.supports() && std::abs(sole.y - ground.point.y) < .032,
                      "No ground under planted foot");
                ++soles;
            }
        }
    unsigned n = 0;
    district::visit(true, centre, 0., range, {}, [&](const cw::Person &p) {
        check(first.at(n++) == p.place.point, "Unstable street replay");
    });
    std::cout << total << " people, " << bodies << " body checks, " << soles << " planted feet, " << bags
              << " bags, " << contacts << " contacts, " << pauses << " browsing poses, closest " << closest
              << " m, worst foot " << worstFoot << " m, worst ground " << worstGround << " m" << std::endl;
    check(closest > .64f && pauses && bags && youth && nods && packs, "Overlap or missing street life");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
