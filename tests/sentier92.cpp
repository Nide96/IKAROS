// Street thresholds, blind alleys and the covered passages, checked in both directions.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int bad = 0, sweeps = 0, samples = 0;
    auto check = [&](bool ok, const char *why, V p) {
        if (!ok) {
            ++bad;
            std::cerr << why << " " << p.x << " " << p.y << " " << p.z << "\n";
        }
    };
    auto walk = [&](std::initializer_list<V> points, double radius = .40, double high = 2.37) {
        V a = *points.begin();
        for (auto it = points.begin() + 1; it != points.end(); ++it) {
            V b = *it, side = glm::normalize(glm::cross(b - a, up));
            for (double d : {-radius, 0., radius}) {
                for (double h : {.45, 1.44, high}) {
                    V p = a + d * side + h * up, q = b + d * side + h * up;
                    check(!map.intersects(p, q), "Blocked forward", p);
                    check(!map.intersects(q, p), "Blocked reverse", q);
                    sweeps += 2;
                }
                int n = int(glm::length(b - a) * 2) + 1;
                for (int j = 0; j <= n; ++j) {
                    V p = glm::mix(a, b, j / double(n)) + d * side;
                    auto s = map.below(p + .25 * up, .5);
                    check(s.supports() && std::abs(s.point.y - p.y) < .16, "Paving", p);
                    ++samples;
                }
            }
            a = b;
        }
    };
    walk({{3982.87, 7.36, -966.91}, {4013.12, 6.69, -987.62}});
    walk({{4294.13, 6.93, -919.11},
          {4296.34, 7.1, -928.62},
          {4302.36, 7.5, -954.59},
          {4291.45, 7.47, -957.63},
          {4292.47, 7.42, -960.96}});
    walk({{4364.35, 8.10, -947.8},
          {4403.24, 7.36, -937.75},
          {4430.36, 6.91, -930.75},
          {4439.36, 6.89, -928.42},
          {4448.18, 6.68, -925.85}});
    walk({{4475.38, 6.73, -972.36},
          {4484.28, 7.02, -969.03},
          {4505.79, 7.57, -960.98},
          {4517.19, 7.86, -961.2},
          {4534.62, 8.13, -955.48},
          {4541.18, 8.05, -953.27}});
    walk({{4409.24, 7.2, -904.25}, {4426.35, 7.11, -899.38}, {4439.66, 6.86, -895.61}});
    walk({{4523.47, 7.02, -1092.94},
          {4537.35, 7.34, -1088.09},
          {4543.43, 7.6, -1085.96},
          {4561.51, 8., -1099.08},
          {4563.2, 8.07, -1103.69}});
    walk({{4577.52, 7.68, -1284.83},
          {4591.24, 7.91, -1280.08},
          {4604.1, 8.05, -1275.67},
          {4612.25, 8.21, -1272.76},
          {4621.31, 8.18, -1269.6},
          {4627.91, 8.05, -1263.49},
          {4643.44, 8.03, -1258.01},
          {4653.56, 7.95, -1257.96},
          {4664.24, 7.94, -1254.32},
          {4679.30, 8.42, -1248.99}});
    walk({{4545.7, 8.34, -1169.94}, {4640.30, 8.4, -1143.64}}, .9);
    walk({{4626.15, 6.79, -526.96}, {4627.76, 9.19, -531.85}}, .51, 2.);
    // Keep the returns and clerestories reachable, with solid glass overhead.
    V start(4547.31, 8.34, -1169.49), dir = glm::normalize(V(90.8, 0, 25.24)), side = glm::cross(dir, up);
    for (double u : {26.51, 52.22, 65.18}) {
        V q = start + u * dir + .57 * side;
        check(!map.intersects(q + 1. * up, q + 7.86 * up), "High window blocked", q);
        check(map.intersects(q + 7.86 * up, q + 13. * up), "Missing glass", q);
        for (double sign : {-1., 1.}) {
            V p = q - .57 * side + 1.62 * up;
            check(map.intersects(p, p + sign * 2. * side), "Missing display", p);
        }
    }
    for (V p :
         {V(4004., 8., -981.38), V(4295.39, 8., -924.5), V(4443., 8., -927.35), V(4480.44, 8., -970.46),
          V(4432., 8., -897.78), V(4531., 8., -1090.31), V(4584., 9., -1282.58), V(4607., 9., -1274.63),
          V(4670., 9., -1252.28), V(4553., 10., -1167.91), V(4585., 10., -1159.01), V(4630., 10., -1146.5)})
        check(map.intersects(p, p + 4. * up), "Missing ceiling", p);
    check(map.intersects({4966.5, 10.44, -363.09}, {4963.8, 10.44, -365.25}), "Archives gate",
          {4964.42, 10.44, -364.68});
    std::cout << sweeps << " sweeps, " << samples << " floor samples, " << bad << " failures\n";
    return bad != 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
