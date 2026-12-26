// Static and articulated contacts. Never start a graphics context here.
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iostream>
#include <map>

using namespace ik;
namespace shop = ik::forum;
using city_walks::Person;
static constexpr unsigned total = shop::firstGuest;
static constexpr F eye = shop::at(shop::patioFront - 4.f, 6.f);

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void stores(const Perth &map) {
    unsigned tests = 0;
    for (unsigned j = 0; j < shop::shops; ++j) {
        auto at = [j](float depth, float v, float y) {
            F p = shop::at(shop::patioFront + depth, shop::centre(j) + v);
            return V(p.x, y, p.z);
        };
        auto sweep = [&](V a, V b, bool hit) {
            check(map.intersects(a, b) == hit && map.intersects(b, a) == hit,
                  hit ? "Missing shop contact" : "Obstruction in shop entrance");
            tests += 2;
        };
        for (float v : {-1.05f, -.65f, 0.f, .65f, 1.05f}) {
            for (float y : {1.23f, 1.45f, 2.f, 2.85f, 3.8f, 3.925f})
                sweep(at(-2, v, y), at(2.6f, v, y), false);
            sweep(at(2.6f, v, 1.77f), at(3.17f, v, 1.77f), true); // till
            sweep(at(2.6f, v, 2.77f), at(3.54f, v, 2.77f), true); // wall
            sweep(at(-1, v, 4.27f), at(.29f, v, 4.27f), true);    // fascia
            sweep(at(1.56f, v, 3.6f), at(1.56f, v, 4.75f), true); // ceiling
            auto ground = map.below(at(2.58f, v, 2.6f), 3.);
            check(ground.supports() && std::abs(ground.point.y - shop::origin.y) < .01, "Shop floor");
        }
        for (float side : {-1.f, 1.f}) {
            sweep(at(.47f, 0, 2.26f), at(.47f, side * 1.65f, 2.26f), true);
            sweep(at(1.86f, 0, 2.26f), at(1.86f, side * 2.15f, 2.26f), true);
            sweep(at(2.9f, 0, 3.23f), at(2.9f, side * 2.81f, 3.23f), true);
        }
    }
    // Both sides of the lower promenade lie behind the old patio piers.
    for (float lane : {-1.f, -.56f, 0.f, .56f, 1.f}) {
        F a = shop::at(shop::patioFront - 2.86f + lane, -9.56f);
        F b = shop::at(shop::patioFront - 2.86f + lane, 21.56f);
        for (double y : {.2, 1., 2.4}) {
            check(!map.intersects(V(a) + y * up, V(b) + y * up) &&
                      !map.intersects(V(b) + y * up, V(a) + y * up),
                  "Obstruction in lower gallery");
            tests += 2;
        }
    }
    std::cout << shop::shops << " patio stores, " << tests << " hull sweeps\n";
}

