// Distinct grades on both sides of the Tuileries terrace and at Port du Louvre.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto floor = [&](V p) {
        Surface g = map.below(p + .17 * up, .34);
        require(g.supports() && abs(g.point.y - p.y) < .095, "Wrong grade", p);
        ++floors;
    };
    auto walk = [&](std::initializer_list<V> pts) {
        V a = *pts.begin();
        floor(a);
        for (auto b = pts.begin() + 1; b != pts.end(); ++b) {
            for (int i = 1; i <= 12; ++i)
                floor(glm::mix(a, *b, i / 12.));
            for (double h : {.42, 1.65}) {
                V p = a + h * up, q = *b + h * up;
                require(!map.intersects(p, q) && !map.intersects(q, p), "Obstruction", a);
                sweeps += 2;
            }
            a = *b;
        }
    };
    walk({{2343.970, 5.95, -744.588},
          {2365.350, 5.62, -733.684},
          {2386.730, 5.27, -722.779},
          {2397.419, 5.24, -717.326},
          {2418.798, 5.39, -706.421},
          {2440.187, 5.52, -695.533},
          {2472.292, 5.69, -679.247},
          {2504.398, 5.85, -662.961},
          {2525.801, 5.91, -652.103},
          {2557.907, 6.08, -635.817},
          {2579.310, 6.15, -624.960}});
    walk({{2615.211, 6.30, -606.800}, {2636.654, 6.46, -596.020}, {2658.097, 6.51, -585.240},
          {2679.540, 6.63, -574.460}, {2700.983, 6.79, -563.680}, {2722.426, 6.91, -552.900},
          {2743.869, 7.03, -542.120}, {2765.312, 7.07, -531.340}, {2782.287, 7.23, -522.805},
          {2792.972, 7.28, -517.344}, {2814.343, 7.39, -506.421}, {2825.028, 7.40, -500.960},
          {2835.713, 7.48, -495.498}, {2846.399, 7.60, -490.037}, {2867.769, 7.89, -479.115},
          {2873.112, 7.96, -476.384}, {2876.674, 8.02, -474.563}, {2889.140, 8.11, -468.192},
          {2899.825, 7.98, -462.731}, {2910.511, 7.97, -457.269}, {2921.196, 8.04, -451.808}});
    walk({{2857.063, 6.61, -519.447},
          {2867.396, 6.82, -513.332},
          {2878.028, 7.02, -507.763},
          {2888.659, 7.18, -502.193},
          {2899.290, 7.43, -496.624},
          {2910.113, 7.50, -491.404},
          {2920.959, 7.64, -486.228},
          {2931.806, 7.79, -481.053}});
    walk({{2822.316, 5.63, -495.607}, {2843.687, 4.60, -484.685}, {2865.057, 3.53, -473.762}});
    walk({{3104.848, 1.95, -342.077}, {3139.086, 1.85, -330.953}});
    walk({{3231.651, 1.93, -297.621}, {3254.192, 1.87, -289.371}, {3276.733, 1.86, -281.122}});
    walk({{3339.667, 5.34, -263.641},
          {3345.361, 4.69, -261.749},
          {3351.055, 4.06, -259.858},
          {3356.749, 3.46, -257.966},
          {3362.443, 2.81, -256.074}});
    // Port du Louvre, OSM 54201553. One new cross-slope warning at the
    // ramp foot. Keep two distinct levels and a free flight line on the quay.
    const V lower(3364.1534, 1.823, -251.8179);
    const V along = glm::normalize(V(83.44, 0, 27.72));
    const V ramp = lower - 2. * glm::cross(along, up) + .666 * up;
    floor(ramp);
    floor(lower);
    // The riverward bevel is too steep to land. Test the original chord
    // for flight and the paved strip 60 cm inland for landing.
    const V paved = lower - .60 * glm::cross(along, up) + .03 * up;
    walk({paved - along, paved, paved + along});
    V a = lower + 1.8 * up - along, b = a + 2. * along;
    require(!map.intersects(a, b) && !map.intersects(b, a), "Lower quay", lower);
    sweeps += 2;
    // Pass inland of the mooring bollards, including 45321 at the first waypoint.
    walk({{3477.887, 2.19, -227.858}, {3489.793, 2.32, -226.278}, {3501.698, 2.28, -224.699}});
    for (V p : {V(2386.730, 5.27, -722.779), V(2846.399, 7.60, -490.037)}) {
        V side = glm::normalize(V(-.51, 0, 1));
        require(map.intersects(p + up, p + up - 3. * side), "Missing retaining wall", p);
        require(map.intersects(p + .95 * up, p + .95 * up + 2. * side), "Missing railing", p);
    }
    std::cout << floors << " floor samples, " << sweeps << " sweeps\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
