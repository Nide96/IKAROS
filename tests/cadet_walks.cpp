// CPU only. Exercise the slopes and storefront stops with the same positions
// consumed by the ordinary pedestrian renderer and the flight contact path.
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iostream>
#include <map>
#include <string_view>

using namespace ik;
namespace cadet = ik::cadet_walks;
namespace cw = ik::city_walks;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

int main() try {
    constexpr F centre{3860, 20, -2310};
    constexpr float range = 650.f;
    constexpr unsigned total = 138;
    const auto &map = perthMap(true);
    const auto &roads = roadTraffic(true);
    unsigned cuts = 0, count = 0;
    for (const auto &w : cadet::ways) {
        const auto &c = w.route;
        check(c.first == cuts && c.count >= 2 && cuts + c.count <= std::size(cadet::grades),
              "Invalid 9th arrondissement survey index");
        auto *p = cadet::grades + cuts;
        check(p->station <= -100 * c.radius + .05f &&
                  p[c.count - 1].station >= 100 * (c.radius + c.length) - .05f,
              "Turns outside the surveyed street");
        for (unsigned j = 1; j < c.count; ++j)
            check(p[j].station > p[j - 1].station, "Unordered street profile");
        for (const auto &front : w.windows) {
            if (front.x == 0.f)
                continue;
            bool found = false;
            for (const auto &shop : storefront::locations(true))
                found |= glm::distance(front, F2(shop.wall.x, shop.wall.z)) < .01f;
            check(found, "Shopper has a missing destination");
        }
        cuts += c.count;
        count += c.parties;
    }
    check(cuts == std::size(cadet::grades) && count == total, "Street survey size");
    check(!cadet::near(false, centre, range) && !cadet::near(true, {5454, 10, -1764}, 140),
          "Walks leak into another district");
    cadet::visit(false, centre, 0., range, {}, [](const auto &) { check(false, "Cadet walks in Perth"); });

    std::map<unsigned, F> previous, first;
    float closest = 100.f;
    double worstFoot = 0.;
    unsigned bodies = 0, soles = 0, bags = 0, pauses = 0, contacts = 0;
    for (int tick = 0; tick < 1200; ++tick) {
        double seconds = tick * .1;
        std::map<unsigned, F> current;
        cadet::visit(true, centre, seconds, range, {}, [&](const cw::Person &p) {
            const auto &q = p.place;
            const auto &m = q.manner;
            const F at = q.point;
            check(!tick || glm::distance(previous.at(p.seed), at) < .24f, "Discontinuous street walk");
            check(std::abs(glm::length(q.forward) - 1.f) < 1.e-5 && std::isfinite(p.walk), "Invalid pose");
            check(cadet::near(true, at, .02f), "Missed a nearby walker");
            for (const auto &[id, other] : current)
                closest = std::min(closest, glm::distance(at, other));
            current.emplace(p.seed, at);
            if (q.speed == 0. && q.yielding == 0.f && q.destination >= 0) {
                unsigned i = (p.seed - cadet::firstSeed) / cadet::interval;
                F facing = cosf(m.gaze) * q.forward + sinf(m.gaze) * p.side();
                bool close = false, looking = false;
                for (auto target : cadet::ways[i].windows) {
                    F d(target.x - at.x, 0.f, target.y - at.z);
                    if (glm::length(d) > 4.8f)
                        continue;
                    close = true;
                    looking |= glm::dot(glm::normalize(d), facing) > .999f;
                }
                // Between 4.8 and 6 m only the glance is blended in.
                // At a nearby window the body and gaze face its centre.
                check(!close || looking, "Looking away from a nearby shop window");
                pauses += looking;
            }
            if (!tick || tick == 503) {
                V torso(p.world(p.hip() + .21f * U));
                auto h = streetContact(torso, V(.041), seconds, true, true, false, 0);
                check(h.cause && std::string_view(h.cause) == "Impact avec un passant" &&
                          glm::distance(h.velocity, cw::velocity(p)) < .001,
                      "Contact clock differs from promenade");
                ++contacts;
            }
            if (tick % 4)
                return;
            V o(at);
            auto floor = map.below(o + 2.2 * up, 2.7);
            check(floor.supports() && std::abs(floor.point.y - o.y) < .014, "Walk off the pavement");
            check(!map.intersects(o + .245 * up, o + 2.19 * up, V(.46, .15, .46)) &&
                      !furniture::blocked(true, o, .48) &&
                      !storefront::contact(true, o + up, V(.46, .91, .46)).cause &&
                      !roads.vehicleContact(o + .8 * up, seconds, V(.52, .78, .52)).cause,
                  "Blocked pedestrian lane");
            if (p.carriesBag) {
                V bag(p.world(p.shoppingBag()));
                check(!map.intersects(bag - .13 * up, bag + .13 * up, V(.14, .02, .14)) &&
                          !storefront::contact(true, bag, V(.14)).cause,
                      "Shopping bag inside a storefront");
                ++bags;
            }
            ++bodies;
            for (int leg = 0; leg < 2; ++leg) {
                float phase = p.phase() + leg * .5f;
                if (phase - floorf(phase) > paris_walk::gesture::stance)
                    continue;
                auto limb = paris_walk::limbs(leg, p.hip(), p.phase(), paris_walk::strideFor(p.seed),
                                              p.slope(), false, m);
                V sole(p.world(limb.ankle - .087f * U));
                auto ground = map.below(sole + .31 * up, .62);
                worstFoot = std::max(worstFoot, std::abs(sole.y - ground.point.y));
                check(ground.supports() && worstFoot < .032, "No ground under planted foot");
                ++soles;
            }
        });
        check(current.size() == total, "Missing walker or duplicated ID");
        if (!tick)
            first = current;
        previous.swap(current);
    }
    cadet::visit(true, centre, 0., range, {}, [&](const cw::Person &p) {
        check(first.at(p.seed) == p.place.point, "Unstable street replay");
    });
    std::cout << total << " people, " << bodies << " body checks, " << soles << " planted feet, " << bags
              << " bags, " << contacts << " contacts, " << pauses << " browsing poses, closest " << closest
              << " m, worst foot " << worstFoot << " m" << std::endl;
    check(closest > .64f && pauses && bags, "Overlapping walkers or missing shoppers");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
