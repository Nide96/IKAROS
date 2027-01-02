#include "impact.hpp"
#include "paris_walk.hpp"
#include "voyageurs.hpp"
#include <string_view>

using namespace ik;
static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}

// Sample the actual platform, not the station terrain below. Cover both
// directions from each doorway, including the paired routes at Bastille.
static void platforms() {
    const auto &map = perthMap(true);
    size_t probes = 0;
    double worst = 0.;
    std::array<unsigned, unsigned(rail::Site::Count)> stations{};
    std::array<unsigned, 4> platforms{};
    for (const auto &g : voyageurs::groups()) {
        const auto &s = *g.line;
        check(s.platform && !s.parked(), "No real passenger platform");
        ++stations[unsigned(s.site)];
        for (int stop = 0; stop <= int(g.shuttle()); ++stop) {
            const double start = stop ? s.travel() : 0.;
            auto car = s.car(start, g.car);
            if (g.shuttle())
                ++platforms[stop * 2 + (s.platform > 0)];
            for (int i = -25; i <= 25; ++i) {
                const unsigned member = g.flank(0) == (i < 0 ? -1 : 1) ? 0u : 1u;
                V p = g.queueCenter(start) + car.axis * (car.sign * g.distance(member) * i / 25.);
                auto ground = map.below(p + .55 * up, 1.1);
                check(ground.supports(), "Unsupported passenger");
                worst = std::max(worst, std::abs(ground.point.y - p.y));
                check(!map.intersects(p + .211 * up, p + 2.01 * up, V(.47, .17, .47)),
                      "Platform path intersects the station");
                ++probes;
            }
        }
    }
    for (auto groups : stations)
        check(groups > 0, "Empty station");
    for (auto groups : platforms)
        check(groups >= 7, "Empty or sparse platform on line 2");
    check(probes > 0 && worst < .01, "Passenger height drift");
    std::cout << probes << " platform samples, height error " << worst << " m\n";
}

// Probe the vertices actually drawn on each stock, including the low
// Bastille platforms on both sides of the curved section. A root-only
// test misses the trailing shoe on the upper end of a gangway.
static void thresholds() {
    Mesh mesh;
    unsigned samples = 0, line2 = 0;
    double worst = 0., line2Worst = 0.;
    for (const auto &g : voyageurs::groups()) {
        const auto &s = *g.line;
        if (!g.shuttle() && (g.car || g.door))
            continue;
        const auto q = rail::profile(s.stock);
        const double rate = g.shuttle() ? 30. : 12.;
        const double extent = s.edge + (g.shuttle() ? 1.53 : .68);
        for (int stop = 0; stop < (g.shuttle() ? 6 : 1); ++stop) {
            const auto car = s.car(stop % 2 ? s.travel() : 0., g.car);
            const int side = car.sign * s.platform;
            for (int tick = 0; tick <= int(rate * s.dwell); ++tick) {
                const double t = tick / rate - s.phase + stop * .5 * s.period();
                const auto motion = s.motion(t);
                for (unsigned j = 0; j < g.members(); ++j) {
                    const auto p = voyageurs::sample(g, j, t, motion);
                    const V root = car.local(V(p.body.point));
                    if (std::abs(root.z) > q.pitch)
                        continue;
                    const double x = side * root.x;
                    if (x > extent || x < q.width - .20)
                        continue;
                    check(motion.doors == 1., "Foot on a moving threshold");
                    mesh.v.clear();
                    mesh.idx.clear();
                    paris_walk::drawWalker(mesh, p.body.point, p.body, 6.f, p.walk, p.seed, 0, 2, true);
                    double gap = 1.e6;
                    for (const auto &vertex : mesh.v) {
                        if (vertex.mat == 5)
                            continue; // contact shadow
                        const auto local = car.local(V(vertex.p));
                        const double u = local.x * side;
                        double floor = u <= q.width              ? q.floor
                                       : u <= rail::stepX(s, 1.) ? rail::stepHeight(s, 1., u)
                                                                 : g.platformHeight();
                        if (g.shuttle() && u >= s.edge) {
                            // Include the raised strips from stations.py.
                            const double v = u - s.edge;
                            if (v <= .290)
                                floor = .924;
                            else if (v >= .475 && v <= .892)
                                floor = .932;
                            else if (v >= 1.031 && v <= 1.113)
                                floor = .922;
                        }
                        gap = std::min(gap, local.y - floor);
                        if (u < q.width + .12) {
                            check(std::abs(local.z - q.door(car.cab, g.door)) < q.leaf - .081,
                                  "Body intersects a grab pole");
                            check(local.y < .805 * q.top, "Head above the lintel");
                        }
                    }
                    if (g.shuttle()) {
                        ++line2;
                        line2Worst = std::max(line2Worst, std::abs(gap));
                    }
                    worst = std::max(worst, std::abs(gap));
                    ++samples;
                }
            }
        }
    }
    check(line2 && line2Worst < .03, "Shoe through line 2 platform or floating passenger");
    std::cout << line2 << " line 2 threshold meshes, maximum sole offset " << line2Worst << " m\n";
    check(samples && worst < .06, "Shoe through threshold or floating passenger");
    std::cout << samples << " threshold meshes, maximum sole offset " << worst << " m\n";
}

