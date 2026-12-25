// CPU-only. Exercise the exact clock consumed by both render paths, the
// street contact solver and replay, independent of the offline candidate filter.
#include "street_contacts.hpp"
#include "traffic_signs.hpp"
#include <numeric>
using namespace ik;
using namespace ik::traffic;
using Pose = ParisTraffic::Pose;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void controller() {
    Driver control{0., 5.5, 1.42, 16., false};
    auto at = [&](double t) { return control.motion(t, 0.); };
    check(at(-1.5).rate == 1. && at(-1.5).brake == 0.f, "Braking too early");
    check(at(0.).rate == .5 && at(0.).brake == 1.f, "Brake ramp");
    check(at(1.5).rate == 0. && at(5.5).rate == 0. && at(7.).rate == .5, "Stop and start");
    check(at(25.).delay == 0. && at(25.).rate == 1., "Never rejoined original circuit");
    // All distances below are body-centre distances on a straight road.
    double closest = 100.;
    bool queued = false;
    for (int i = -240; i <= 2400; ++i) {
        double t = i * .01;
        Motion a = at(t), b = control.motion(t - interval, interval);
        double separation = interval - a.delay + b.delay;
        closest = std::min(closest, separation);
        check(separation >= control.gap - 1.e-6, "Following distance");
        queued |= b.following && b.rate < .9 && b.brake > .1f;
        check(a.rate >= 0 && b.rate >= 0, "Backward movement in queue");
        double finite = 1. - (at(t + .0001).delay - at(t - .0001).delay) / .0002;
        check(abs(finite - a.rate) < .0001, "Incorrect simulated velocity");
    }
    check(queued && closest < 3., "No following response");
    control.yield = true;
    control.gap = 0.;
    check(at(-2.).rate == 1. && at(-2.).delay == 0., "Empty road blocked");
    control.gap = 2.;
    check(at(-2.).rate < .65 && at(-2.).brake > 0.f && at(1.).delay == 2., "Yield did not reserve a gap");
}

struct Stats {
    unsigned stop = 0, follow = 0, line = 0, yield = 0, walkers = 0, probes = 0;
    unsigned waves = 0, looks = 0;
    double minimumGap = 8., maximumGap = 0.;
};
static void approach(const ParisTraffic &net, const traffic::Site &s, const Approach &lane, Stats &stats) {
    const auto hit = net.signalContact(V(lane.post) + 1.55 * up, V(.12));
    check(hit.cause && hit.velocity == V(0), "Missing sign contact");
    if (s.rule == Rule::GiveWay) {
        double normalGap =
            wrap(.25 * lane.conflict - (.25 * lane.stop - lane.arrival) - s.b.arrival, interval);
        // A sparse delivery route occupies one out of N possible slots.
        // Exercise the first simultaneous reservation after two cycles.
        double offset = 32.;
        const unsigned periodA = net.headway(lane.route), periodB = net.headway(s.b.route);
        while (std::fmod(offset, periodA) != 0. ||
               std::remainder(offset + .25 * (double(lane.conflict) - lane.stop) + lane.arrival -
                                  normalGap - s.b.arrival, periodB) != 0.) {
            offset += interval;
            check(offset <= 32. + std::lcm(periodA, periodB), "No shared delivery slot");
        }
        double t = lane.arrival + offset;
        bool yielded = false;
        net.visit(lane.center, t, 24.f, [&](const Pose &p, float) {
            if (p.route == lane.route && p.rate < .999 && p.rate > 0.)
                yielded = true;
        });
        check(yielded && lane.gap > 0. && normalGap + lane.gap >= 3.64, "Missing priority gap");
        // Check the actual delayed position at both arrivals, including
        // the case where the secondary crosses the seam of its route.
        double target = .25 * lane.conflict;
        double mainTime = offset + target - (.25 * lane.stop - lane.arrival) - normalGap;
        auto atConflict = [&](const Approach &l, double time) {
            double nearest = 100.;
            net.visit(lane.center, time, 55.f, [&](const Pose &p, float) {
                double past = p.station - .25 * l.conflict;
                if (p.route == l.route && past >= 0.)
                    nearest = std::min(nearest, past);
            });
            return nearest;
        };
        check(atConflict(s.b, mainTime) < .001, "Through driver delayed");
        check(atConflict(lane, mainTime + normalGap) > .20, "Secondary did not slow");
        // Find the first sample on or beyond the line. A faster driver
        // can cover 1.42 / 64 clock seconds in one sample.
        double observed = 0.;
        for (int k = 0; k <= 320; ++k) {
            if (atConflict(lane, mainTime + k / 64.) < .024) {
                observed = k / 64.;
                break;
            }
        }
        check(observed >= 3. && observed < 4., "Secondary missed its slot");
        stats.minimumGap = std::min(observed, stats.minimumGap);
        stats.maximumGap = std::max(observed, stats.maximumGap);
        ++stats.yield;
        return;
    }
    // Query out of order, including beyond a circuit seam. The first
    // vehicle holds the same exact pose until the pedestrian has cleared.
    double release = lane.release + (s.emptySlot() == 2 ? 3 : 2) * period;
    const unsigned cycle = std::lcm(net.headway(lane.route), unsigned(period));
    if (cycle > period)
        release = lane.release + cycle;
    if (s.emptySlot() >= 0) {
        double free =
            lane.release + (4 + s.emptySlot()) * period - wrap(lane.release - lane.arrival, interval);
        bool passed = false;
        net.visit(lane.center, free, .01f, [&](const Pose &q, float) {
            passed |= q.route == lane.route && q.rate == 1. && !q.following;
        });
        check(passed, "Empty zebra still blocks traffic");
    }
    auto held = [&](double t) {
        Pose at{};
        int count = 0;
        net.visit(lane.center, t, .01f, [&](const Pose &q, float) {
            at = q;
            ++count;
        });
        check(count == 1 && at.route == lane.route && at.brake > .99f && at.rate == 0., "Missing full stop");
        auto contact = net.vehicleContact(V(at.position), t, V(.05));
        check(contact.cause && contact.velocity == V(0), "Velocity at stop");
        return at;
    };
    auto p = held(release - .1);
    auto q = held(release - .61);
    check(p.position == q.position && p.wheel == q.wheel && p.variant == q.variant, "Queue drift");
    ++stats.stop;
    bool started = false, following = false;
    net.visit(lane.center, release + 1., 4.f, [&](const Pose &car, float) {
        if (car.route == lane.route && car.variant == p.variant && car.rate > .3 && car.brake < .1f &&
            glm::dot(car.position - lane.center, lane.forward) > .12f)
            started = true;
    });
    check(started, "Car did not leave after release");
    unsigned entries = 0;
    for (unsigned k = 0; k < 16 * cycle; ++k) {
        double time = k / 16.;
        net.visit(lane.center, time, 34.f, [&](const Pose &car, float) {
            if (car.route != lane.route)
                return;
            following |= car.following && car.rate < .95 && car.brake > .05f;
            float d = glm::dot(car.position - lane.center, lane.forward);
            if (d < .25f || d > 1.3f || glm::distance(car.position, lane.center) > 1.5f)
                return;
            check(!s.lights() || lane.aspect(time, s.pedestrian()) != Aspect::Red, "Entered on red");
            ++entries;
        });
    }
    check(entries > 0, "No through traffic");
    stats.line += entries;
    stats.follow += following;
}

