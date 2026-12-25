// CPU only. Check the shipped paths without downloading or linking Recast.
#include "terrace.hpp"
#include "perth_walk.hpp"
#include "water_motion.hpp"
#include "voyageurs.hpp"
#include <iostream>

namespace {
using namespace ik;
using Path = std::span<const cafe::ApproachPoint>;
void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

// Closest point anywhere along the route, independent of the arrival clock.
// Deliberately ignore height, even for a pedestrian on a different level.
double clearance(Path path, F point) {
    double squared = 1e6;
    for (size_t i = 1; i < path.size(); ++i) {
        V d = (V(path[i].point) - V(path[i - 1].point)) * V(1, 0, 1);
        V q = (V(point) - V(path[i - 1].point)) * V(1, 0, 1);
        q -= d * std::clamp(glm::dot(d, q) / glm::dot(d, d), 0., 1.);
        squared = std::min(squared, glm::dot(q, q));
    }
    return std::sqrt(squared);
}

void geometry(bool paris, unsigned option) {
    Path path = cafe::approach(paris, option);
    const auto &map = perthMap(paris);
    const auto &roads = roadTraffic(paris);
    const auto *tables = paris ? cafe::coeur : cafe::quay;
    const auto &table = tables[2 * option];
    const F seat = table.center - cafe::seat * (option ? -table.axis : table.axis);
    check(path.size() >= 3 && path.front().distance == 0.f && path.back().point == seat, "Missing anchor");
    check(path.front().point == cafe::approach(paris, 1 - option).front().point, "Different meeting points");
    F transfer = seat - path[path.size() - 2].point;
    check(std::abs(glm::dot(transfer, table.axis)) < .001f && std::abs(glm::length(transfer) - .84f) < .001f,
          "Not a lateral seat transfer");
    auto walking = path.first(path.size() - 1);
    double nearest = 100., error = 0.;
    for (auto &t : std::span<const cafe::Table>(tables, 3)) {
        check(clearance(walking, t.center) > cafe::radius + .36, "Table in corridor");
        for (float sign : {-1.f, 1.f}) {
            F chair = t.center + sign * cafe::seat * t.axis;
            if (&t != &table || sign != (option ? 1.f : -1.f))
                nearest = std::min(nearest, clearance(path, chair));
        }
    }
    check(nearest > .78, "Too close to another diner");
    for (F lamp : map.metro.lampPositions)
        if (glm::distance(lamp * F(1, 0, 1), table.center * F(1, 0, 1)) < 22.f)
            check(clearance(path, lamp) > .6, "Lamp post in corridor");

    unsigned probes = 0;
    for (size_t i = 1; i < path.size(); ++i) {
        F a = path[i - 1].point, b = path[i].point;
        float length = glm::distance(a, b);
        check(length > .015f && std::abs(path[i].distance - path[i - 1].distance - length) < .00001f,
              "Broken arc length");
        if (i > 1)
            check(glm::dot(glm::normalize(b - a), glm::normalize(a - path[i - 2].point)) > .965f,
                  "Abrupt turn");
        int n = int(std::ceil(length / .02f));
        for (int k = i == 1 ? 0 : 1; k <= n; ++k) {
            V p = glm::mix(V(a), V(b), double(k) / n);
            auto floor = map.below(p + 2.7 * up, 3.8);
            check(floor.supports() && floor.kind != Site::Roof, "Missing pavement");
            error = std::max(error, std::abs(p.y - floor.point.y));
            check(!map.intersects(p + .23 * up, p + 1.94 * up, V(.36, .17, .36)), "Blocked passage");
            check(!furniture::blocked(paris, p, .36) && !storefront::contact(paris, p + up, V(.36)).cause &&
                      !roads.signalContact(p + up, V(.36)).cause,
                  "Street furniture in corridor");
            if (i < path.size() - 1)
                for (auto &t : std::span<const cafe::Table>(tables, 3))
                    for (double y : {.2, .43, .76, .9})
                        check(!cafe::contact(t, p + y * up, V(.36, .16, .36)).cause,
                              "Chair or table in walkable section");
            ++probes;
        }
    }
    check(error < .005, "Floor profile exceeds 5 mm");
    std::cout << (paris ? "Paris " : "Perth ") << option << " length " << path.back().distance << " m, "
              << probes << " probes, ground error " << 1000. * error << " mm, nearest other chair " << nearest
              << " m\n";
}

void checkTraffic(bool paris, int weather) {
    F eye = (paris ? cafe::coeur : cafe::quay)[1].center;
    const auto &roads = roadTraffic(paris);
    double nearest = 100.;
    unsigned people = 0;
    auto distance = [&](F point) {
        return std::min(clearance(cafe::approach(paris), point), clearance(cafe::approach(paris, 1), point));
    };
    auto walker = [&](const auto &p, double, unsigned, bool) {
        nearest = std::min(nearest, distance(p.point));
        ++people;
    };
    for (int tick = 0; tick <= 2400; ++tick) {
        double seconds = tick * .05;
        constexpr float range = 18.f;
        city_walks::visit(paris, eye, seconds, range, weather, 1, false, {},
                          [&](const auto &c, const auto &w) {
                              walker(w.place, w.walk, w.seed, w.covered);
                              if (w.role == city_walks::Role::Owner)
                                  check(distance(city_walks::dog(c, w).place.point) > 1.25, "Dog on route");
                          });
        if (paris) {
            paris_walk::visit(eye, seconds, range, false, walker);
            promenade::visit(eye, seconds, range, walker);
            cycles::visit(eye, seconds, range, [&](F point, F, F, double, unsigned) {
                check(distance(point) > 1.75, "Bicycle on route");
            });
        } else {
            perth_life::visit(eye, seconds, range, walker);
            perth_life::streets(eye, seconds, range, walker);
        }
        voyageurs::visit(paris, eye, seconds, range, walker);
        roads.crossings(eye, seconds, range, walker);
        roads.visit(eye, seconds, range,
                    [&](const auto &car, float) { check(distance(car.position) > 4., "Vehicle on route"); });
    }
    std::cout << (paris ? "Paris " : "Perth ") << (weather ? "rain " : "sun ") << people
              << " passer-by samples, nearest " << nearest << " m\n";
    check(people && nearest > 1.15, "Pedestrian on route");
}
} // namespace

int main() {
    for (bool paris : {true, false}) {
        for (unsigned option : {0, 1})
            geometry(paris, option);
        for (int weather : {0, 1})
            checkTraffic(paris, weather);
    }
}
