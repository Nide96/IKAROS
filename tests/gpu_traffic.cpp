#include "paris_life.hpp"
#include "gpu/rail_visibility.hpp"
#include "gpu/lighting.hpp"
#include <iostream>

using namespace ik;
using Pose = ParisTraffic::Pose;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}
constexpr F rivoli(2911.326, 8, -841.765), along(.89396337, 0, .44814004), across(.44814004, 0, -.89396337);

static void fleet(const ParisTraffic &net) {
    unsigned moving = 0, parking = 0;
    std::array<unsigned, ParisActivity::vehicles> kinds{};
    net.visit(F(2048, 0, 0), 7.314, 5000, [&](const Pose &p, float) {
        check(std::abs(glm::length(F2(p.axis.x, p.axis.z)) - 1.f) < .001f, "Unnormalised heading");
        check(p.brake >= 0 && p.brake <= 1, "Brake signal");
        check(net.hit(V(p.position), 7.314, .15), "No contact at pivot");
        check(!net.hit(V(p.position) + 2. * up, 7.314, .15), "Phantom contact above roof");
        ++kinds.at(p.variant);
        if (p.parked) {
            check(p.wheel == 0 && p.brake == 0, "Parked car running");
            ++parking;
        } else
            ++moving;
    });
    check(net.moving() == moving && net.parked() == parking, "Cell overlap or missing vehicle");
    check(net.circuits() >= 800 && parking > 4000 && moving > 8000, "Truncated network");
    for (int id = 0; id < 17; ++id)
        check(bool(kinds[id]) == (id != 12 && id != 13), "Unexpected livery or boat");
    check(kinds[ParisActivity::touring] == 1, "The Paris 2 CV must be unique");
    std::cout << net.circuits() << " circuits / " << moving << " moving / " << parking << " parked\n";
}

// Check the actual interpolated vehicle boxes against other traffic and
// parked cars, independently of the Python scheduler and its safety margins.
static void junctions(const ParisTraffic &net, F center, float radius, int hz) {
    for (int step = 0; step < 16 * hz; ++step) {
        const double time = double(step) / hz;
        net.visit(center, time, radius, [&](const Pose &p, float) {
            if (p.parked)
                return;
            unsigned self = 0;
            net.visit(p.position, time, 5.2f, [&](const Pose &q, float) {
                F delta = q.position - p.position;
                if (delta == F(0)) {
                    ++self;
                    return;
                }
                F x = p.axis * F(1, 0, 1), y = q.axis * F(1, 0, 1);
                float co = abs(glm::dot(x, y)), si = abs(glm::dot(x, glm::cross(y, U)));
                auto separated = [&](F axis) {
                    return abs(glm::dot(delta, axis)) >= 2.24f * (1.f + co) + .99f * si ||
                           abs(glm::dot(delta, glm::cross(axis, U))) >= .99f * (1.f + co) + 2.24f * si;
                };
                check(separated(x) || separated(y), "Overlapping traffic");
            });
            check(self == 1, "Duplicate position");
        });
    }
}