static void city(bool paris) {
    auto &net = roadTraffic(paris);
    std::array<unsigned, 4> count{};
    Stats stats;
    for (const auto &s : net.junctions()) {
        ++count[unsigned(s.rule)];
        s.signs([&](auto &lane) { approach(net, s, lane, stats); });
        if (s.rule == Rule::Junction) {
            for (int k = 0; k < 256; ++k) {
                auto a = s.a.aspect(k / 16., false), b = s.b.aspect(k / 16., false);
                check(a == Aspect::Red || b == Aspect::Red, "Conflicting lights");
            }
        }
        if (!s.pedestrian())
            continue;
        ++stats.walkers;
        for (int slot = 0; slot < 8; ++slot) {
            double t = s.crossingStart + period * (slot + 4);
            for (int k = 0; k <= 64; ++k) {
                double time = t + k * s.duration / 64.;
                check(!s.lights() || s.a.aspect(time, true) == Aspect::Red, "Walking into green traffic");
                s.walker(time, [&](const paris_walk::Place &person, double walk, unsigned seed, bool) {
                    check(person.speed >= 0 && person.speed < 1.8, "Bad crossing pace");
                    net.visit(person.point, time, 4.f, [&](const Pose &p, float) {
                        F d = person.point - p.position;
                        check(abs(glm::dot(d, p.axis)) >= 3.05f ||
                                  abs(glm::dot(d, glm::cross(p.axis, F(up)))) >= 1.8f,
                              "Pedestrian in vehicle envelope");
                    });
                    if (k == 8) {
                        net.crossings(
                            person.point, time, .05f, [&](const auto &other, double, unsigned id, bool) {
                                if (seed != id)
                                    return;
                                stats.looks += abs(other.manner.gaze - person.manner.gaze) > .12f;
                                stats.waves += other.manner.gesture > .15f;
                                check(!other.manner.phone && (person.speed > 0. || !other.manner.gesture),
                                      "Gesture without a crossing");
                            });
                    }
                    if (k == 32) {
                        bool waiting = slot % 4 == s.emptySlot();
                        check(waiting == (person.speed == 0.) && waiting == (person.yielding > 0),
                              "Walker lost the reservation");
                        bool found = false;
                        net.crossings(person.point, time, .05f,
                                      [&](const auto &q, double d, unsigned id, bool) {
                                          found |= id == seed && q.point == person.point && walk == d;
                                      });
                        check(found, "Crossing absent at culling edge");
                        auto hit =
                            streetContact(V(person.point) + 1.1 * up, V(.13), time, paris, false, false, 0);
                        check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant" &&
                                  glm::distance(hit.velocity, person.speed * V(person.forward)) < .001,
                              "Invisible or stale pedestrian contact");
                    }
                    ++stats.probes;
                });
            }
        }
    }
    for (auto k : count)
        check(k > 0, "Missing type of junction");
    check(stats.waves && stats.looks, "No interaction with approaching traffic");
    check(stats.follow > 0 && stats.stop > 0, "No queues");
    std::cout << (paris ? "Paris" : "Perth") << " junctions " << count[0] << " give-way " << count[1]
              << " walk lights " << count[2] << " zebras " << count[3] << " stops " << stats.stop
              << " followers " << stats.follow << " walkers " << stats.walkers << " crossing samples "
              << stats.probes << " waves " << stats.waves << " looks " << stats.looks << " line samples "
              << stats.line << " priority gaps " << stats.minimumGap << " to " << stats.maximumGap << " s\n";
}

int main() {
    // The local timetable has an 8 s base slot. Exercise its entire fallback
    // network. The independent corridor test follows the longer SUMO clocks.
    setenv("IKAROS_TRAFFIC","local",1);
    controller();
    city(true);
    city(false);
}