static void shoppers(const Perth &map) {
    check(!shop::near(false, eye, 1000) && !shop::near(true, F(2050, 0, 100), 200), "Leaking Forum actors");
    std::array<F, total> last{}, first{};
    std::array<bool, total> browse{}, checkout{}, left{};
    float closest = 100, existing = 100;
    unsigned bodies = 0, bags = 0, returns = 0, soles = 0;
    double worstFoot = 0.;
    // Observe repeated visits, independently of camera position.
    for (int tick = 0; tick < 2400; ++tick) {
        double seconds = tick * .05;
        std::map<unsigned, F> samples;
        auto inspect = [&](const Person &p) {
            if (p.role == city_walks::Role::Customer || p.role == city_walks::Role::Tourist)
                return; // Terrace guests and the two through routes have their own tests.
            const auto &place = p.place;
            const auto &m = place.manner;
            unsigned i = p.order;
            check(i < total && p.covered && p.stowUmbrella() && !m.seated, "Incorrect shopper");
            check(!tick || glm::distance(last[i], place.point) < .12f, "Discontinuous walk");
            check(std::abs(glm::length(place.forward) - 1.f) < 1.e-5 && std::isfinite(p.walk),
                  "Invalid pose");
            last[i] = place.point;
            if (!tick)
                first[i] = place.point;
            for (const auto &other : samples)
                closest = std::min(closest, glm::distance(place.point, other.second));
            samples.emplace(p.seed, place.point);
            if (i < shop::shops || i >= shop::firstDeck) {
                bool deck = i >= shop::firstDeck;
                auto door = deck ? shop::doors[i - shop::firstDeck]
                                 : shop::Door{shop::patioFront, shop::centre(i), 1, 0, 3.55f};
                F delta = place.point - shop::at(door.u, door.v);
                float depth = glm::dot(delta, door.inward());
                check(std::abs(glm::dot(delta, door.right())) <= .431f, "Left the aisle");
                if (depth > 0 && place.speed < .001 &&
                    std::abs(glm::dot(place.forward, door.right())) > .85f) {
                    browse[i] = true;
                    if (deck && glm::dot(delta, door.right()) * (i % 2 ? -1.f : 1.f) < 0.f)
                        ++returns;
                }
                if (browse[i] && depth > door.depth - 2.f && place.speed < .001 && m.gesture > .6f &&
                    glm::dot(place.forward, door.inward()) > .9f)
                    checkout[i] = true;
                if (checkout[i] && depth < 0 && glm::dot(place.forward, door.inward()) < -.8f)
                    left[i] = true;
            }
            if (tick % 5)
                return;
            V feet(place.point);
            auto floor = map.below(feet + 2.1 * up, 2.5);
            check(floor.supports() && std::abs(floor.point.y - feet.y) < .01, "Detached from shop floor");
            check(!map.intersects(feet + .24 * up, feet + 1.86 * up, V(.31, .14, .31)),
                  "Shopper in furniture");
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
                check(ground.supports() && worstFoot < .025, "No floor under planted shoe");
                ++soles;
            }
            if (p.carriesBag) {
                V bag(p.world(p.shoppingBag()));
                check(!map.intersects(bag - .13 * up, bag + .13 * up, V(.135, .02, .135)), "Bag clips shelf");
                auto hit = city_walks::personContact(bag, V(.018), p, 1, [](auto &&...) { return false; });
                check(hit.cause && glm::length(hit.normal) > .99, "Missing bag contact");
                ++bags;
            }
            if (tick % 40 == 0) {
                auto hit = streetContact(feet + up, V(.055), seconds, true, true, false, 1);
                check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant" &&
                          glm::distance(hit.velocity, city_walks::velocity(p)) < .001,
                      "Missing shopper contact");
                unsigned found = 0;
                shop::visit(true, place.point, seconds, .015f, {}, [&](const Person &q) {
                    check(q.seed == p.seed && q.place.point == place.point, "Contact clock differs");
                    ++found;
                });
                check(found == 1, "Local dispatch missed a shopper");
            }
        };
        shop::visit(true, eye, seconds, 90, {}, inspect);
        check(samples.size() == total, "Missing shopper or duplicate seed");
        auto other = [&](const auto &p, double, unsigned, bool) {
            for (auto v : last)
                existing = std::min(existing, glm::distance(v, p.point));
        };
        paris_walk::visit(eye, seconds, 90, false, other);
        halles_social::visit(true, eye, seconds, 90, other);
        voyageurs::visit(true, eye, seconds, 90, other);
    }
    std::cout << total << " shoppers, " << bodies << " floor/body checks, " << bags << " bags, " << soles
              << " planted shoes, worst foot " << worstFoot << " m, closest " << closest << " m, existing "
              << existing << " m\n";
    check(closest > .76f && existing > .76f, "Shopper overlaps pedestrian traffic");
    for (unsigned i = 0; i < total; ++i)
        if (i < shop::shops || i >= shop::firstDeck)
            check(left[i], "Shopper never completes a purchase");
    check(bags && returns, "Missing bags or second display visits");
    shop::visit(true, eye, 0, 90, {}, [&](const Person &p) {
        if (p.order < total)
            check(first[p.order] == p.place.point, "Unstable replay");
    });
}