// Check all phases in both halves of a complete traffic-light cycle.
// Cover both sides of each 128 m cell boundary and the end of the circuit.
static void continuity(const ParisTraffic &net) {
    for (int step = 0; step <= 256; ++step) {
        double t = step / 16.;
        unsigned count = 0, tall = 0;
        net.visit(rivoli, t, 420, [&](const Pose &p, float) {
            F d = p.position - rivoli;
            float s = glm::dot(d, along);
            if (std::abs(s) > 390.f || std::abs(glm::dot(d, across) + 4.68f) > .65f)
                return;
            check(!p.parked && p.variant >= 14 && glm::dot(p.axis, along) < -.995f,
                  "Wrong vehicle or direction on Rivoli");
            ++count;
            tall += p.tall();
            V normal{};
            check(net.hit(V(p.position) + up, t, .05, &normal) == p.tall(), "Roof height");
            if (p.tall())
                check(normal.y > .98, "Roof normal");
            int next = 0;
            net.visit(p.position, t + .05, .9f, [&](const Pose &q, float) {
                check(q.variant == p.variant, "Livery changed across section");
                float travel = glm::dot(q.position - p.position, p.axis);
                double roll = std::remainder(q.wheel - p.wheel, 2 * pi);
                check(travel >= -.0005f && abs(roll * (p.deuche ? .317 : .32) - travel) < .02, "Wheel motion on Rivoli");
                if (p.rate == 0. && q.rate == 0.)
                    check(q.position == p.position && q.wheel == p.wheel && p.brake == 1.f,
                          "Rolling while stopped on Rivoli");
                ++next;
            });
            check(next == 1, "Unexpected discontinuity");
        });
        check(count >= 12 && tall >= 6 && count > tall, "Gap on the Tuileries corridor");
    }
}
static void snapshot(const ParisTraffic &net) {
    const auto &metro = perthMap(true).metro;
    ParisMoment frame{rivoli + 6.f * U,    -along, 11., F2(0, 1), 2, false, true, false, true, &net,
                      &metro.lampPositions};
    ParisActivity scene;
    scene.update(frame, metro.cars);
    auto first = scene.stats;
    check(first.cars > 0 && first.vans > 0 && first.festive > 0, "Missing street activity");
    frame.lamps = nullptr;
    frame.quality = 0;
    scene.update(frame, metro.cars);
    check(scene.stats.cars == first.cars && scene.stats.vans == first.vans && !scene.stats.festive,
          "Density depends on decoration or budget");
    for (const auto &q : scene.nearby)
        check(net.hit(V(q.position), frame.elapsed, .15), "Lights and physics out of sync");
    frame.traffic = nullptr;
    scene.update(frame, metro.cars);
    check(scene.stats.cars == first.cars && scene.stats.vans == first.vans && !scene.nearby.empty(),
          "Changing the scenery profile switched traffic networks");
    frame.eye = F(15000, 0, 0);
    scene.update(frame, metro.cars);
    check(!scene.stats.cars && !scene.stats.vans && scene.nearby.empty(), "Stale activity");
}
// Rendering detail must never select a different population. Compare the
// complete poses across near/far model buckets and the standard city profile.
static void profiles(bool paris) {
    const auto &metro = perthMap(paris).metro;
    F eye = paris ? rivoli : F(1976, 24, -523);
    F view = paris ? F(-.89, 0, -.45) : F(-.89, 0, .45);
    ParisMoment frame{eye, view, 11., F2(0), 2, false, paris, false, true, paris ? &parisTraffic() : nullptr};
    ParisActivity scene;
    using Entry = std::array<float, 9>;
    std::vector<Entry> reference;
    unsigned fading = 0;
    for (int quality : {2, 0, 1, 2}) {
        frame.quality = quality;
        scene.update(frame, metro.cars);
        std::vector<Entry> current;
        for (int id = 0; id < 2 * scene.vehicles; ++id) {
            if (id / 2 == 12 || id / 2 == 13)
                continue;
            for (const auto &actor : scene.groups[id]) {
                auto p = actor.pivot, a = actor.axis;
                current.push_back({float(id / 2), p.x, p.y, p.z, p.w, a.x, a.y, a.z, a.w});
                float d = glm::distance(eye, F(p));
                if (d > scene.fadeStart) {
                    check(p.w < 0 && abs(p.w + sm(scene.fadeStart, scene.roadRange, d)) < .0001,
                          "Unexpected coverage near the road horizon");
                    ++fading;
                } else
                    check(p.w >= 0, "Faded a nearby vehicle");
            }
        }
        std::sort(current.begin(), current.end());
        if (reference.empty())
            reference = current;
        check(current == reference, "Vehicles changed during a quality transition");
        frame.dynamic = false;
        frame.traffic = nullptr;
    }
    check(fading && reference.size() > 100, "Missing distant traffic in test view");
    std::cout << (paris ? "Rivoli" : "Perth") << " • " << reference.size()
              << " identical road poses across detail levels\n";
}

// Cover the complete 16-second timetable, including stopped wheels and
// queues travelling across a slot boundary or a circuit seam.
static void followFleet(bool paris, bool sweep) {
    const auto &roads = roadTraffic(paris);
    F origin = paris ? F(2048, 0, 0) : F(0);
    size_t probes = 0;
    double longest = 0., worstVelocityDelta = 0.;
    const double dt = 1. / 16.;
    for (unsigned i = 0; i < 256; i += sweep ? 1 : 63) {
        double t = i * dt;
        roads.visit(origin, t, 12000.f, [&](const Pose &p, float) {
            if (p.parked)
                return;
            unsigned matches = 0;
            roads.visit(p.position, t + dt, 1.24f, [&](const Pose &q, float d2) {
                ++matches;
                check(!q.parked && q.variant == p.variant && q.route == p.route, "Driver changed at a join");
                float travel = glm::dot(q.position - p.position, p.axis);
                check(travel >= -.0006f && p.rate >= 0. && p.rate <= 2.1, "Car reversed or oversped");
                if (p.rate == 0. && q.rate == 0.)
                    check(p.position == q.position && q.wheel == p.wheel && p.brake > .999f,
                          "Stopped car rolling or unlit");
                if (p.rate > .1 && q.rate > .1)
                    check(travel > .005f, "Stuck outside a queue");
                longest = std::max(longest, sqrt(double(d2)));
                double wheel = std::remainder(q.wheel - p.wheel, 2 * pi);
                check(abs(std::remainder(wheel - sqrt(d2) / (p.deuche ? .317 : .32), 2 * pi)) < .20,
                      "Discontinuous wheel rotation");
            });
            check(matches == 1, "Missing or duplicate vehicle");
            if (i) {
                auto velocity = [&](double seconds) {
                    auto contact = roads.vehicleContact(V(p.position), seconds, V(.05));
                    check(contact.cause && glm::dot(contact.velocity, V(p.axis)) >= 0., "Stale contact");
                    if (p.rate > .05)
                        check(glm::dot(contact.velocity, V(p.axis)) > p.rate, "Missing velocity");
                    if (p.rate == 0.)
                        check(glm::length(contact.velocity) < .001, "Moving contact on a stopped car");
                    return contact.velocity;
                };
                double delta = glm::distance(velocity(t - .00001), velocity(t + .00001));
                worstVelocityDelta = std::max(worstVelocityDelta, delta);
            }
            ++probes;
        });
    }
    check(probes == roads.moving() * (sweep ? 256 : 5), "Incomplete coverage");
    check(worstVelocityDelta < .01, "Velocity jump at an interpolation knot");
    std::cout << (paris ? "Paris" : "Perth") << " • " << probes << " consecutive poses, " << longest
              << " m max per 1/16 s, velocity delta " << worstVelocityDelta << " m/s\n";
}