static void impact(const voyageurs::Sample &sample, double t) {
    auto hit = streetContact(V(sample.body.point) + up, V(.05), t, true, true, false, 0);
    check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant" &&
              glm::distance(hit.velocity, sample.velocity) < .001,
          "Passenger velocity or collision lost at a door");
}

static void concourse() {
    unsigned routes = 0;
    for (const auto &g : voyageurs::groups()) {
        const auto &s = *g.line;
        if (s.site != rail::Site::Est || g.car || g.door != 1)
            continue;
        ++routes;
        check(g.toExit(0) != g.toExit(1), "Both passengers in the exit lane");
        const unsigned j = g.toExit(0) ? 0 : 1;
        const voyageurs::Exchange e(g, j);
        const double start = j * s.period() - s.phase;
        const double arrival = start + e.out + e.alight.duration();
        const double back = start + e.lineUp;
        check(arrival > 0. && arrival < 120. && back > arrival + 5., "Missing exit in the pilot flight");
        auto at = [&](double t) { return voyageurs::sample(g, j, t, s.motion(t)); };
        auto p = at(arrival + 1.);
        const double distance = glm::dot(g.waiting - V(p.body.point), s.direction);
        // The hall is at local y = 136 in the station plan. The usable
        // track starts at 130. The passenger should reach the last 1.5 m.
        const double gap = glm::dot(V(p.body.point) - s.origin, s.direction) + 6.;
        check(!p.aboard && !p.body.speed && distance > 10. && gap > 1. && gap < 1.5 &&
                  glm::dot(V(p.body.forward), s.direction) < -.999,
              "Passenger failed to reach the concourse");
        check(glm::dot(at(arrival - 1.).velocity, s.direction) < -1. &&
                  glm::dot(at(back + 1.).velocity, s.direction) > 1.,
              "Missing approach to the hall or return to the queue");
        for (double t : {back + 1., arrival, arrival + 1., start + e.out + 3., arrival + 1.}) {
            const auto pose = at(t);
            unsigned visible = 0;
            voyageurs::visit(
                true, pose.body.point, t, .01f,
                [&](auto body, double walk, unsigned seed, bool, V velocity) {
                    check(seed == p.seed && body.point == pose.body.point && velocity == pose.velocity &&
                              walk == pose.walk,
                          "Exit changed between rendering and contact");
                    ++visible;
                },
                true);
            check(visible == 1, "Exit passenger culled or duplicated");
            impact(pose, t);
        }
        std::cout << "Est " << p.seed << ", arrival at " << arrival << " s after " << distance
                  << " m along the platform, return at " << back << " s\n";
    }
    check(routes == 5, "Missing departure platform at Gare de l'Est");
}

