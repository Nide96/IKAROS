// CPU only. Exercise the scene, collision queries and replay without a window.
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iostream>
#include <map>
#include <set>
#include <string_view>

using namespace ik;
namespace mv = marais_vie;
namespace cw = city_walks;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static constexpr F eye{5310, 8, -180};
static constexpr float whole = 700.f;

static void paths() {
    unsigned first = 0, walkers = 0, bikes = 0;
    for (const auto &w : mv::ways) {
        const auto &c = w.route;
        check(c.first == first && c.count >= 2 && first + c.count <= std::size(mv::grades),
              "Invalid Marais profile range");
        check(std::abs(glm::length(c.axis) - 1.f) < .00001f, "Non-unit axis");
        const auto *levels = mv::grades + first;
        check(levels[0].station <= -100 * c.radius + .05f &&
                  levels[c.count - 1].station >= 100 * (c.length + c.radius) - .05f,
              "Turns outside the surveyed strip");
        for (unsigned j = 1; j < c.count; ++j)
            check(levels[j - 1].station < levels[j].station, "Non-increasing terrain samples");
        first += c.count;
        (w.activity == mv::Activity::Cycle ? bikes : walkers) += c.parties;
    }
    check(first == std::size(mv::grades) && walkers == 274 && bikes == 17, "Unexpected local population");
    check(!mv::near(false, eye, whole) && !mv::near(true, {4190, 10, -300}, mv::horizon),
          "Unexpected Marais dispatch in Perth or Les Halles");
}

static void contact(F at, V velocity, double t, bool bike = false) {
    auto h = streetContact(V(at), V(.041), t, true, true, false, 0);
    std::string_view expected = bike ? "Impact avec un cycliste" : "Impact avec un passant";
    check(h.cause && h.cause == expected, "Missing local contact");
    check(std::abs(glm::length(h.normal) - 1.) < .001 && glm::distance(h.velocity, velocity) < .001,
          "Contact velocity or normal disagrees with scene pose");
    if (bike) {
        auto off = streetContact(V(at), V(.041), t, true, false, false, 0);
        check(!off.cause, "Hidden bicycle still blocks the flight");
    }
}

