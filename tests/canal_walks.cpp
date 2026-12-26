// CPU only. Exercise local geometry, the scene worker and flight contacts.
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iostream>
#include <map>
#include <string_view>

using namespace ik;
namespace canal = ik::canal_walks;
namespace cw = ik::city_walks;
constexpr F centre{5500, 15, -1900};
constexpr float radius = 800.f;
constexpr unsigned total = 174;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void paths() {
    unsigned first = 0, count = 0;
    for (const auto &w : canal::ways) {
        const auto &c = w.route;
        check(c.first == first && c.count >= 2 && first + c.count <= std::size(canal::grades),
              "Invalid canal survey range");
        check(std::abs(glm::length(c.axis) - 1.f) < 1.e-5 && c.axis.y < 0 && std::abs(w.side) == 1,
              "Invalid bank axis");
        const auto *levels = canal::grades + first;
        check(levels[0].station <= -100 * c.radius + .05f &&
                  levels[c.count - 1].station >= 100 * (c.length + c.radius) - .05f,
              "Turn outside the surveyed towpath");
        for (unsigned j = 1; j < c.count; ++j)
            check(levels[j - 1].station < levels[j].station, "Unordered canal profile");
        check(!canal::nearBank(c, {5454.35f, 9.82f, -1764.35f}, 1.15f), "Path crosses Arletty takeoff");
        first += c.count;
        count += c.parties;
    }
    check(first == std::size(canal::grades) && count == total, "Unexpected canal population");
    check(!canal::near(false, centre, radius) && !canal::near(true, {4100, 10, -548}, radius) &&
              !canal::near(true, {5403, 240, -1831}, 140),
          "Unexpected canal dispatch");
    canal::visit(false, centre, 0., radius, {}, [](const auto &) { check(false, "Canal walks in Perth"); });
}

static void contact(F point, const cw::Person &p, double seconds) {
    auto h = streetContact(V(point), V(.041), seconds, true, true, false, 0);
    check(h.cause && std::string_view(h.cause) == "Impact avec un passant", "Missing canal contact");
    check(std::abs(glm::length(h.normal) - 1.) < .001 && glm::distance(h.velocity, cw::velocity(p)) < .001,
          "Contact velocity disagrees with canal pose");
}