static void terraces(const Perth &map) {
    unsigned poses = 0;
    for (const auto &t : shop::tables) {
        std::array<bool, 2> talks{}, nods{}, drinks{};
        for (int tick = 0; tick < 600; ++tick) {
            double elapsed = tick * .1;
            unsigned pair = 0;
            shop::visit(true, t.center, elapsed, 1.f, {}, [&](const Person &p) {
                const auto &m = p.place.manner;
                check(p.role == city_walks::Role::Customer && m.hasCup() && !p.carriesBag && !m.moving &&
                          p.stowUmbrella() && !p.place.speed,
                      "Unseated terrace guest");
                unsigned i = (p.order - shop::firstGuest) % 2;
                pair |= 1u << i;
                talks[i] |= m.gesture > .32f;
                nods[i] |= m.nod > .31f;
                drinks[i] |= m.sip > .96f;
                auto cup = paris_walk::cupAt(p.hip(), m);
                for (int side : {0, 1}) {
                    auto limb = paris_walk::limbs(side, p.hip(), p.phase(), paris_walk::strideFor(p.seed),
                                                  p.slope(), false, m);
                    V hand(p.world(limb.hand));
                    check(!map.intersects(hand, V(p.world(limb.elbow)), V(.041)),
                          "Hand or sleeve clips the table");
                    if (side && m.sip >= .25f)
                        check(glm::distance(limb.hand, cup.center + paris_walk::cupHandle) < .00001f,
                              "Lost the coffee handle");
                    if (!tick) {
                        V sole(p.world(limb.ankle - .087f * U));
                        auto floor = map.below(sole + .1 * up, .2);
                        check(floor && std::abs(floor.point.y - sole.y) < .005, "Dangling feet");
                    }
                }
                if (!tick) {
                    V point(p.place.point);
                    auto chair = map.below(point + .6 * up, .32);
                    auto plate = map.below(V(p.world(paris_walk::saucerCup)), .17);
                    check(chair && std::abs(chair.point.y - point.y - .46) < .002, "Missing chair");
                    check(plate && std::abs(plate.point.y - point.y - .792) < .002, "Missing saucer");
                    unsigned reacted = 0;
                    paris_walk::Aircraft drone{p.place.point + 1.23f * U + 2.f * shop::into,
                                               -12.f * shop::into, true};
                    shop::visit(true, p.place.point, elapsed, .01f, drone, [&](const Person &q) {
                        reacted += q.seed == p.seed && q.place.manner.flinch > 0;
                    });
                    check(reacted == 1, "Missing terrace fly-by reaction");
                }
                if (tick % 20 == 0) {
                    for (F pt : {p.hip() + .2f * U, cup.center}) {
                        auto hit = streetContact(V(p.world(pt)), V(.01), elapsed, true, true, false, 1);
                        check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant" &&
                                  glm::length(hit.velocity) == 0.,
                              "Missing guest or cup contact");
                    }
                }
                ++poses;
            });
            check(pair == 3, "Missing conversation partner");
        }
        for (unsigned i : {0u, 1u})
            check(talks[i] && nods[i] && drinks[i], "Frozen terrace conversation");
    }
    std::cout << poses << " seated terrace poses\n";
}

static void meshes() {
    ParisActivity batch;
    for (int quality : {0, 1, 2}) {
        ParisMoment frame{shop::at(32.f, 6.f) + 5.f * U, shop::into, 11., F2(.66f, 0), quality, false};
        check(frame.hasLocalWalks(), "No local worker");
        batch.resetMeshes();
        batch.neighbourhood(frame);
        check(batch.local.walkers >= total + 4 && !batch.local.idx.empty(), "Missing shopping mesh");
        for (auto &v : batch.local.v)
            check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.n)), "Invalid shopper mesh");
    }
    for (unsigned i : {0u, shop::firstDeck}) {
        auto p = shop::customer(i, 8.);
        paris_walk::Aircraft aircraft{p.place.point + 1.65f * U + 2.f * shop::into, -12.f * shop::into, true};
        unsigned reactions = 0;
        shop::visit(true, p.place.point, 8., .1f, aircraft, [&](const Person &q) {
            if (q.place.manner.flinch > 0 && q.place.manner.shield <= 0)
                ++reactions;
        });
        check(reactions == 1, "No reaction in the covered aisle");
    }
}

int main() {
    const auto &map = perthMap(true);
    stores(map);
    shoppers(map);
    terraces(map);
    meshes();
}
