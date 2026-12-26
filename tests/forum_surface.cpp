// Static CPU checks against the final streamed blocks, with the aircraft hull.
#include "halles_course.hpp"
#include "forum.hpp"
#include <iostream>

using namespace ik;

static V at(double u, double v, double y) {
    return V(4146., y, -545.5) + u * V(forum::into) + v * V(forum::across);
}

int main() {
    const auto &map = perthMap(true);
    unsigned count = 0, errors = 0;
    auto sweep = [&](V a, V b, bool expected, const char *part) {
        const V ext(hull, foot, hull);
        if (map.intersects(a, b, ext) != expected || map.intersects(b, a, ext) != expected) {
            std::cerr << part << " at " << a.x << ' ' << a.y << ' ' << a.z << '\n';
            ++errors;
        }
        count += 2;
    };
    auto support = [&](V p, Site kind = Site::Deck) {
        auto s = map.below(p + .31 * up, .62);
        if (s.kind != kind || (kind == Site::Deck && !s.supports()) || std::abs(s.point.y - p.y) > .005) {
            std::cerr << "Surface at " << p.x << ' ' << p.y << ' ' << p.z << '\n';
            ++errors;
        }
    };
    static_assert(std::size(forum::doors) == 12);
    for (auto d : forum::doors) {
        auto point = [d](double x, double z, double h) {
            double u = d.u + x * d.du - z * d.dv, v = d.v + x * d.dv + z * d.du;
            return at(u, v, 9.11 - (u - 62.) * (u <= 62. ? .0015 : .56 / 55.) + h);
        };
        for (double z : {-.96, -.5, 0., .5, .96}) {
            for (double h : {.19, .6, 1.28, 1.87, 2.66})
                sweep(point(-2.2, z, h), point(d.depth - 1.28, z, h), false, "Blocked doorway");
            for (double x : {-.3, .15, 2., d.depth - 1.32})
                support(point(x, z, 0));
            sweep(point(d.depth - 1.3, z, .72), point(d.depth - .6, z, .72), true, "Cash desk");
            sweep(point(d.depth - 1.3, z, 1.96), point(d.depth + .12, z, 1.96), true, "Rear wall");
            sweep(point(-.56, z, 3.25), point(.36, z, 3.25), true, "Lintel");
            sweep(point(1.44, z, 2.4), point(1.44, z, 4.35), true, "Ceiling");
        }
        for (double z : {-1.65, 1.65}) {
            sweep(point(-.54, z, 1.84), point(.3, z, 1.84), true, "Plate glass");
            sweep(point(1.82, 0, 1.21), point(1.82, z * 3.23, 1.21), true, "Shelving");
        }
    }
    // Both east-west and transverse routes are open. Check the original
    // opening as well as the new floor, including all seven former lintels.
    for (int i = 0; i < 7; ++i) {
        double v = forum::centre(i);
        for (double y : {1.38, 2.75, 3.61})
            sweep(at(53, v, y), at(65.48, v, y), false, "Patio to shop");
        for (double x : {58.94, 59.02, 60.9, 63.15, 65.35})
            support(at(x, v, 1.12));
    }
    sweep(at(55.48, -12, 2.4), at(55.48, 24, 2.4), false, "Old shop footprint");
    sweep(at(59.56, -12, 2.4), at(59.56, 24, 2.4), false, "New east corridor");
    for (double z : {-28.66, 41.2})
        sweep(at(4, z, 10.36), at(29, z, 10.36), false, "Ground-level colonnade");
    sweep(at(61, 5, 10.7), at(114, 5, 10.7), false, "Lescot entrance");
    for (double z : {-46.8, 50.4}) {
        double step = z < 0 ? 3.6 : 3.3;
        for (int i = -1; i <= 1; ++i) {
            double v = z + i * step;
            support(at(-2.65, v, 9.95546));
            for (double x : {-3.325, -1.975})
                support(at(x, v, 9.66046), Site::Obstacle); // Metal seats stop the hull.
        }
        for (double side : {-1., 1.}) {
            double v = z + side * (step + .85);
            sweep(at(-5.3, v, 9.61), at(-3.65, v, 9.61), true, "Planter");
            double gap = z + side * step * .5;
            sweep(at(-5.1, gap, 9.67), at(.3, gap, 9.67), false, "Terrace gap");
        }
        sweep(at(-.55, z - 5, 9.85), at(-.55, z + 5, 9.85), false, "Service lane");
    }
    std::cout << "12 shops, both wings and terrace furniture, " << count << " directional sweeps, " << errors
              << " errors\n";
    return errors ? 1 : 0;
}
