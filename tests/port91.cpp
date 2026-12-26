// Separate towpath, stone/iron soffit and upper approach on the Louvre bank.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0, stops = 0;
    auto require = [](bool ok, const char *why, V p) {
        if (!ok)
            throw std::runtime_error(std::string(why) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    for (bool arts : {false, true}) {
        const V origin = arts ? V(3516.027, 0, -222.036) : V(2950.877, 0, -405.022);
        const V d = glm::normalize((arts ? V(3527.889, 0, -218.289) : V(2980.007, 0, -389.774)) - origin);
        auto at = [&](double u, double v, double y) {
            return origin + d * u + glm::cross(d, up) * v + y * up;
        };
        auto level = [&](V p, double tolerance) {
            auto g = map.below(p + up * tolerance, tolerance * 2);
            require(g.supports() && abs(g.point.y - p.y) < tolerance, "Missing landing", p);
            ++floors;
        };
        auto sweep = [&](V a, V b) {
            require(!map.intersects(a, b) && !map.intersects(b, a), "Blocked flight", a);
            sweeps += 2;
        };
        auto stop = [&](V a, V b) {
            require(map.intersects(a, b), "Missing surface", a);
            ++stops;
        };
        // The first Pont Royal arch springs inland of this strip. Fly on
        // the river side, then bend inland around the eastern bollard.
        auto route = [&](double u, double side) {
            if (arts)
                return at(u, .28 + side, 2.27);
            return at(u, 2.23 - .90 * std::clamp((u - 26.) / 4., 0., 1.) + side, 1.36 + .005 * u);
        };
        for (double side : {-.21, 0., .21}) {
            V a = route(-.5, side);
            for (double u = -.25; u <= (arts ? 19 : 38); u += .25) {
                V b = route(u, side);
                level(b, .115);
                for (double h : {.34, 1.8})
                    sweep(a + h * up, b + h * up);
                a = b;
            }
        }
        // Check the roadway meeting the deck, independently of the bare
        // ground sample underneath it, and hit the overhead structure.
        const double center = arts ? 6. : 17.;
        for (double side : {-2., 0., 2.}) {
            for (double v = -5.; v <= 3.; v += .125) {
                double y =
                    arts ? 7.735 + .043 * (v + 5.) : 7.34 + (v < -3. ? -.11 * (v + 3.) : .05 * (v + 3.));
                level(at(center + side, v, y), .17);
            }
            sweep(at(center + side, -5., 8.6), at(center + side, 3., 8.9));
            V p = route(center + side, 0.) + up;
            stop(p, p + 7. * up);
        }
        if (arts) {
            for (double u : {.865, 3.354, 5.966, 8.578, 11.068})
                stop(at(u, 0, 3.), at(u, -1.82, 3.));
            // Relocated bollard. Its old elevated position must be clear.
            stop(at(1.72, .5, 2.60), at(1.72, 1.26, 2.60));
            sweep(at(1.72, .5, 3.74), at(1.72, 1.26, 3.74));
            stop(at(20., -3.4, 8.30), at(20., -1.8, 8.30));
        }
    }
    std::cout << floors << " floor checks, " << sweeps << " sweeps, " << stops << " contacts\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