static void patrol() {
    const auto &map = perthMap(true);
    const auto &roads = roadTraffic(true);
    std::map<unsigned, F> previous, first;
    unsigned checks = 0, planted = 0, photos = 0, gestures = 0, nods = 0, pauses = 0;
    double gap = 0., ankleGap = 0.;
    float closest = 100.f;
    for (int tick = 0; tick < 1200; ++tick) {
        double seconds = tick * .1;
        std::map<unsigned, F> current;
        canal::visit(true, centre, seconds, radius, {}, [&](const cw::Person &p) {
            const auto &q = p.place;
            const auto &m = q.manner;
            const F at = q.point;
            check(!tick || glm::distance(previous.at(p.seed), at) < .24f, "Discontinuous canal walk");
            check(std::abs(glm::length(q.forward) - 1.f) < 1.e-5 && std::isfinite(p.walk), "Invalid pose");
            check(canal::near(true, at, .02f), "Missed a nearby walker");
            for (const auto &[id, other] : current)
                closest = std::min(closest, glm::distance(at, other));
            current.emplace(p.seed, at);
            if (q.speed == 0. && q.yielding == 0.f) {
                unsigned i = (p.seed - canal::firstSeed) / canal::interval;
                const auto &w = canal::ways[i];
                auto axis = w.route.axis;
                F water(-axis.y, 0, axis.x);
                check(glm::dot(water, q.forward) * w.side > .78f, "Stopped with back to the canal");
                ++pauses;
                photos += p.role == cw::Role::Camera && m.photo > .96f;
                gestures += p.role == cw::Role::Guide && m.gesture > .6f;
            }
            nods += m.nod > .48f;
            if (tick == 0 || tick == 507) {
                contact(p.world(p.hip() + .21f * U), p, seconds);
                auto arm = paris_walk::limbs(1, p.hip(), p.phase(), paris_walk::strideFor(p.seed), p.slope(),
                                             false, m);
                contact(p.world(arm.elbow), p, seconds);
                if (p.role == cw::Role::Camera)
                    contact(p.world(p.camera() + .056f * Z), p, seconds);
                unsigned local = 0;
                canal::visit(true, at, seconds, .02f, {}, [&](const cw::Person &other) {
                    check(other.seed == p.seed && other.place.point == at && other.place.forward == q.forward,
                          "Camera selection changed the canal pose");
                    ++local;
                });
                check(local == 1, "Overlapping or missing local walker");
                paris_walk::Aircraft drone{at + 1.65f * U + 2.f * q.forward, -12.f * q.forward, true};
                canal::visit(true, at, seconds, .02f, drone, [&](const cw::Person &other) {
                    check(other.place.point == at && other.place.manner.flinch > .1f,
                          "Canal walker ignores approaching aircraft");
                });
            }
            if (tick % 10)
                return;
            V o(at);
            auto floor = map.below(o + 2.35 * up, 3.8);
            gap = std::max(gap, std::abs(floor.point.y - o.y));
            check(floor.supports() && gap < .022 && parisBoundary(o).gap > 1., "Off the canal bank");
            check(!map.intersects(o + .245 * up, o + 2.19 * up, V(.49, .15, .49)) &&
                      !furniture::blocked(true, o, .50) &&
                      !storefront::contact(true, o + up, V(.50, .91, .50)).cause &&
                      !roads.signalContact(o + up, V(.42, .78, .42)).cause,
                  "Obstruction on the canal bank");
            check(!roads.vehicleContact(o + .82 * up, seconds, V(.42, .73, .42)).cause,
                  "Vehicle on the towpath");
            auto other = [&](const auto &place, double, unsigned, bool) {
                check(glm::distance(place.point, at) > .67f, "Overlap with another local pedestrian");
            };
            roads.crossings(at, seconds, 2.f, other);
            voyageurs::visit(true, at, seconds, 2.f, other);
            paris_walk::visit(at, seconds, 2.f, false, other);
            promenade::visit(at, seconds, 2.f, other);
            roads.linked().bicycle(at, seconds, 2.f, [&](F point, auto...) {
                check(glm::distance(point, at) > .85f, "Bicycle on the walking path");
            });
            cafe::visit(
                true, at, 4.f, seconds,
                [&](const cafe::Table &table, unsigned vacant) {
                    check(!cafe::contact(table, o + .77 * up, V(.42, .72, .42), vacant).cause,
                          "Table on a walking path");
                },
                other);
            ++checks;
            for (int k = 0; k < 2; ++k) {
                float phase = p.phase() + k * .5f;
                if (phase - floorf(phase) > paris_walk::gesture::stance)
                    continue;
                auto leg = paris_walk::limbs(k, p.hip(), p.phase(), paris_walk::strideFor(p.seed), p.slope(),
                                             false, m);
                V sole(p.world(leg.ankle - .087f * U));
                auto ground = map.below(sole + .31 * up, .62);
                ankleGap = std::max(ankleGap, std::abs(sole.y - ground.point.y));
                check(ground.supports() && ankleGap < .032, "No ground under planted foot");
                ++planted;
            }
        });
        check(current.size() == total, "Missing walker or duplicated ID");
        if (!tick)
            first = current;
        previous.swap(current);
    }
    check(closest > .67f && gestures && nods && photos, "Overlapping walkers or missing interaction");
    canal::visit(true, centre, 0., radius, {}, [&](const cw::Person &p) {
        check(first.at(p.seed) == p.place.point, "Unstable canal replay");
    });
    std::cout << checks << " clearances, " << planted << " foot plants, closest centres " << closest
              << " m, largest ground error " << gap << " m, ankle gap " << ankleGap << " m, " << pauses
              << " samples facing the water\n";
}

static void meshes() {
    ParisActivity scene;
    for (F at : {F(5612, 10, -1415), F(5454.35, 9.82, -1764.35), F(5410, 15, -1831), F(5660, 22, -2440)})
        for (int quality : {0, 1, 2}) {
            scene.resetMeshes();
            ParisMoment frame{at, -Z, 11., F2(.66f, 0), quality, false};
            check(frame.hasLocalWalks(), "No local worker");
            scene.neighbourhood(frame);
            check(scene.local.walkers && !scene.local.idx.empty(), "No canal mesh");
            for (const auto &v : scene.local.v)
                check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.n)),
                      "Invalid canal mesh");
        }
}

int main() {
    paths();
    patrol();
    meshes();
}