// Look through the same culling path used for an exterior camera at each
// door. Sample six successive stops so every identity visits both ends.
static void shuttle() {
    unsigned stops = 0;
    for (const auto &g : voyageurs::groups()) {
        if (!g.shuttle())
            continue;
        const auto &s = *g.line;
        check(g.members() == 3, "Missing shuttle passenger");
        const auto profile = rail::profile(s.stock);
        for (int leg = 0; leg < 6; ++leg) {
            const double start = leg * .5 * s.period() - s.phase;
            const double stop = leg % 2 ? s.travel() : 0.;
            const auto car = s.car(stop, g.car);
            const auto eye = F(g.queueCenter(stop));
            for (double offset : {-25., 6., 25.}) {
                const double t = start + offset;
                unsigned seen = 0;
                voyageurs::visit(
                    true, eye, t, 5.f,
                    [&](const auto &p, double, unsigned seed, bool covered) {
                        if (seed != g.id(0) && seed != g.id(1) && seed != g.id(2))
                            return;
                        ++seen;
                        auto local = car.local(V(p.point));
                        const double fromEdge = local.x * s.platform * car.sign - s.edge;
                        check(covered && fromEdge > 1.1 &&
                                  std::abs(local.z - profile.door(car.cab, g.door)) <= g.reach + .001,
                              "Shuttle passenger on the platform edge or at the wrong door");
                    },
                    true);
                check(seen == (offset == 6. ? 2 : 1), "Empty or duplicated shuttle queue");
            }
            ++stops;
        }
    }
    check(stops == 90, "Missing shuttle door");
    std::cout << stops << " line 2 door exchanges checked at both stations\n";
}

static size_t passengerCount() {
    size_t count = 0;
    for (const auto &g : voyageurs::groups())
        count += g.members();
    return count;
}

static void exchange() {
    const auto &groups = voyageurs::groups();
    const auto count = passengerCount();
    std::vector<voyageurs::Sample> last(count), now(count);
    std::vector<unsigned> inbound(count), outbound(count);
    double end = 0., gap = 1.e6;
    for (const auto &service : rail::services())
        end = std::max(end, (service.stock == rail::Stock::M2 ? 3. : 2.) * service.period());
    unsigned waiting = 0, phones = 0, riding = 0, walking = 0, contacts = 0, transfers = 0;
    constexpr double dt = .05;
    // A shuttle passenger changes ends after three legs. Six legs exercise
    // both directions for every identity, including negative start times.
    for (int tick = -1; tick <= int(end / dt) + 1; ++tick) {
        const double t = tick * dt;
        size_t i = 0;
        for (const auto &g : groups) {
            const auto &s = *g.line;
            const auto motion = s.motion(t);
            const auto q = rail::profile(s.stock);
            const auto door = s.car(motion.start, g.car);
            for (unsigned j = 0; j < g.members(); ++j, ++i) {
                const auto sample = voyageurs::sample(g, j, t, motion);
                now[i] = sample;
                const auto &body = sample.body;
                check(body.manner.metroPassenger == g.shuttle(), "Hand detail outside the M2");
                if (!body.manner.phone)
                    check(body.manner.gesture < .11f, "Empty hand raised towards the train");
                else if (body.manner.gesture > .85f)
                    ++phones;
                V p(body.point);
                check(voyageurs::near(true, body.point, .1f), "Missed a passenger on the station boundary");
                check(!rail::contact(p + up, V(.343, .651, .343), t).cause,
                      "Passenger collides with train wall or moving door");
                check(std::abs(glm::length(body.forward) - 1.f) < .001f, "Invalid heading");
                check(body.speed >= 0. && body.speed < 1.6, "Unsafe platform speed");
                if (body.speed > .3)
                    ++walking;
                else if (sample.aboard && std::abs(motion.speed) > .5) {
                    check(!body.speed && !body.manner.moving, "Walking in place on moving train");
                    ++riding;
                } else if (!sample.aboard && !body.speed && std::abs(body.manner.weight) > .1f)
                    ++waiting;
                const auto &prev = last[i];
                if (tick >= 0) {
                    const V delta = p - V(prev.body.point);
                    const V mean = .5 * (sample.velocity + prev.velocity);
                    const auto previousDoor = s.car(s.motion(t - dt).start, g.car);
                    const V local = door.local(p), lastLocal = previousDoor.local(V(prev.body.point));
                    if (g.shuttle() && sample.aboard && prev.aboard) {
                        // The surveyed track has piecewise linear bends. At a knot
                        // the two endpoint velocities cannot predict the chord.
                        // Verify the exact rigid pose and velocity in the car.
                        check(glm::distance(local, lastLocal) < .001 &&
                                  glm::distance(sample.velocity, rail::velocity(s, motion, g.car, local)) <
                                      .001,
                              "Passenger slipped inside a moving shuttle");
                    } else
                        check(glm::length(delta / dt - mean) < .07, "Passenger position or velocity jumped");
                    check(prev.seed == sample.seed && glm::dot(body.forward, prev.body.forward) > .958f,
                          "Abrupt turn at station");
                    if (sample.aboard && prev.aboard)
                        check(std::abs(prev.walk - sample.walk) < .0001, "Gait clock follows wheel motion");
                    else
                        check(std::abs(sample.walk - prev.walk - horiz(delta)) < .0015,
                              "Foot slide on platform");
                    const double x0 = lastLocal.x * s.platform * previousDoor.sign;
                    const double x1 = local.x * s.platform * door.sign;
                    if ((x0 < q.width) != (x1 < q.width) && (!g.shuttle() || std::abs(local.z) < q.pitch)) {
                        check(motion.doors == 1. && motion.speed == 0. &&
                                  std::abs(local.z - q.door(door.cab, g.door)) < .001,
                              "Crossing outside a fully open doorway");
                        ++(x1 < q.width ? inbound[i] : outbound[i]);
                        ++transfers;
                        impact(sample, t);
                        ++contacts;
                    }
                }
                if (tick % 40 == 0) {
                    impact(sample, t);
                    ++contacts;
                }
                for (size_t other = 0; other < i; ++other) {
                    const F d = body.point - now[other].body.point;
                    gap = std::min(gap, double(glm::dot(d, d)));
                    if (tick == 0)
                        check(sample.seed != now[other].seed, "Duplicate passenger");
                }
            }
        }
        check(i == count, "Passenger count changed");
        std::swap(last, now);
    }
    for (size_t i = 0; i < count; ++i)
        check(inbound[i] && outbound[i], "Incomplete exchange");
    check(waiting && phones && walking && riding && gap > 1., "Missing activity or overlapping passengers");
    std::cout << count << " passengers, " << transfers << " crossings, " << contacts << " contacts, "
              << std::sqrt(gap) << " m minimum separation\n";
}

