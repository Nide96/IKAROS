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
    std::array<unsigned, 7> stations{};
    for (const auto &g : voyageurs::groups()) {
        const auto &s = *g.line;
        check(s.platform && !s.parked(), "No real passenger platform");
        ++stations[unsigned(s.site)];
        auto car = s.car(0., g.car);
        for (int i = -25; i <= 25; ++i) {
            const unsigned member = g.flank(0) == (i < 0 ? -1 : 1) ? 0u : 1u;
            V p = g.waiting + car.axis * (car.sign * g.distance(member) * i / 25.);
            auto ground = map.below(p + .55 * up, 1.1);
            check(ground.supports(), "Unsupported passenger");
            worst = std::max(worst, std::abs(ground.point.y - p.y));
            check(!map.intersects(p + .211 * up, p + 2.01 * up, V(.47, .17, .47)),
                  "Platform path intersects the station");
            ++probes;
        }
    }
    for (unsigned i = 0; i < stations.size(); ++i)
        check((stations[i] > 0) == (i != unsigned(rail::Site::Aerial)),
              "Empty station or passenger on the viaduct");
    check(probes > 0 && worst < .01, "Passenger height drift");
    std::cout << probes << " platform samples, height error " << worst << " m\n";
}

// Probe the vertices actually drawn on each stock, including the low
// Bastille platforms on both sides of the curved section. A root-only
// test misses the trailing shoe on the upper end of a gangway.
static void thresholds() {
    Mesh mesh;
    unsigned samples = 0;
    double worst = 0.;
    for (const auto &g : voyageurs::groups()) {
        const auto &s = *g.line;
        if (g.car || g.door)
            continue;
        const auto q = rail::profile(s.stock);
        const auto car = s.car(0., g.car);
        const int side = car.sign * s.platform;
        for (int tick = 0; tick <= int(12. * s.dwell); ++tick) {
            double t = tick / 12. - s.phase;
            const auto motion = s.motion(t);
            for (unsigned j = 0; j < 2; ++j) {
                const auto p = voyageurs::sample(g, j, t, motion);
                const double x = side * car.local(V(p.body.point)).x;
                if (x > s.edge + .68 || x < q.width - .20)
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
                    const double floor = u <= q.width              ? q.floor
                                         : u <= rail::stepX(s, 1.) ? rail::stepHeight(s, 1., u)
                                                                   : rail::platformHeight(s);
                    gap = std::min(gap, local.y - floor);
                    if (u < q.width + .12) {
                        check(std::abs(local.z - q.door(car.cab, g.door)) < q.leaf - .081,
                              "Body intersects a grab pole");
                        check(local.y < .805 * q.top, "Head above the lintel");
                    }
                }
                worst = std::max(worst, std::abs(gap));
                ++samples;
            }
        }
    }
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
    check(routes == 3, "Missing departure platform at Gare de l'Est");
}

static void exchange() {
    const auto &groups = voyageurs::groups();
    const auto count = groups.size() * 2;
    std::vector<voyageurs::Sample> last(count), now(count);
    std::vector<unsigned> inbound(count), outbound(count);
    double end = 0., gap = 1.e6;
    for (const auto &service : rail::services())
        end = std::max(end, 2. * service.period());
    unsigned waiting = 0, phones = 0, riding = 0, walking = 0, contacts = 0, transfers = 0;
    constexpr double dt = .05;
    // Members change roles after each stop. Two complete periods exercise
    // both directions for every identity, including negative start times.
    for (int tick = -1; tick <= int(end / dt) + 1; ++tick) {
        const double t = tick * dt;
        size_t i = 0;
        for (const auto &g : groups) {
            const auto &s = *g.line;
            const auto motion = s.motion(t);
            const auto q = rail::profile(s.stock);
            const auto door = s.car(motion.start, g.car);
            for (unsigned j = 0; j < 2; ++j, ++i) {
                const auto sample = voyageurs::sample(g, j, t, motion);
                now[i] = sample;
                const auto &body = sample.body;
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
                    check(glm::length(delta / dt - mean) < .07, "Passenger position or velocity jumped");
                    check(prev.seed == sample.seed && glm::dot(body.forward, prev.body.forward) > .958f,
                          "Abrupt turn at station");
                    if (sample.aboard && prev.aboard)
                        check(std::abs(prev.walk - sample.walk) < .0001, "Gait clock follows wheel motion");
                    else
                        check(std::abs(sample.walk - prev.walk - horiz(delta)) < .0015,
                              "Foot slide on platform");
                    const auto previousDoor = s.car(s.motion(t - dt).start, g.car);
                    const double x0 =
                        previousDoor.local(V(prev.body.point)).x * s.platform * previousDoor.sign;
                    const V local = door.local(p);
                    const double x1 = local.x * s.platform * door.sign;
                    if ((x0 < q.width) != (x1 < q.width)) {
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
    check(first.size() == 2 * voyageurs::groups().size(), "Missing passenger");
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
int main() {
    platforms();
    thresholds();
    concourse();
    replay();
    exchange();
}
