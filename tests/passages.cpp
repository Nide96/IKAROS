// CPU only. Verify the archived geometry with the real flight hull.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

namespace {
V street(double u, double v, double h) {
    const double a = atan2(-3.38, -7.47);
    return {5287.84 + u * cos(a) - v * sin(a), h, 365.32 + u * sin(a) + v * cos(a)};
}
} // namespace

int main() try {
    const auto &map = perthMap(true);
    int checks = 0;
    auto passage = [&](V a, V b, bool hit, const char *label) {
        for (int i = 0; i < 2; ++i) {
            if (map.intersects(a, b, V(hull, foot, hull)) != hit)
                throw std::runtime_error(std::string(label) + " at " + std::to_string(a.x) + ", " +
                                         std::to_string(a.y) + ", " + std::to_string(a.z));
            std::swap(a, b);
            ++checks;
        }
    };
    auto ground = [&](double u, double v, double h) {
        const auto s = map.below(street(u, v, 10.3), 9.);
        if (!s || std::abs(s.point.y - h) > .055)
            throw std::runtime_error("Éginhard paving at " + std::to_string(u) +
                                     " Y=" + std::to_string(s.point.y));
        ++checks;
    };
    // Trace the route from Saint-Paul, through both walls, around the
    // corner and out to rue Charlemagne. Follow the unadjusted OSM line too.
    for (double y : {9.29, 9.78, 10.13, 10.62, 10.92}) {
        for (double v : {-1.11, -.47, 0., .20}) {
            passage(street(-4.8, v, y), street(28., v, y), false, "Éginhard blocked");
            passage(street(27.5, v, y), street(32., v, y), false, "Fountain approach");
        }
        for (double u : {27.20, 27.75, 28.12, 28.57})
            passage(street(u, -.50, y), street(u + .34, -11.8, y), false, "Passage to Charlemagne");
        passage(street(27.95, -10., y), street(28.14, -15.99, y), false, "Exit blocked");
        passage(street(28.14, -.47, y), street(35.12, -.47, y), true, "Fountain end wall missing");
        for (double u : {1.86, 5.1, 8.35})
            for (double v : {-2.42, 1.42})
                passage(street(u, -.47, y), street(u, v, y), true, "Passage side wall missing");
    }
    for (double u : {1.84, 4.52, 8.28})
        for (double v : {-1.1, -.47, .05})
            passage(street(u, v, 9.96), street(u, v, 12.27), true, "Missing passage soffit");
    for (double y : {12.08, 14.73, 18.34, 24.86}) {
        passage(street(-1., -.47, y), street(2., -.47, y), true, "Lost east facade");
        passage(street(10., -.47, y), street(7.7, -.47, y), true, "Lost west facade");
    }
    ground(.5, -.47, 7.88);
    ground(9.1, -.47, 8.14);
    ground(18., -.47, 8.40);
    ground(27.7, -.47, 8.68);
    ground(30.8, -.47, 8.755);
    ground(28.26, -8.5, 8.59);
    std::cout << checks << " Éginhard collision and height checks OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
