// CPU geometry only. No window, graphics context or timer.
#include "terrace_render.hpp"
#include "vegetation.hpp"
using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void terraces(bool paris, int square = -1, bool central = false) {
    const auto &map = perthMap(paris);
    F center = central       ? cafe::coeur[square].center
               : square >= 0 ? cafe::stravinsky[square].center
                             : (paris ? cafe::rivoli : cafe::quay)[1].center;
    const bool arrivals = !paris || (central && square == 1);
    int checked = 0, guests = 0, sips = 0, gestures = 0, walking = 0;
    for (int k = 0; k < 320; ++k) {
        double time = .25 * k;
        auto inspect = [&](const cafe::Table &t) {
            V p(t.center);
            auto clear = [&](const auto &w, double, unsigned, bool) {
                check(glm::distance(p, V(w.point)) > 1.8, "Walking through furniture");
            };
            if (paris) {
                paris_walk::visit(t.center, time, 2.f, false, clear);
                promenade::visit(t.center, time, 2.f, clear);
            } else {
                perth_life::visit(t.center, time, 2.f, clear);
                perth_life::streets(t.center, time, 2.f, clear);
            }
            const auto &roads = roadTraffic(paris);
            roads.crossings(t.center, time, 2.f, clear);
            roads.visit(t.center, time, 4.f,
                        [&](const auto &, float) { check(false, "Driving through cafe"); });
            if (k)
                return;
            for (double x = -1.2; x < 1.21; x += .3)
                for (double z = -1.2; z < 1.21; z += .3) {
                    V foot = p + glm::dmat3(t.basis()) * V(x, 0, z);
                    auto floor = map.below(foot + 3. * up, 3.8);
                    check(floor.supports() && abs(floor.point.y - p.y) < .035, "Uneven ground");
                    check(!map.intersects(foot + .28 * up, foot + 2.7 * up, V(.21, .17, .21)), "Obstruction");
                    ++checked;
                }
            auto at = [&](V local, bool active = true) {
                return streetContact(p + glm::dmat3(t.basis()) * local, V(.025), time, paris, active, false,
                                     1, active);
            };
            for (V local : {V(.42, .755, 0), V(0, 1.75, 0), V(.6, 2.41, 0), V(.17, .43, .81),
                            V(.11, .8, -.94), V(.18, .2, .62)}) {
                auto hit = at(local);
                check(hit.cause && std::string_view(hit.cause) == "Impact avec la terrasse",
                      "Furniture contact");
                check(!at(local, false).cause, "Hidden furniture contact");
            }
            check(!at({.69, 1.45, .05}).cause && !at({.31, .23, .36}).cause && !at({0, 2.91, 0}).cause,
                  "Blocked air near the table");
        };
        auto seated = [&](const paris_walk::Place &p, double, unsigned, bool covered) {
            auto m = p.manner;
            ++guests;
            if (arrivals && p.destination >= 0 && m.sit < 1.f) {
                check(m.seated && !m.sip && !m.phone && p.speed < 1.6, "Invalid visitor");
                walking += p.speed > 1.;
                return;
            }
            check(covered && m.seated && !p.speed && !m.moving && !m.phone, "Standing cafe guest");
            auto hip = paris_walk::hipAt(0, m);
            auto head = paris_walk::headAt(hip, m);
            auto arm = paris_walk::limbs(1, hip, 0, 0, F(0), false, m);
            check(abs(arm.ankle.y - .087f) < .001f && arm.knee.z > .4f, "Seated leg");
            if (m.sip > .96f) {
                check(glm::distance(arm.hand, head) < .22f, "Cup beyond reach");
                ++sips;
            }
            gestures += m.gesture > .6f;
            if (k % 8 == 0) {
                for (F joint : {head, arm.hand, arm.knee}) {
                    V sample =
                        V(p.point + joint.x * glm::cross(p.forward, U) + joint.y * U + joint.z * p.forward);
                    auto hit = streetContact(sample, V(.009), time, paris, true, false, 0);
                    check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant",
                          "Guest contact");
                }
            }
        };
        cafe::visit(paris, center, arrivals ? 20.f : 10.f, time, inspect, seated);
    }
    check(arrivals == (walking > 0), "Unexpected terrace activity");
    check(checked == 243 && guests == 1920 && sips && gestures, "Incomplete terrace sample");
    Mesh first, later, replay;
    for (auto *m : {&first, &later, &replay}) {
        check(cafe::append(*m, paris, center, m == &later ? 2. : 0., 0, 2, {}) ==
                  (square >= 0 && !central ? 12u : 6u),
              "Missing guests");
        for (auto &v : m->v)
            check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.n)), "Invalid geometry");
    }
    auto same = [&](const Mesh &b) {
        return first.idx == b.idx && first.v.size() == b.v.size() &&
               std::equal(first.v.begin(), first.v.end(), b.v.begin(),
                          [](auto a, auto b) { return a.p == b.p && a.n == b.n; });
    };
    check(same(replay) && !same(later), "Terrace animation or replay");
    std::cout << (central       ? "Coeur"
                  : square >= 0 ? "Stravinsky"
                  : paris       ? "Rivoli"
                                : "Quay")
              << " ground " << checked << " guest poses " << guests << " sips " << sips << " gestures "
              << gestures << '\n';
}

