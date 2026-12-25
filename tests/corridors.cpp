// CPU-only. Follow actual scene submissions, contacts and both directions
// of each connected circuit for a complete driver lap, including the seam.
#include "paris_life.hpp"
#include "street_contacts.hpp"
#include <iostream>

using namespace ik;
using namespace ik::traffic;
using Pose = ParisTraffic::Pose;

static double stamp = 0;
static void check(bool valid, const char *reason) {
    if (!valid)
        throw std::runtime_error(std::string(reason) + " at " + std::to_string(stamp) + "s");
}

static float margin(const Pose &p, F other, F heading, float halfLength, float halfWidth) {
    F d = other - p.position;
    F x = p.axis * F(1, 0, 1), y = heading * F(1, 0, 1);
    float c = abs(glm::dot(x, y)), s = abs(glm::dot(x, glm::cross(y, U)));
    auto on = [&](F axis, float l, float w, float a, float b) {
        return std::max(abs(glm::dot(d, axis)) - l - a * c - b * s,
                        abs(glm::dot(d, glm::cross(axis, U))) - w - b * c - a * s);
    };
    return std::max(on(x, 2.34f, 1.08f, halfLength, halfWidth), on(y, halfLength, halfWidth, 2.34f, 1.08f));
}

struct Camera {
    ParisActivity scene;
    size_t seen[2]{};
    void inspect(const ParisTraffic &net, const std::vector<Pose> &cars, F fixed, F aim, int quality) {
        // A fixed view of both signals and a moving FPV chase. Check only
        // actual in-frustum centres and test the renderer's two LOD buckets.
        for (int fpv : {0, 1}) {
            const auto &lead = cars.front();
            F eye = fpv ? lead.position + 2.55f * U - 6.f * lead.axis : fixed;
            F front = glm::normalize((fpv ? lead.position + 2.f * lead.axis : aim) - eye);
            F right = glm::normalize(glm::cross(front, U)), vertical = glm::cross(right, front);
            ParisMoment frame{eye, front, stamp, F2(0), quality, false, net.paris(), false, true, &net};
            scene.resetMeshes();
            scene.vehiclesAndBoats(frame, {});
            for (const auto &q : cars) {
                auto d = q.position - eye;
                float z = glm::dot(d, front);
                if (z <= 0 || abs(glm::dot(d, right)) > 1.28f * z || abs(glm::dot(d, vertical)) > .8f * z)
                    continue;
                unsigned count = 0;
                for (int lod : {0, 1})
                    for (const auto &vehicle : scene.groups[q.variant * 2 + lod])
                        count += F(vehicle.pivot) == q.position && F(vehicle.axis) == q.axis &&
                                 vehicle.pivot.w >= 0 && vehicle.axis.w == q.brake;
                check(count == 1, "Missing or duplicate in the camera");
                ++seen[fpv];
            }
        }
    }
};

static void independent(const ParisTraffic &net, const std::filesystem::path &root, unsigned witness) {
    ParisTraffic baseline(root / "traffic.ikt", !net.paris(), root / "junctions.ikj", {}, 0, Flow::Local);
    const auto &site = net.junctions()[witness];
    check(!site.path && !baseline.linked().active() &&
              net.junctions().size() == baseline.junctions().size() + 1,
          "Independent junctions changed");
    for (int k = 0; k < 256; ++k) {
        stamp = k * .25;
        auto sample = [&](const ParisTraffic &map) {
            std::vector<std::array<float, 7>> result;
            map.visit(site.a.center, 100. + stamp, 52.f, [&](const Pose &p, float) {
                if (p.route == site.a.route || (site.paired() && p.route == site.b.route))
                    result.push_back({p.position.x, p.position.y, p.position.z, p.wheel, p.brake,
                                      float(p.variant), float(p.rate)});
            });
            return result;
        };
        auto reference = sample(baseline);
        check(!reference.empty() && sample(net) == reference, "Witness trajectory changed");
    }
}

