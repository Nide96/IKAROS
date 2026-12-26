// Validate the new garden to Lescot walks against the loaded game geometry.
#include "halles_course.hpp"
#include "forum.hpp"
#include "street_contacts.hpp"
#include <iostream>

using namespace ik;
namespace path = forum::arcade;
using city_walks::Person;

static void check(bool valid, const char *message) {
    if (!valid)
        throw std::runtime_error(message);
}

int main() try {
    auto &map = perthMap(true);
    int floors = 0, sweeps = 0;
    for (float side : {-1.f, 1.f})
        for (float offset : {-path::lane, 0.f, path::lane}) {
            V previous{};
            for (int j = 0; j <= 640; j++) {
                auto p = path::sample({path::length * j / 640, offset, 1, 0}, side);
                V feet(p.point);
                auto floor = map.below(feet + .25 * up, .5);
                check(floor.supports() && std::abs(floor.point.y - feet.y) < .005, "Sloping floor");
                floors++;
                if (j) {
                    check(glm::length(previous - feet) < .21, "Discontinuous route");
                    for (double h : {.42, 1.8}) {
                        V a = previous + h * up, b = feet + h * up, box(.34, .16, .34);
                        check(!map.intersects(a, b, box) && !map.intersects(b, a, box),
                              "Obstruction in arcade");
                        sweeps += 2;
                    }
                }
                previous = feet;
            }
        }
    constexpr unsigned count = 2 * path::people;
    constexpr F eye = forum::at(51, 6) + F(0, 8, 0);
    std::array<F, count> last{}, start{};
    std::array<bool, count> garden{}, lescot{};
    int poses = 0, contacts = 0, display = 0, railing = 0;
    float closest = 100, existing = 100;
    for (int tick = 0; tick < 2500; ++tick) {
        double seconds = tick * .1;
        unsigned n = 0;
        std::array<F, count> current{};
        std::array<F, path::firstVisitor> shoppers{};
        unsigned clients = 0;
        auto other = [&](const auto &p, double, unsigned, bool) {
            for (auto v : current)
                existing = std::min(existing, glm::distance(p.point, v));
        };
        forum::visit(true, eye, seconds, 100, {}, [&](const Person &p) {
            if (p.role != city_walks::Role::Tourist) {
                shoppers.at(clients++) = p.place.point;
                return;
            }
            auto &q = p.place;
            unsigned i = p.order - path::firstVisitor;
            check(i < count && p.covered && p.stowUmbrella(), "Invalid visitor");
            check(!tick || glm::distance(last[i], q.point) < .24, "Unstable walking clock");
            check(std::abs(glm::length(q.forward) - 1.f) < .00001f, "Bad orientation");
            float u = glm::dot(q.point - forum::origin, forum::into);
            garden[i] |= u < -5;
            lescot[i] |= u > 110;
            current[i] = q.point;
            n++;
            if (q.manner.moving < .02 && !q.manner.phone && q.yielding < .02) {
                display += q.manner.lookUp > .09 && q.manner.gesture > .45;
                railing += q.manner.lookUp < -.32;
            }
            if (tick % 20)
                return;
            V feet(q.point);
            check(!map.intersects(feet + .24 * up, feet + 2.10 * up, V(.34, .14, .34)) &&
                      !furniture::blocked(true, feet, .35),
                  "Visitor intersects furniture");
            unsigned seen = 0;
            forum::visit(true, q.point, seconds, .015f, {}, [&](const Person &near) {
                check(near.seed == p.seed && near.place.point == q.point, "Local clock mismatch");
                ++seen;
            });
            check(seen == 1, "Missed local contact");
            poses++;
            if (tick % 200 == 0) {
                auto hit = streetContact(feet + up, V(.05), seconds, true, true, false, 1);
                check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant" &&
                          glm::distance(hit.velocity, city_walks::velocity(p)) < .001,
                      "Missing visitor collision");
                contacts++;
            }
        });
        check(n == count && clients == shoppers.size(), "Missing visitor");
        for (auto v : current)
            for (auto shopper : shoppers)
                existing = std::min(existing, glm::distance(v, shopper));
        for (unsigned i = 0; i < count; i++)
            for (unsigned j = 0; j < i; j++)
                closest = std::min(closest, glm::distance(current[i], current[j]));
        paris_walk::visit(eye, seconds, 100, false, other);
        halles_social::visit(true, eye, seconds, 100, other);
        voyageurs::visit(true, eye, seconds, 100, other);
        if (!tick)
            start = current;
        last = current;
    }
    std::cout << path::length << " m, " << floors << " floors, " << sweeps << " sweeps, " << poses
              << " poses, " << contacts << " live contacts, " << closest << " m between walkers, " << existing
              << " m to other paths\n";
    check(closest > .76f && existing > .76f && display && railing, "Overlapping visitors or missing glances");
    forum::visit(true, eye, 0, 100, {}, [&](const Person &p) {
        if (p.role == city_walks::Role::Tourist) {
            unsigned i = p.order - path::firstVisitor;
            check(p.place.point == start[i] && garden[i] && lescot[i], "Incomplete trip or unstable replay");
        }
    });
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