static void riders() {
    unsigned reactions = 0;
    cycles::visit({}, 4., 8000, [&](F p, F axis, F, double d, unsigned i) {
        F x = glm::cross(axis, U);
        auto pose = cycles::rider(cycles::riderSeed(i), d);
        paris_walk::Aircraft drone{p + 1.61f * U + .91f * x - 1.4f * axis, 16.f * axis, true};
        F2 response = cycles::response(p, axis, i, 4., drone);
        auto duck = cycles::rider(cycles::riderSeed(i), d, response);
        check(duck.head.x < pose.head.x - .05f && duck.head.y < pose.head.y - .08f, "No evasion");
        check(duck.sides[0].hand == pose.sides[0].hand && duck.sides[1].foot == pose.sides[1].foot,
              "Detached hand or foot");
        V head = V(p + duck.head.x * x + duck.head.y * U + duck.head.z * axis);
        auto hit = streetContact(head, V(.01), 4., true, true, false, 0, true, drone);
        check(hit.cause && std::string_view(hit.cause) == "Impact avec un cycliste", "Missed ducking rider");
        drone.airborne = false;
        check(cycles::response(p, axis, i, 4., drone) == F2(0), "Parked drone");
        ++reactions;
    });
    check(reactions == cycles::count, "Missing rider");
}

static void wind() {
    Flight f;
    f.a.p = {20, 12, -9};
    f.a.rpm = 10800.;
    f.env.breeze = false;
    auto flow = [&] { return vegetation::sample(f); };
    check(flow().hub.w == 0.f && flow().wind == glm::vec4(0), "Activity with motors and wind off");
    f.grounded = false;
    float full = flow().hub.w;
    check(full > .5f && full < 1.f && flow().jet.y == -1.f && flow().hub.y == 12.f, "Tree height jet");
    f.a.rpm *= .5;
    check(flow().hub.w > 0 && flow().hub.w < full, "Motor response");
    f.a.q = glm::angleAxis(pi / 2., right);
    check(flow().jet.z < -.99f && abs(flow().jet.y) < .001f, "Jet ignores tilt");
    f.env.breeze = true;
    check(flow().wind.z > 0.f, "No scripted wind");
    f.wind = V(0, 0, -3.);
    check(flow().wind.x == 0.f && flow().wind.y < 0.f, "Wind direction");
    f.crashed = true;
    check(flow().hub.w == 0.f && flow().wind.z > 0.f, "Wind lost after impact");
    f.crashed = false;
    f.a.rpm = 0.;
    check(flow().hub.w == 0.f, "Stopped motors");
}

static void leafResponse() {
    Flight f;
    f.wind = V(1, 0, 0);
    auto travel = [&] {
        const auto w = vegetation::sample(f).wind;
        return w.z * w.w;
    };
    const float gentle = travel();
    check(gentle > .010f && gentle < .011f, "Leaf response in a light breeze");
    f.wind = V(0, 3, -1);
    check(travel() == gentle, "Leaf amplitude depends on heading or vertical speed");
    f.wind = V(80, 0, 0);
    check(travel() > gentle && travel() < .016f, "Unbounded leaf flutter in gusts");
    f.rush.active = true;
    check(travel() == 0.f, "Wind during a still-air challenge");
    f.rush.active = false;
    f.env.breeze = false;
    f.grounded = false;
    f.a.rpm = 10800.;
    check(travel() == 0.f && vegetation::sample(f).hub.w > 0.f, "Wind toggle changed rotor wash");
}

int main() {
    riders();
    wind();
    leafResponse();
    terraces(true);
    terraces(false);
    terraces(true, 1);
    terraces(true, 4);
    terraces(true, 1, true);
    terraces(true, 4, true);
}
