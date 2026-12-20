#include "paris_life.hpp"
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
    std::array<unsigned, 17> kinds{};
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
    std::cout << net.circuits() << " circuits / " << moving << " moving / " << parking << " parked\n";
}

// Check the actual interpolated vehicle boxes against other traffic and
// parked cars, independently of the Python scheduler and its safety margins.
static void junctions(const ParisTraffic &net, F center, float radius) {
    for (int step = 0; step < 128; ++step) {
        const double time = step / 16.;
        net.visit(center, time, radius, [&](const Pose &p, float) {
            if (p.parked)
                return;
            unsigned self = 0;
            net.visit(p.position, time, 5.f, [&](const Pose &q, float) {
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

// Check all phases in the same eight-second window as the crossing solver.
// Cover both sides of each 128 m cell boundary and the end of the circuit.
static void continuity(const ParisTraffic &net) {
    for (int step = 0; step <= 128; ++step) {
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
            V normal;
            check(net.hit(V(p.position) + up, t, .05, &normal) == p.tall(), "Roof height");
            if (p.tall())
                check(normal.y > .98, "Roof normal");
            int next = 0;
            net.visit(p.position, t + .05, .65f, [&](const Pose &q, float) {
                check(q.variant == p.variant, "Livery changed across section");
                check(glm::dot(q.position - p.position, p.axis) > .09f, "Reverse or stuck vehicle");
                check(std::abs(std::remainder(q.wheel - p.wheel, 2 * pi)) > .22, "Wheel animation");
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
    check(!scene.stats.cars && !scene.stats.vans && scene.nearby.empty(), "Stale activity");
}
int main() {
    const auto &net = parisTraffic();
    fleet(net);
    continuity(net);
    junctions(net, F(2048, 0, 0), 5000.f);
    junctions(perthTraffic(), F(0), 6200.f);
    snapshot(net);
}