static void replay() {
    check(!voyageurs::near(true, F(2911, 8, -841), 170.f), "Station check runs at Rivoli");
    voyageurs::visit(false, F(0), 8., 12000.f, [](auto, double, unsigned, bool) {
        throw std::runtime_error("Paris travellers on another map");
    });
    auto at = [](double t, bool exterior) {
        std::vector<voyageurs::Sample> poses;
        voyageurs::visit(
            true, F(0), t, 12000.f,
            [&](auto p, double walk, unsigned seed, bool covered, V velocity) {
                check(covered, "Umbrella on a covered platform");
                poses.push_back({p, walk, seed, velocity, false});
            },
            exterior);
        return poses;
    };
    auto first = at(3.2, false);
    check(first.size() == passengerCount(), "Missing passenger");
    check(at(17.5, true).size() < first.size(), "Closed coaches charged to exterior view");
    auto second = at(3.2, false);
    check(first.size() == second.size(), "Population depends on playback order");
    for (size_t i = 0; i < first.size(); ++i) {
        const auto &p = first[i], &q = second[i];
        check(p.body.point == q.body.point && p.body.forward == q.body.forward && p.seed == q.seed &&
                  p.walk == q.walk && p.velocity == q.velocity && p.body.manner.gaze == q.body.manner.gaze,
              "Station depends on playback order");
    }
}
// Replay a stationary wait at 60 Hz. Keep checking both the gaze and the
// gesture in the quiet interval between the departing and returning shuttles.
static void passengerAttention() {
    unsigned waiting = 0, checking = 0, stepping = 0;
    for (const auto &g : voyageurs::groups()) {
        if (!g.shuttle())
            continue;
        const auto &s = *g.line;
        for (unsigned j = 0; j < g.members(); ++j) {
            const auto time = -s.phase - .5 * j * s.period();
            auto at = [&](double t) {
                return voyageurs::sample(g, j, t + time, s.motion(t + time)).body;
            };
            const auto start = at(39.);
            auto previous = start.manner;
            float lo = 1.f, hi = 0.f;
            for (int tick = 0; tick <= 1200; ++tick) {
                auto p = at(39. + tick / 60.);
                check(p.point == start.point && !p.speed, "Foot drift while checking a phone");
                const auto &m = p.manner;
                check(std::abs(m.gaze - previous.gaze) < .04f &&
                      std::abs(m.gesture - previous.gesture) < .04f, "Pop in passenger attention");
                lo = std::min(lo, m.gesture);
                hi = std::max(hi, m.gesture);
                previous = m;
            }
            if (previous.phone) {
                check(lo < .1f && hi > .95f, "Phone never lowered or never checked");
                ++checking;
            }
            ++waiting;

            const voyageurs::Exchange x(g, j);
            const double gap = rail::profile(s.stock).width - g.inside();
            const auto crossing = at(x.out + gap / x.alight.pace + .5 * x.alight.ramp);
            const auto neutral = paris_walk::manner(g.id(j), crossing.manner.seconds, crossing.speed / 1.19);
            check(crossing.manner.lookUp < neutral.lookUp - .11f, "Passenger missed the step");
            ++stepping;
        }
    }
    check(stepping == 45 && waiting == 45 && checking > 0 && checking < waiting, "Missing M2 gestures");
    std::cout << waiting << " passengers watch the gap, " << checking << " check a phone between trains\n";
}

