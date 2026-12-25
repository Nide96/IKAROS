#include "paris_cycles.hpp"
#include "paris_traffic.hpp"
#include "paris_vans.hpp"

using namespace ik;
static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}

static void models() {
    // All the ordinary paint slots keep their established wheel centres.
    // Sweep steering and spin analytically against the collision width.
    std::array<float, 12> roof{};
    size_t largest = 0;
    for (int id = 0; id < 14; ++id) {
        for (bool near : {false, true}) {
            auto m = id < 12 ? parisCar(id, slate, near) : parisVan(id - 12, near);
            const size_t triangles = m.idx.size() / 3;
            check(!m.idx.empty() && m.idx.size() % 3 == 0 && triangles <= (near ? 1700 : 300),
                  "Body exceeds its LOD budget");
            largest = std::max(largest, triangles);
            bool indicators[2][2]{}, brake = false, window = false;
            for (auto index : m.idx) {
                auto [p, n, c, mat] = m.v.at(index);
                check(std::isfinite(glm::length(p)) && std::isfinite(glm::length(c)) &&
                          std::abs(glm::length(n) - 1.f) < .001f,
                      "Non-finite or invalid vehicle mesh");
                check(std::abs(p.x) <= .99f && std::abs(p.z) <= 2.24f && p.y >= -.791f &&
                          p.y <= (id < 12 ? .79f : 1.15f),
                      "Geometry outside the swept body");
                if (mat == transport::indicator)
                    indicators[p.x > 0][p.z > 0] = true;
                brake |= mat == transport::stopLamp;
                window |= mat == transport::screenGlass || mat == transport::highScreen;
                if (id < 12 && near)
                    roof[id] = std::max(roof[id], p.y);
                if (mat == 6.f) {
                    float r = glm::length(F2(p.y + .47f, p.z - 1.29f));
                    float halfWidth = std::abs(p.x);
                    // Test the actual jamb width at every possible yaw bin,
                    // allowing for arbitrary tyre rotation at this radius.
                    for (int i = 0; i <= 12; ++i) {
                        float a = i * .01f;
                        float x = .8475f + (halfWidth - .8475f) * cosf(a) + r * sinf(a);
                        check(x < .99f, "Steered wheel protrudes through the contact box");
                    }
                }
            }
            if (near) {
                check(window && brake, "Missing cabin or third stop lamp");
                for (auto &side : indicators)
                    check(side[0] && side[1], "Missing turn indicator");
            }
        }
    }
    std::sort(roof.begin(), roof.end());
    auto end = std::unique(roof.begin(), roof.end());
    check(end - roof.begin() >= 9, "Paint variation without body variation");
    std::cout << end - roof.begin() << " roof heights, " << largest << " triangles at most\n";
}

static void controls(bool paris) {
    const auto &roads = roadTraffic(paris);
    F center = paris ? F(2048, 0, 0) : F(0);
    unsigned total = 0, left = 0, right = 0, turns = 0, nearStop = 0;
    float worst = 0.f;
    for (double t : {0., 7.999, 8., 15.999, 16.}) {
        roads.visit(center, t, 12000.f, [&](const ParisTraffic::Pose &q, float) {
            float angle = roads.wheelPose(q, 4.f, t);
            check(angle == roads.wheelPose(q, 60.f * 60.f, t), "Wheel pose depends on the draw order or LOD");
            check(roads.wheelPose(q, 130.f * 130.f, t) == q.wheel, "Unexpected distant animation");
            if (q.parked) {
                check(angle == 0, "A parked car is signalling");
                return;
            }
            // Same decoder as the GLSL 330 and Vulkan actor programs.
            auto code = [](float angle) { return int(angle * .15915494309f); };
            int flags = code(angle);
            check(flags >= 0 && flags <= 76, "Invalid steering code");
            float error = float(std::abs(std::remainder(double(angle) - q.wheel, 2. * pi)));
            check(error < .00008f, "Steering altered the wheel phase");
            worst = std::max(worst, error);
            if (flags >= 2 && (flags - 2) % 25 != 12)
                ++turns;
            if (flags >= 27) {
                int dark = code(roads.wheelPose(q, 4.f, t + .5 / 1.4));
                check(dark < 27, "Turn indicators are permanently on");
                if (flags >= 52)
                    ++left;
                else
                    ++right;
            }
            if (q.rate == 0.) {
                check(q.brake > .999f, "Steering removed the stop lamps");
                ++nearStop;
            }
            ++total;
        });
    }
    check(total == 5 * roads.moving() && left && right && turns && nearStop, "Missing road animation");
    std::cout << (paris ? "Paris" : "Perth") << " • " << total << " poses, " << turns << " steering, " << left
              << "/" << right << " indicators, " << nearStop << " stopped, " << worst << " rad\n";
}

static void riders() {
    float minStance = 10, maxStance = -10;
    for (unsigned i = 0; i < cycles::count; ++i) {
        unsigned seed = cycles::riderSeed(i);
        auto pose = cycles::rider(seed, 43.);
        minStance = std::min(minStance, pose.head.y);
        maxStance = std::max(maxStance, pose.head.y);
        for (double at : {0., 43., 1020., 4201.04}) {
            auto a = cycles::rider(seed, at), b = cycles::rider(seed, at, F2(.7f, .9f));
            for (int j : {0, 1}) {
                auto &limb = a.sides[j];
                check(limb.hand == b.sides[j].hand && limb.foot == b.sides[j].foot &&
                          limb.pedal == b.sides[j].pedal,
                      "Flinch detached a foot or hand");
                check(std::abs(glm::distance(limb.socket, limb.knee) - .43f) < .001f &&
                          std::abs(glm::distance(limb.knee, limb.foot) - .43f) < .001f,
                      "Broken pedalling linkage");
            }
        }
    }
    check(maxStance - minStance > .08f, "Identical cycling postures");
    std::cout << cycles::count << " riders, " << maxStance - minStance << " m head-height variation\n";
}
static void vintageEnvelope() {
    // The short touring body has its own front, flanks and fabric roof.
    // Check both slopes and both directions with the same road projection.
    for (double slope : {-.045, .045}) {
        Car::Motion car{F(2890.f, 7.42f, -820.f), F(.6f, slope, -.8f), 0.};
        auto touches = [&](double x, double y, double z, bool vintage = true) {
            V point = V(car.position) + x * V(-.8, 0., -.6) + y * up + z * V(car.axis);
            return Car::touchesPose(point, .005, nullptr, car, false, false, .005, nullptr, vintage);
        };
        for (double side : {-1., 1.}) {
            check(touches(.75 * side, 0., 0.) && !touches(.77 * side, 0., 0.) &&
                      touches(.77 * side, 0., 0., false),
                  "Wrong touring-car width");
            check(touches(0., 0., 1.92 * side) && !touches(0., 0., 1.94 * side) &&
                      touches(0., 0., 1.94 * side, false),
                  "Wrong touring-car bumper");
            check(touches(0., .81, 1.2 * side) && !touches(0., .82, 1.2 * side) &&
                      !touches(0., .81, 1.2 * side, false),
                  "Wrong touring-car roof height");
        }
    }
}
int main() {
    models();
    riders();
    vintageEnvelope();
    controls(true);
    controls(false);
}