// Keep a model straddling a clip edge, including the extremes of
// the moving front wheels. The mirror has its own narrower clip volume.
static void actorVisibility() {
    const auto view = gpu::railView(M(1.f));
    const F eye(4176.8f, 11.716f, -833.f);
    const auto sun = glm::normalize(F(-.93f, .48f, .64f));
    const auto shadow = gpu::railView(gpu::solarMatrix(eye, sun, gpu::nearRadius, 3072));
    const auto camera = gpu::railView(glm::perspectiveRH_ZO(1.f, 1.6f, 5900.f, .038f) *
                                      glm::lookAt(eye, eye + Z, U));
    for (int id = 0; id < 2 * ParisActivity::fixtures; ++id) {
        if (id / 2 >= ParisActivity::vehicles && id / 2 < ParisActivity::streetside)
            continue;
        auto model = ParisActivity::model(id);
        if (model.v.empty())
            continue;
        gpu::RailBounds box(model);
        ParisActivity::Actor pose{{0, 0, 0, 0}, {.6f, .045f, .8f, 0}};
        for (auto v : model.v) {
            F p = v.p;
            const int mat = int(v.mat + .5f);
            if (mat == 6 || mat == 7) {
                const bool old = v.mat == 6.25f || v.mat == 7.25f;
                const F hub(glm::sign(p.x) * (old ? .63f : .8475f), -.47f,
                            (mat == 6 ? 1.f : -1.f) * (old ? 1.20f : 1.29f));
                F delta = p - hub;
                p = hub + F(delta.x, -delta.z, delta.y);
                if (mat == 6)
                    p = hub + F(.9928086f * delta.x + .1197122f * delta.y, -delta.z,
                                -.1197122f * delta.x + .9928086f * delta.y);
            }
            check(glm::all(glm::lessThanEqual(glm::abs(p - box.center), box.half)), "Actor outside bounds");
            const F world = F(.8f, 0, -.6f) * p.x + U * p.y + F(pose.axis) * p.z;
            pose.pivot = glm::vec4(F(.999f, -.999f, .001f) - world, 0);
            check(box.visible(view, pose), "Actor clipped at edge");
        }
        pose.pivot = glm::vec4(0, 0, -1000.f, 0);
        check(!box.visible(view, pose), "Actor behind eye");
        // A vehicle behind the camera can still shade a visible receiver.
        pose.pivot = glm::vec4(eye - 24.f * Z, 0);
        check(!box.visible(camera, pose) && box.visible(shadow, pose), "Off-camera caster lost");
        pose.pivot = glm::vec4(eye + 150.f * Z, 0);
        check(box.visible(camera, pose) && !box.visible(shadow, pose), "Distant caster retained");
    }
}

int main(int argc, char **argv) {
    actorVisibility();
    bool sweep = argc == 2 && std::string_view(argv[1]) == "--sweep";
    if (argc != 1 && !sweep)
        return 2;
    for (bool paris : {true, false}) {
        profiles(paris);
        followFleet(paris, sweep);
    }

    const auto &net = parisTraffic();
    fleet(net);
    continuity(net);
    junctions(net, F(2048, 0, 0), 12000.f, sweep ? 64 : 16);
    junctions(perthTraffic(), F(0), 12000.f, sweep ? 64 : 16);
    snapshot(net);
}