static void trial(bool paris, int hz) {
    stamp = 0.;
    const auto &net = roadTraffic(paris);
    const auto &plan = net.linked();
    check(plan.active() && plan.hasBike() == paris, "No connected network");
    const auto &a = net.junctions().at(plan.original), &b = net.junctions().back();
    const auto n = plan.drivers();
    check(plan.recordedDrivers() == (paris ? (plan.peak() ? 11u : 5u) : (plan.peak() ? 36u : 12u)),
          "Wrong SUMO archive size");
    check(n == (paris ? 1u : plan.recordedDrivers()), "Wrong active vehicle count");
    check(a.path && b.path && a.a.route == plan.route && b.a.route == plan.route && a.paired() == !paris &&
              b.paired() == !paris,
          "Disconnected lights");
    const std::filesystem::path root = paris ? "assets/paris" : "assets/perth";
    independent(net, root, paris ? 80 : 4);
    // An odd number of reservations reverses the pedestrian's direction
    // on the next period. Include the return for both kerbs, even where
    // the car identities already repeat after the first period.
    for (const traffic::Site *s : {&a, &b}) {
        F initial{}, previousPoint{};
        double previousWalk = 0.;
        int samples = int(2. * plan.period() * hz);
        for (int i = 0; i <= samples; ++i) {
            stamp = double(i) / hz;
            s->walker(stamp, [&](const auto &w, double distance, unsigned, bool) {
                if (i == 0)
                    initial = w.point;
                else {
                    check(glm::distance(previousPoint, w.point) < 1.9 / hz + .001, "Pedestrian seam");
                    check(distance >= previousWalk - .00001 && distance - previousWalk < 1.9 / hz + .001,
                          "Stride seam");
                }
                previousWalk = distance;
                previousPoint = w.point;
                if (i == samples)
                    check(glm::distance(initial, w.point) < .001f, "Missing return crossing");
                if (i <= int(plan.duration() * hz))
                    return;
                net.visit(w.point, stamp, 4.f, [&](const Pose &p, float) {
                    check(margin(p, w.point, w.forward, .46f, .46f) > 0, "Return walk conflict");
                });
                plan.bicycle(w.point, stamp, 2.f, [&](F p, auto...) {
                    check(glm::distance(p, w.point) > .85f, "Return bicycle conflict");
                });
            });
        }
    }
    F pivot = (a.a.center + b.a.center) * .5f;
    F fixed = a.a.center - 14.f * a.a.forward + U * 11.f;
    F center = paris ? F(4306, 10, -296) : F(891, 34, -3567);
    float reach = paris ? 62.f : 196.f;
    const int steps = int(hz * plan.duration());
    std::vector<Pose> first(n), previous(n), cars(n);
    std::vector<int> wait(n), prefix(n);
    int longest = 0, stops = 0, entries = 0, walks = 0, yields = 0, braking = 0;
    float carMargin = 1e6f, footMargin = 1e6f, bikeMargin = 1e6f, sideMargin = 1e6f, longestStep = 0;
    unsigned queues[2]{}, blocked[2]{};
    Camera camera;
    for (int frame = 0; frame <= steps; ++frame) {
        stamp = double(frame) / hz;
        uint64_t ids = 0;
        net.visit(center, stamp, reach, [&](const Pose &p, float) {
            if (p.route != plan.route)
                return;
            check(p.driver < n && !(ids & (1ull << p.driver)), "Duplicate driver");
            ids |= 1ull << p.driver;
            cars[p.driver] = p;
        });
        check(ids == (1ull << n) - 1, "Missing driver");
        if (!frame)
            first = cars;
        if (frame % std::max(1, hz / 60) == 0)
            camera.inspect(net, cars, fixed, pivot, frame % 3);
        for (unsigned id = 0; id < n; ++id) {
            const auto &p = cars[id];
            if (frame) {
                const auto &old = previous[id];
                float ds = glm::distance(old.position, p.position);
                longestStep = std::max(longestStep, ds);
                check(ds < 8.5 / hz + .001 && p.variant == old.variant &&
                          glm::dot(p.position - old.position, p.axis) > -.0008f,
                      "Driver popped or reversed");
                double spin = std::remainder(p.wheel - old.wheel, 2. * pi);
                check(abs(spin - ds / .32) < .062, "Wheel seam");
            }
            if (frame == steps) {
                const auto &q = first[id];
                check(glm::distance(p.position, q.position) < .001f && p.variant == q.variant &&
                          abs(p.rate - q.rate) < .00001,
                      "End of lap");
            } else if (p.rate < .025) {
                check(p.brake > .98f, "Stop lamp off");
                if (frame == 0 || !wait[id])
                    ++stops;
                if (prefix[id] == frame)
                    ++prefix[id];
                longest = std::max(longest, ++wait[id]);
            } else
                wait[id] = 0;
            braking += p.following && p.brake > .5f;
            if (frame % (hz / 4) == 0) {
                auto hit = net.vehicleContact(V(p.position), stamp, V(.04));
                check(hit.cause && glm::length(hit.velocity) < 8.6 &&
                          (p.rate > 0 || glm::length(hit.velocity) < .001),
                      "Lost contact velocity");
            }
            for (unsigned j = 0; j < id; ++j) {
                const auto &q = cars[j];
                F d = q.position - p.position;
                if (glm::dot(d, d) < 100)
                    carMargin = std::min(carMargin, margin(p, q.position, q.axis, 2.34f, 1.08f));
            }
        }
        for (unsigned side = 0; side < (paris ? 1u : 2u); ++side) {
            const auto &upstream = side ? b.b : a.a, &downstream = side ? a.b : b.a;
            double lo = .25 * upstream.stop, hi = .25 * downstream.stop;
            unsigned queue = 0;
            bool held = false;
            // Validate congestion in the complete SUMO archive, separately
            // from the single active delivery in the pedestrian precinct.
            for (unsigned j = 0; j < plan.recordedDrivers(); ++j) {
                const auto record = plan.driver(j, stamp);
                if (record.rate >= .025)
                    continue;
                double x = record.station;
                if (abs(x - lo) < .20)
                    held = true;
                else if (lo < hi ? (x > lo && x <= hi + .01) : (x > lo || x <= hi + .01))
                    ++queue;
                if (j >= n)
                    continue;
                const auto &p = cars[j];
                float ahead = glm::dot(p.position - upstream.center, upstream.forward);
                if (ahead > 1.f && ahead < 11.f && glm::distance(p.position, upstream.center) < 11.f)
                    check(glm::dot(p.axis, upstream.forward) < .6f, "Blocked exit");
            }
            queues[side] = std::max(queues[side], queue);
            blocked[side] += queue == (paris ? 8 : 16) && held;
        }

        std::array<F, 2> people{};
        int person = 0;
        for (const auto *s : {&a, &b}) {
            s->signs([&](const Approach &lane) {
                check((glm::dot(lane.post - lane.center, glm::cross(lane.forward, U)) > 0) == paris,
                      "Wrong driving side");
                for (unsigned j = 0; j < n; ++j) {
                    const auto &p = cars[j];
                    F d = p.position - lane.center;
                    if (glm::dot(d, d) > 36)
                        continue;
                    check(margin(p, lane.post, lane.forward, .20f, .20f) > 0, "Car against lamp");
                    double z = glm::dot(d, lane.forward);
                    if (frame && z > .61 &&
                        glm::dot(previous[j].position - lane.center, lane.forward) <= .61 &&
                        glm::dot(p.axis, lane.forward) > .85f &&
                        abs(glm::dot(d, glm::cross(lane.forward, U))) < 1.6f) {
                        ++entries;
                        check(lane.aspect(stamp, true) != Aspect::Red, "Ran a red light");
                    }
                }
            });
            s->walker(stamp, [&](const paris_walk::Place &p, double, unsigned seed, bool) {
                check(p.destination >= 0 && p.speed >= 0 && p.speed < 1.8, "Bad pavement intent");
                people[person++] = p.point;
                if (s->walkSignal(stamp)) {
                    check(s->a.aspect(stamp, true) == Aspect::Red &&
                              (!s->paired() || s->b.aspect(stamp, true) == Aspect::Red),
                          "Conflicting signal");
                    if (s->trip(stamp).age < 1. / hz)
                        ++walks;
                }
                for (const auto &q : cars)
                    footMargin = std::min(footMargin, margin(q, p.point, p.forward, .46f, .46f));
                if (frame % (hz / 2) == 0) {
                    bool found = false;
                    net.crossings(p.point, stamp, .01f, [&](const auto &w, double, unsigned id, bool) {
                        found |= seed == id && p.point == w.point;
                    });
                    auto hit = streetContact(V(p.point) + 1.08 * up, V(.12), stamp, paris, true, false, 0);
                    check(found && hit.cause && std::string_view(hit.cause) == "Impact avec un passant" &&
                              glm::distance(hit.velocity, V(p.forward) * p.speed) < .001,
                          "Walker contact mismatch");
                }
            });
        }
        check(person == 2, "Missing pedestrians");
        plan.bicycle(center, stamp, reach, [&](F p, F heading, F, double, unsigned id, float, double speed) {
            check(id == Corridor::rider && speed > 0 && speed < 6, "Bad cyclist");
            for (const auto &q : cars)
                bikeMargin = std::min(bikeMargin, margin(q, p, heading, 1.02f, .41f));
            for (auto w : people)
                sideMargin = std::min(sideMargin, glm::distance(p, w));
            for (const auto *s : {&a, &b}) {
                // Both turns intersect the cycleway. Probe the actual
                // crossing positions, independent of the pedestrian phase.
                F conflict = s == &a ? F(4316, 9, -266) : F(4338, 9, -325);
                if (glm::distance(p, conflict) < 2.9f) {
                    check(s->a.aspect(stamp, true) == Aspect::Red, "Missing bicycle priority");
                    ++yields;
                }
            }
            if (frame % (hz / 4) == 0) {
                auto hit =
                    streetContact(V(p) + 1.16 * up + .187 * V(heading), V(.115), stamp, true, true, false, 0);
                check(hit.cause && std::string_view(hit.cause) == "Impact avec un cycliste" &&
                          glm::distance(hit.velocity, speed * V(heading)) < .001,
                      "Bicycle contact mismatch");
            }
        });
        check(carMargin > 0 && footMargin > 0 && bikeMargin > 0 && sideMargin > .85f,
              "Car or crossing overlap");
        previous = cars;
    }
    for (unsigned i = 0; i < n; ++i)
        longest = std::max(longest, wait[i] + prefix[i]);
    check(entries == int(n) * (paris ? 2 : 4) && walks > 0 && (!paris || yields > 0), "Missing movement");
    check(longest < steps && stops && (n == 1 ? !braking : braking > 0) && camera.seen[0] && camera.seen[1],
          "Frozen convoy, phantom leader or camera");
    for (unsigned i = 0; i < (paris ? 1u : 2u); ++i)
        check(plan.peak() ? blocked[i] > 0 && queues[i] == (paris ? 8 : 16) : queues[i] < 4,
              "Missing peak or unexpected queue");
    std::cout << (paris ? "Paris" : "Perth") << " " << (plan.peak() ? "peak" : "calm") << " | " << hz
              << " Hz | " << n << " cars • " << plan.duration() << " s | recorded queue " << queues[0] << "/"
              << queues[1] << " • held " << double(blocked[0]) / hz << "/" << double(blocked[1]) / hz
              << " s | longest stop " << double(longest) / hz << " s | entries " << entries
              << " • red 0 • walks " << walks << " | clearance car " << carMargin << " walker " << footMargin;
    if (paris)
        std::cout << " rider " << bikeMargin << " rider-walker " << sideMargin;
    std::cout << " | fixed/FPV " << camera.seen[0] << "/" << camera.seen[1] << " | max step " << longestStep
              << " m" << std::endl;
}
int main(int argc, char **argv) {
    bool sweep = argc == 2 && std::string_view(argv[1]) == "--sweep";
    if (argc != 1 && !sweep)
        return 2;
    for (bool paris : {true, false})
        trial(paris, sweep ? 480 : 24);
}
