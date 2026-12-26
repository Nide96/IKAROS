// Static hull checks in the loaded city. Existing social and Forum tests
// separately exercise pedestrians, café seats, doorways and lower shops.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

static V at(double u, double v, double y) {
    constexpr double angle = .3418;
    return {4146. + cos(angle) * u - sin(angle) * v, y, -545.5 + sin(angle) * u + cos(angle) * v};
}
static double grade(double u) {
    return u < 2. ? 9.2 + (2. - u) * .01 / 102. : 9.11 - (u - 62.) * (u < 62. ? .0015 : .56 / 55.);
}

int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0;
    auto require = [](bool ok, const char *why, V p) {
        if (!ok)
            throw std::runtime_error(std::string(why) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto floor = [&](V p) {
        auto hit = map.below(p + .29 * up, .58);
        require(hit.supports() && abs(hit.point.y - p.y) < .005, "Uneven paving", p);
        ++floors;
    };
    auto sweep = [&](V a, V b, bool blocked = false) {
        const V ext(hull, foot, hull);
        require(map.intersects(a, b, ext) == blocked && map.intersects(b, a, ext) == blocked,
                blocked ? "Missing obstacle" : "Blocked approach", a);
        sweeps += 2;
    };
    // Two access routes skirt the glass shopfronts instead of crossing them.
    constexpr double path[][2] = {{-8, 35.4}, {23, 35.4}, {37, 33.65}, {45, 31},  {50, 29},
                                  {59, 23.2}, {82, 8.6},  {97, 8.6},   {113, 8.6}};
    for (double sign : {-1., 1.})
        for (double d : {-1., 0., 1.}) {
            V last{};
            for (unsigned j = 1; j < std::size(path); ++j) {
                double du = path[j][0] - path[j - 1][0];
                int n = int(ceil(du * 4));
                for (int k = j == 1 ? 0 : 1; k <= n; k++) {
                    double f = double(k) / n;
                    double u = path[j - 1][0] + du * f;
                    double v = 6 + sign * (path[j - 1][1] + f * (path[j][1] - path[j - 1][1])) + d;
                    V p = at(u, v, grade(u));
                    floor(p);
                    if (k)
                        for (double h : {.23, 1.8, 2.7})
                            sweep(last + h * up, p + h * up);
                    last = p;
                }
            }
        }
    // Three bridge landings. Probe every 2 cm on the deck and the apron.
    for (double edge : {-25., 37.}) {
        double dir = edge < 0 ? 1. : -1.;
        for (double u : {12.5, 14.8, 17.1}) {
            for (int k = -60; k <= 110; k++) {
                double s = k * .02;
                double y = grade(u) + (9.2 - grade(u)) * std::clamp(s * .5, 0., 1.);
                floor(at(u, edge + s * dir, y));
            }
            for (double h : {9.36, 9.92, 11.})
                sweep(at(u, edge - 1.2 * dir, h), at(u, edge + 2.2 * dir, h));
        }
        for (double u : {11.2, 18.3})
            sweep(at(u, edge - .5, 9.92), at(u, edge + .5, 9.92), true);
    }
    for (double v : {-.69, 1.36, 3.43}) {
        for (int k = -60; k <= 110; k++) {
            double s = k * .02;
            double y = s < 0 ? grade(59. - s) : grade(59) + (9.2 - grade(59)) * std::min(1., s * .5);
            floor(at(59 - s, v, y));
        }
        for (double h : {9.36, 9.92, 11.})
            sweep(at(18.5, v, h), at(60.2, v, h));
    }
    for (double v : {-1.66, 4.41})
        sweep(at(58.5, v, 9.92), at(59.5, v, 9.92), true);
    for (double u : {21., 43., 55., 58.5}) {
        floor(at(u, 1.36, 1.12));
        for (double v : {-1.14, 3.86})
            sweep(at(u, v - .4, 9.92), at(u, v + .4, 9.92), true);
    }
    // Stone stops stay solid near the ground, with real gaps between them.
    for (double u : {116.87, 124.83})
        for (int i = -8; i <= 8; i++) {
            double v = 6.37 + i * 1.7;
            sweep(at(u - .83, v, 8.73), at(u + .83, v, 8.73), true);
            sweep(at(u - .83, v, 9.3), at(u + .83, v, 9.3));
            if (i < 8)
                sweep(at(u - .83, v + .85, 8.73), at(u + .83, v + .85, 8.73));
        }
    sweep(at(120.5, 16, 10.8), at(121.5, 16, 10.8), true);
    sweep(at(122.55, 5.75, 10.8), at(122.55, 6.95, 10.8), true);
    std::cout << floors << " floor checks, " << sweeps
              << " directional sweeps, 3 landings and 34 stone stops\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
