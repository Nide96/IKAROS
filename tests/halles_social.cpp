// Fixed-clock and collision tests only. No window and no GPU measurements.
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iostream>
#include <map>
#include <string_view>
#include <vector>

using namespace ik;
namespace hs = halles_social;
namespace pw = paris_walk;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static constexpr F eye{4200, 7, -315};

// Test the ankles on actual stair treads. A torso centre above a sloping
// line is not a suitable height reference for a discrete step.
static int stairs(const Perth &map, const pw::Place &p, double walk, unsigned seed) {
    int planted = 0;
    float phase = pw::phaseFor(walk, seed);
    F side = glm::cross(p.forward, U);
    F gradient{glm::dot(p.gradient, side), 0, glm::dot(p.gradient, p.forward)};
    for (int k = 0; k < 2; ++k) {
        float t = phase + k * .5f;
        if (t - floorf(t) > pw::gesture::stance)
            continue;
        auto leg =
            pw::limbs(k, pw::hipAt(phase, p.manner), phase, pw::strideFor(seed), gradient, false, p.manner);
        F sole = p.point + pw::scaleFor(seed) *
                               (leg.ankle.x * side + (leg.ankle.y - .087f) * U + leg.ankle.z * p.forward);
        auto surface = map.below(V(sole) + .3 * up, .58);
        check(surface && std::abs(sole.y - surface.point.y) < .025, "Ankle detached from stair tread");
        ++planted;
    }
    return planted;
}

static void checkWalks() {
    const auto &map = perthMap(true);
    std::map<unsigned, F> last, first;
    unsigned actors = 0;
    for (auto &w : hs::ways)
        actors += w.route.people;
    for (auto &f : hs::flights)
        actors += f.people;
    check(actors == 107 + 28, "Unexpected number of travellers");
    std::vector<F> forum;
    unsigned patio = 0, south = 0, balcony = 0;
    float otherRoutes = 100.f;
    float closest = 100.f;
    unsigned gestures = 0, replies = 0, stops = 0, planted = 0, checks = 0;
    for (int tick = 0; tick < 1200; ++tick) {
        double seconds = tick * .1;
        std::map<unsigned, F> current;
        forum.clear();
        hs::visit(true, eye, seconds, 480, [&](const pw::Place &p, double walk, unsigned seed, bool covered) {
            check(hs::near(true, p.point, .1f), "Missed walker when probing locally");
            if (tick)
                check(glm::distance(last.at(seed), p.point) < .29f, "Teleport or unstable clock");
            for (const auto &other : current)
                closest = std::min(closest, glm::distance(p.point, other.second));
            current.emplace(seed, p.point);
            const auto &m = p.manner;
            // The eight earlier circuits and three stair routes keep their IDs.
            if (seed >= hs::waySeed(8) && seed < hs::waySeed(11)) {
                forum.push_back(p.point);
                check(covered && !m.phone && p.point.y > 9.f, "Unexpected upper Forum pose");
                if (m.moving < .01f && p.yielding < .01f) {
                    check(m.gaze > .7f, "Shopper faces away from the railing or window");
                    if (seed < hs::waySeed(9))
                        patio += m.lookUp < -.4f;
                    else if (seed < hs::waySeed(10))
                        south += m.lookUp > 0 && m.gesture > .6f;
                    else {
                        check(std::abs(p.point.y - 14.09f) < .01f, "Balcony walker on wrong floor");
                        balcony += m.lookUp > 0 && m.gesture > .6f;
                    }
                }
            }
            gestures += m.gesture > .69f;
            replies += m.nod > .48f;
            stops += m.moving < .01f;
            if (tick == 0) {
                auto hit = streetContact(V(p.point) + 1.07 * up, V(.054), seconds, true, true, false, 0);
                check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant",
                      "Visible traveller has no pedestrian contact");
            }
            if (tick % 20)
                return;
            V o(p.point);
            bool stair = m.stairStride > 0;
            check(!furniture::blocked(true, o, .50), "Traveller overlaps furniture");
            check(stair ? !map.intersects(o + .56 * up, o + 2.24 * up, V(.34, .14, .34))
                        : !map.intersects(o + .25 * up, o + 2.25 * up, V(.50, .16, .50)),
                  "Traveller clips a wall or a rail");
            auto hit = map.below(o + 2.6 * up, 3.8);
            check(hit && std::abs(hit.point.y - o.y) < (stair ? .17 : .032), "Incorrect ground on route");
            ++checks;
            if (stair) {
                check(covered, "Open umbrella in an escalator aisle");
                if (glm::length(p.gradient) > .4f && o.y > 1.8 && o.y < 8.5 &&
                    (o.z < -440 || (o.y > 3.9 && o.y < 8.2)))
                    planted += stairs(map, p, walk, seed);
            }
        });
        check(current.size() == actors, "Actor lost or duplicate identity");
        check(forum.size() == 28, "Upper Forum identity lost");
        pw::visit({4160, 10, -540}, seconds, 75, false, [&](const auto &p, double, unsigned, bool) {
            for (auto v : forum)
                otherRoutes = std::min(otherRoutes, glm::distance(v, p.point));
        });
        if (!tick)
            first = current;
        last.swap(current);
    }
    check(closest > .64f && planted > 400, "Overlapping travellers or missing stair traversal");
    check(otherRoutes > .8f, "Upper Forum route crosses an existing pedestrian");
    check(patio && south && balcony, "Missing patio glances or shopping gestures");
    check(gestures && replies && stops, "Missing conversation or stops");
    hs::visit(true, eye, 0., 480, [&](const auto &p, double, unsigned seed, bool) {
        check(first.at(seed) == p.point, "Replay depends on previous clock");
    });
    std::cout << actors << " travellers, " << checks << " clearances, " << planted
              << " stair foot plants, closest centres " << closest << " m, existing walks " << otherRoutes
              << " m\n";
}

static void render() {
    check(!hs::near(false, eye, 500) && !hs::near(true, F(2911, 8, -841), 170),
          "Unexpected station dispatch");
    ParisActivity batch;
    for (auto at : {F(4171, 6, -530), F(4151, 10, -356), F(4192, 10, -54)}) {
        unsigned count = 0;
        for (int quality : {0, 2}) {
            batch.resetMeshes();
            batch.footTraffic(ParisMoment{at, F(0), 19., F2(0), quality, false}, true);
            auto &mesh = batch.passengers;
            check(mesh.walkers > 0 && !mesh.idx.empty(), "Station batch missing");
            if (quality)
                check(mesh.walkers == count, "Population pops with quality");
            count = mesh.walkers;
            for (auto &v : mesh.v)
                check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.n)),
                      "Invalid person mesh");
        }
    }
}

int main() {
    checkWalks();
    render();
}
