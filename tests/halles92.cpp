// Street-level regressions in the packed city, independent of the graphics API.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() {
    const auto &map = perthMap(true);
    int errors = 0, checks = 0;
    auto check = [&](bool ok, const char *what, V p) {
        ++checks;
        if (!ok && ++errors < 16)
            std::cerr << what << " " << p.x << " " << p.y << " " << p.z << "\n";
    };
    auto sweep = [&](V a, V b, bool blocked = false) {
        V ext(hull, foot, hull);
        check(map.intersects(a, b, ext) == blocked, "out", a);
        check(map.intersects(b, a, ext) == blocked, "back", b);
    };
    for (auto line : {std::pair{V(3623.66, 9.90, -1007.21), V(3608.48, 10., -999.75)},
                      std::pair{V(3484.94, 8.85, -1032.33), V(3492.16, 9.16, -1029.56)}}) {
        auto [a, b] = line;
        V side = glm::normalize(glm::cross(b - a, up));
        for (double h : {.5, 1.8, 2.52})
            for (double d : {-.55, 0., .55})
                sweep(a + h * up + d * side, b + h * up + d * side);
        V middle = (a + b) * .5 + 1.6 * up;
        sweep(middle, middle + 3. * up, true);
        for (double s : {-1., 1.})
            sweep(middle, middle + 1.6 * s * side, true);
    }
    auto path = [&](std::initializer_list<V> points) {
        V last{};
        for (auto p : points) {
            auto hit = map.below(p, 5.);
            check(hit.supports(), "pavement", p);
            if (last.y > 0)
                for (double h : {.48, 1.8})
                    sweep(last + h * up, hit.point + h * up);
            last = hit.point;
        }
    };
    path({{4165.52, 11, -378.51},
          {4174.8, 11, -377.21},
          {4205.7, 11, -371.5},
          {4220.2, 11, -368.85},
          {4245.18, 11, -364.25},
          {4279.43, 11, -357.81}});
    path({{4024, 11, -863.77}, {4040, 11, -857.87}, {4056.28, 11, -851.87}, {4088, 11, -840.1}});
    path({{4051, 11, -871}, {4056.28, 11, -851.87}, {4061.73, 11, -836.67}, {4067, 11, -822}});
    for (V p : {V(4131.46, 5.25, -384), V(4134.025, 6.29, -370), V(4139., 9.16, -384)}) {
        auto hit = map.below(p + .2 * up, .5);
        check(hit.supports() && abs(hit.point.y - p.y) < .05, "ramp", p);
    }
    sweep({4131, 6.9, -384}, {4131, 6.9, -389}, true);
    sweep({4135, 9.74, -384}, {4138, 9.74, -384}, true);
    // The two new transverse grade signals look across the retaining wall.
    // Flying along the upper walk must stay clear even at skid height.
    path({{4144.74, 10., -350.36}, {4145.93, 10., -347.62}});
    for (V p : {V(4144.74, 8.532, -350.36), V(4145.93, 8.502, -347.62)}) {
        auto pavement = map.below(p + .18 * up, .49);
        auto ramp = map.below(p + V(-2., .18, 0.), 1.3);
        check(pavement.supports() && ramp.supports() && pavement.point.y - ramp.point.y > .45,
              "Navarre retaining wall", p);
    }
    // Inspect triangles, not isolated vertices around the kerb.
    auto left = map.metro.load(1647), right = map.metro.load(1648);
    auto surface = [&](double x, double z, int id, int tag) {
        bool found = false;
        for (auto batch : {&left, &right})
            for (size_t k = 0; k + 2 < batch->size(); k += 3) {
                auto &a = (*batch)[k];
                if (a.id != id || a.params != tag)
                    continue;
                auto edge = [&](int i, int j) {
                    auto p = (*batch)[k + i].p, q = (*batch)[k + j].p;
                    return (x - p.x) * (q.z - p.z) - (z - p.z) * (q.x - p.x);
                };
                double u = edge(0, 1), v = edge(1, 2), w = edge(2, 0);
                if ((std::min({u, v, w}) >= 0 || std::max({u, v, w}) <= 0) && abs(u + v + w) > .00001)
                    found = true;
            }
        check(found, "surface", {x, 0, z});
    };
    for (V p : {V(4035.26, 0, -858.865), V(4039.82, 0, -847.975), V(4061.865, 0, -838.695),
                V(4070.485, 0, -844.765)})
        surface(p.x, p.z, 5, 202);
    surface(4056.28, -851.87, 36, 5);
    surface(4048, -845, 36, 0);
    surface(4072, -832, 36, 0);
    std::cout << checks << " checks, " << errors << " errors\n";
    return errors != 0;
}