// Compare the real edge of the phone at both detail levels through the
// complete wrist turn. Validate the mirrored arms in body space first.
static void passengerHands() {
    using namespace paris_walk;
    Mesh fine, medium;
    Dress hand{fine, F(0), -X, U, Z, 1.f}, distant{medium, F(0), -X, U, Z, 1.f};
    Manner pose{};
    const F arm = glm::normalize(.31f * Z - U);
    hand.relaxedHand(F(0), arm, 1.f, ivory);
    distant.relaxedHand(F(0), arm, -1.f, ivory);
    check(fine.v.size() == medium.v.size() && fine.v.size() <= 80, "Excessive finger mesh");
    float reach = 0.f;
    for (const auto &v : fine.v) {
        check(std::abs(glm::length(v.n) - 1.f) < .001f, "Invalid palm normal");
        reach = std::max(reach, glm::dot(v.p, arm));
        check(std::any_of(medium.v.begin(), medium.v.end(),
                          [&](const Vertex &other) {
                              return glm::distance(other.p, F(-v.p.x, v.p.y, v.p.z)) < .0001f;
                          }),
              "Hands are not mirror images");
    }
    check(reach > .12f && reach < .14f, "Unexpected fingertip reach");
    pose.metroPassenger = pose.phone = true;
    std::vector<Vertex> previous;
    for (int tick = 0; tick <= 120; ++tick) {
        pose.gesture = float(tick) / 120.f;
        pose.emphasis = sinf(6.f * pose.gesture);
        fine.v.clear();
        fine.idx.clear();
        medium.v.clear();
        medium.idx.clear();
        hand.metroPhone(F(0), pose, ivory, true);
        distant.metroPhone(F(0), pose, ivory, false);
        check(medium.v.size() == 24 && fine.v.size() <= 144 && fine.v.size() > medium.v.size(),
              "Excessive phone mesh or missing grip");
        for (size_t i = 0; i < medium.v.size(); ++i)
            check(fine.v[i].p == medium.v[i].p, "Phone jumps at the detail transition");
        // Project flesh vertices onto the actual case frame to check both
        // sides, regardless of tilt, turn, or the position of the thumb.
        // Mesh::box emits two quads per axis. The first box is the case,
        // followed by the glass and then the hand.
        const F side = -medium.v[4].n, up = medium.v[12].n, rear = medium.v[20].n;
        F center(0);
        for (auto v : medium.v)
            center += v.p / float(medium.v.size());
        bool thumb = false, fingers = false;
        for (size_t i = 0; i < fine.v.size(); ++i) {
            const auto v = fine.v[i];
            check(std::abs(glm::length(v.n) - 1.f) < .001f && glm::length(v.p) < .146f,
                  "Invalid grip geometry");
            if (tick)
                check(glm::distance(previous.at(i).p, v.p) < .002f, "Discontinuous phone motion");
            if (i < 2 * medium.v.size())
                continue;
            const F d = v.p - center;
            if (std::abs(glm::dot(d, side)) < .030f && std::abs(glm::dot(d, up)) < .058f) {
                const float depth = glm::dot(d, rear);
                check(depth < -.010f || depth > .005f, "Finger penetrates the device");
                thumb |= std::abs(depth + .0115f) < .001f;
                fingers |= std::abs(depth - .007f) < .001f;
            }
        }
        check(thumb && fingers, "Phone detached from the hand");
        previous = fine.v;
    }
}

int main() {
    passengerHands();
    passengerAttention();
    platforms();
    thresholds();
    concourse();
    shuttle();
    replay();
    exchange();
}