static void patrol() {
    const auto &map = perthMap(true);
    const auto &roads = roadTraffic(true);
    std::map<unsigned, F> previous, first;
    std::set<unsigned> waiting, moving, children;
    std::set<unsigned> guides, listeners, photographers, visiting, strolling;
    unsigned checks = 0, customers = 0, photos = 0, nods = 0, windows = 0, bags = 0;
    float closest = 100.f;
    double gap = 0., ankleGap = 0.;
    unsigned planted = 0;
    for (int tick = 0; tick < 1200; ++tick) {
        const double seconds = tick * .1;
        std::map<unsigned, F> current;
        std::vector<F> positions;
        auto inspect = [&](unsigned id, F p, F dir, bool bike) {
            check(std::abs(glm::length(dir) - 1.f) < .0001f, "Invalid direction");
            if (tick)
                check(glm::distance(previous.at(id), p) < (bike ? .50f : .25f), "Abrupt position change");
            for (auto q : positions) {
                F d = p - q;
                const float d2 = glm::dot(d, d);
                if (d2 < closest * closest)
                    closest = sqrtf(d2);
                check(!bike || d2 > 2.25f, "Bicycle clearance");
            }
            positions.push_back(p);
            current.emplace(id, p);
            if (tick % 20)
                return;
            V o(p);
            auto surface = map.below(o + 2.35 * up, 3.8);
            gap = std::max(gap, std::abs(surface.point.y - o.y));
            check(surface.supports() && gap < .032, "Missing ground or floating actor");
            check(!map.intersects(o + .245 * up, o + 2.19 * up, V(.49, .15, .49)),
                  "Obstacle on a walking or cycling path");
            check(!furniture::blocked(true, o, .50) &&
                      !storefront::contact(true, o + up, V(.50, .91, .50)).cause &&
                      !roads.signalContact(o + up, V(.42, .78, .42)).cause,
                  "Street furniture on a path");
            check(!roads.vehicleContact(o + .82 * up, seconds, V(.42, .73, .42)).cause,
                  "Motor vehicle on a path");
            cafe::visit(
                true, p, 4.f, seconds,
                [&](const cafe::Table &table, unsigned vacant) {
                    check(!cafe::contact(table, o + .77 * up, V(.42, .72, .42), vacant).cause,
                          "Cafe furniture on a path");
                },
                [&](const auto &guest, double, unsigned, bool) {
                    check(glm::distance(p, guest.point) > .67f, "Clipping a cafe guest");
                });
            ++checks;
        };
        mv::visit(true, eye, seconds, whole, {}, [&](const mv::Way &w, const cw::Person &p) {
            const auto &q = p.place;
            const auto &m = q.manner;
            inspect(p.seed, q.point, q.forward, false);
            check(mv::near(true, q.point, .1f), "Pedestrian lost on a local query");
            if (p.role == cw::Role::Customer) {
                if (!tick)
                    ++customers;
                if (q.speed == 0.)
                    waiting.insert(p.seed);
                if (q.speed > .5)
                    moving.insert(p.seed);
            }
            if (w.activity == mv::Activity::Museum) {
                if (q.speed == 0.) {
                    visiting.insert(p.seed);
                    if (p.role == cw::Role::Guide && m.gesture > .55f)
                        guides.insert(p.seed);
                    if (p.role == cw::Role::Tourist && m.lookUp > .22f)
                        listeners.insert(p.seed);
                    if (p.role == cw::Role::Camera && m.photo > .96f)
                        photographers.insert(p.seed);
                } else if (q.speed > .5) {
                    check(m.photo == 0.f && !m.phone, "Museum visitor walks with camera or phone raised");
                    strolling.insert(p.seed);
                }
            }
            if (p.role == cw::Role::Youth) {
                children.insert(p.seed);
                check(p.scale() < .85f && p.scale() > .74f, "Incorrect stature");
                check(glm::distance(current.at(p.seed - mv::spacing), q.point) < 1.3f, "Separated family");
            }
            if (w.activity == mv::Activity::Gallery)
                check(p.stowUmbrella(), "Open umbrella in a gallery");
            if (p.carriesBag) {
                if (!tick)
                    ++bags;
                check(p.stowUmbrella() && m.gestureSide < 0 && p.shoppingBag().y > .29f,
                      "Occupied hand or bag scraping the pavement");
            }
            if (tick % 10 == 0) {
                for (int k = 0; k < 2; ++k) {
                    float t = p.phase() + k * .5f;
                    if (t - floorf(t) > paris_walk::gesture::stance)
                        continue;
                    auto limb = paris_walk::limbs(k, p.hip(), p.phase(), paris_walk::strideFor(p.seed),
                                                  p.slope(), false, m);
                    V sole = V(p.world(limb.ankle - .087f * U));
                    auto floor = map.below(sole + .31 * up, .62);
                    ankleGap = std::max(ankleGap, std::abs(sole.y - floor.point.y));
                    check(floor.supports() && ankleGap < .032, "Missing ground under planted foot");
                    ++planted;
                }
            }
            windows += w.activity == mv::Activity::Shop && m.moving < .01f && std::abs(m.gaze) > .44f;
            photos += m.photo > .96f;
            nods += m.nod > .48f;
            if (tick == 0 || tick == 507) {
                contact(p.world(p.hip() + .21f * U), cw::velocity(p), seconds);
                if (p.role == cw::Role::Camera)
                    contact(p.world(p.camera() + .056f * Z), cw::velocity(p), seconds);
                if (p.carriesBag)
                    contact(p.world(p.shoppingBag() + .052f * X), cw::velocity(p), seconds);
            }
        });
        check(current.size() == 274, "Pedestrian lost or duplicated");
        mv::bicycle(eye, seconds, whole,
                    [&](F p, F forward, F gradient, double, unsigned id, float, double speed) {
                        inspect(id, p, forward, true);
                        check(speed > .9 && speed < 4.85, "Cyclist speed");
                        for (double offset : {-.53, .53}) {
                            V patch = V(p) + offset * V(forward);
                            patch.y += offset * glm::dot(gradient, forward);
                            if (tick == 0 || tick == 507)
                                contact(F(patch + .34 * up), speed * V(forward), seconds, true);
                            if (tick % 10 == 0) {
                                auto road = map.below(patch + .25 * up, .5);
                                check(road.supports() && std::abs(road.point.y - patch.y) < .025,
                                      "Wheel detached from road");
                            }
                        }
                    });
        check(current.size() == 291, "Missing bicycle or seed collision");
        if (!tick)
            first = current;
        previous.swap(current);
    }
    check(closest > .64f, "Overlapping walkers");
    check(customers == 20 && waiting == moving && moving.size() == customers,
          "A queue does not stop and advance");
    check(guides.size() == 2 && listeners.size() == 3 && photographers.size() == 1 && visiting == strolling &&
              visiting.size() == 6,
          "Incomplete museum visit or missing photo stop");
    check(children.size() == 7 && photos && nods && windows && bags > 6, "Missing local behaviour");
    mv::visit(true, eye, 0., whole, {}, [&](const auto &, const auto &p) {
        check(first.at(p.seed) == p.place.point, "Pedestrian replay depends on previous clock");
    });
    mv::bicycle(eye, 0., whole, [&](F p, F, F, double, unsigned id, float, double) {
        check(first.at(id) == p, "Cycling replay depends on previous clock");
    });
    std::cout << checks << " clearances, " << planted << " foot plants, " << bags << " bags, closest centres "
              << closest << " m, largest ground error " << gap << " m, ankle gap " << ankleGap << " m\n";
}

static void meshes() {
    ParisActivity scene;
    for (F at : {F(5073, 10, -17), F(5241, 10, -35), F(5325, 10, -250), F(5299, 10, -641), F(5215, 10, 229),
                 F(5551, 10, 179), F(5431, 10, 261), F(5312, 11, -273), F(5332, 10, 12)}) {
        unsigned count = 0;
        for (int quality : {0, 2}) {
            scene.resetMeshes();
            ParisMoment frame{at, F(0), 19., F2(quality ? .6f : 0.f, 0), quality, false};
            frame.traffic = &roadTraffic(true);
            check(frame.hasLocalWalks(), "No local worker");
            scene.neighbourhood(frame);
            check(scene.local.walkers && !scene.local.idx.empty(), "Missing people in scene");
            if (quality)
                check(scene.local.walkers == count, "People pop with detail or rain");
            count = scene.local.walkers;
            if (mv::nearby(mv::lane, at, mv::horizon)) {
                scene.footTraffic(frame, false);
                auto withBikes = scene.crossings.idx.size();
                scene.crossings.idx.clear();
                scene.crossings.v.clear();
                frame.traffic = nullptr;
                scene.footTraffic(frame, false);
                check(withBikes > scene.crossings.idx.size(), "Missing cycling batch");
            }
            for (auto mesh : {&scene.local, &scene.crossings})
                for (auto &v : mesh->v)
                    check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.n)),
                          "Non-finite local geometry");
        }
    }
}

int main() {
    paths();
    patrol();
    meshes();
}
