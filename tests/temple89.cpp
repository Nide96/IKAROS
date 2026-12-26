// Street sweeps in both directions. No rendering, GPU or flight profile required.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, sides = 0, panes = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto clear = [&](V a, V b) {
        for (int sense = 0; sense < 2; ++sense) {
            require(!map.intersects(a, b, V(hull, foot, hull)), "Obstruction", a);
            std::swap(a, b);
            ++sweeps;
        }
    };
    const V origin(5421.73, 0, -999.22), east = glm::normalize(V(34.59, 0., -14.59)),
                                         side = glm::cross(east, up);
    auto point = [&](double u, double v, double y) { return origin + u * east + v * side + y * up; };
    for (double v : {-.68, 0., .68}) {
        for (double h : {.42, 1.65, 2.45, 3.}) {
            clear(point(-1.2, v, 11.4 + h), point(49.72, v, 11.4 + h));
            clear(point(49.72, v, 11.4 + h), point(51.76, v, 10.35 + h));
            clear(point(51.76, v, 10.35 + h), point(58.42, v, 10.35 + h));
        }
        for (double u = .1; u < 56.51; u += .21) {
            if (u > 49.7 && u < 51.76)
                continue;
            const auto q = point(u, v, u < 49.7 ? 11.4 : 10.35);
            auto ground = map.below(q + .19 * up, .45);
            require(ground.supports() && abs(ground.point.y - q.y) < .015, "Floor", q);
            ++floors;
        }
        for (int i = 0; i < 6; ++i) {
            const auto q = point(49.92 + i * .336, v, 11.4 - .175 * (i + 1));
            auto ground = map.below(q + .18 * up, .4);
            require(ground.supports() && abs(ground.point.y - q.y) < .015, "Step", q);
            ++floors;
        }
    }
    for (double u = .28; u < 55.9; u += .22) {
        auto q = point(u, 0, 12.79);
        for (double d : {-2.94, 2.94}) {
            require(map.intersects(q, q + d * side), "Side wall", q);
            ++sides;
        }
    }
    auto glass = [&](double a, double b, double h) {
        for (double u = a; u < b; u += .21) {
            for (double d : {-.4, .4}) {
                const auto q = point(u, d, h);
                require(map.intersects(q + .70 * up, q - .70 * up), "Roof", q);
                ++panes;
            }
        }
    };
    glass(11.62, 25.64, 22.94);
    glass(35.56, 42.4, 21.46);
    // The seven original contacts and the pedestrian bend beyond the oblique gate.
    clear({5420.71, 13.2, -998.87}, {5467.57, 13.2, -1018.54});
    clear({5469.45, 12.15, -1019.28}, {5474.22, 12.15, -1021.35});
    clear({5474.22, 12.15, -1021.35}, {5478.83, 12.15, -1026.75});
    auto entrance = [&](double x, double z, double dx, double dz) {
        auto floor = map.below({x, 10., z}, 5.);
        require(floor.supports(), "Gate floor", {x, 10., z});
        auto p = floor.point + 1.6 * up;
        auto d = glm::normalize(V(dx, 0, dz));
        clear(p - 1.6 * d, p + 1.6 * d);
    };
    entrance(5154.78, -850.60, -4.14, -3.47);
    entrance(5177.50, -788.04, -.51, 1.17);
    entrance(5227.50, -737.64, -.05, 2.59);
    entrance(5247.76, -761.50, 1.51, 1.16);
    entrance(5267.32, -790.49, 3.34, -.94);
    entrance(4827.56, -945.51, 2.18, 6.44);
    // Straight through a gate is insufficient. Neither wing can project
    // into the cross traffic on the bordering sidewalk.
    entrance(5174.055, -789.666, 37.79, 40.59);
    entrance(5266.079, -795.241, 5.35, 4.45);
    auto gate = V(4715.43, 8.84, -1005.32);
    require(map.intersects(gate - 3. * east, gate + 3. * east), "Priory grill", gate);
    std::cout << sweeps << " sweeps, " << floors << " floor samples, " << sides << " side contacts, " << panes
              << " roof probes\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
