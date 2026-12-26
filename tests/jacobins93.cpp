// Both approaches, the covered walk and the two pairs of pedestrian bridges.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    const V origin(3062.05, 0, -1062.27), axis = glm::normalize(V(36.21, 0, -84.35)),
                                          side = glm::cross(axis, up);
    auto point = [&](double u, double v, double y) { return origin + axis * u + side * v + up * y; };
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    int sweeps = 0, floors = 0, panes = 0;
    for (double v : {-3.1, -1.7, 0., 1.7, 3.1}) {
        for (double y : {8.44, 9.82, 11.02, 12.95}) {
            V a = point(-4.75, v, y), b = point(96.9, v, y);
            for (int i = 0; i < 2; ++i) {
                Surface contact;
                bool hit = map.intersects(a, b, V(hull, foot, hull), nullptr, &contact);
                require(!hit, "Blocked threshold", contact.point);
                std::swap(a, b);
                ++sweeps;
            }
        }
        for (double u = -4.75; u < 97; u += .18) {
            auto p = point(u, v, 8.0);
            auto s = map.below(p + .28 * up, .5);
            require(s.supports() && std::abs(s.point.y - 8.) < .113, "Floor", p);
            ++floors;
            if (u > -.57 && u < 92.27) {
                double h = (u < 2.62 || u > 88.99 ? 32.32 : 33.29) - std::abs(v) * 1.24 / 4.65;
                auto top = point(u, v, h);
                require(map.intersects(top + .3 * up, top - .24 * up), "Glass roof", top);
                ++panes;
            }
        }
    }
    for (double v : {-2.65, 0., 2.65}) {
        for (double u : {28., 64.}) {
            auto p = point(u, v, 13.4);
            require(map.intersects(p - .42 * up, p + .35 * up), "Lower bridge", p);
            p = point(u, v, 24.3);
            require(map.intersects(p - .53 * up, p + .53 * up), "Upper bridge", p);
        }
        for (double u : {-.64, 92.33}) {
            auto p = point(u, v, 15.2);
            require(map.intersects(p - axis, p + axis), "Transom", p);
        }
    }
    for (double u = .5; u < 92.; u += .57)
        for (double v : {-1., 1.}) {
            auto p = point(u, v * 3.35, 9.7);
            require(map.intersects(p, p + v * 1.53 * side), "Curtain wall", p);
        }
    std::cout << sweeps << " sweeps, " << floors << " floor samples, " << panes << " glass checks\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
