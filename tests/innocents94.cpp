// Street-level regressions on the assembled Paris map. No graphics API.
#include "halles_course.hpp"
#include "terrace_paths.hpp"
#include "street_motion.hpp"
#include <iostream>

using namespace ik;
int main() {
    const auto &map = perthMap(true);
    int errors = 0, checks = 0;
    auto check = [&](bool ok, const char *what, V p) {
        ++checks;
        if (!ok) {
            ++errors;
            std::cerr << what << " " << p.x << " " << p.y << " " << p.z << "\n";
        }
    };
    auto sweep = [&](V a, V b, bool blocked = false) {
        V ext(hull, foot, hull);
        check(map.intersects(a, b, ext) == blocked, "out", a);
        check(map.intersects(b, a, ext) == blocked, "back", b);
    };
    auto left = map.metro.load(2032), right = map.metro.load(2033);
    auto surface = [&](V pos, int id, int tag) {
        for (auto batch : {&left, &right})
            for (size_t k = 0; k + 2 < batch->size(); k += 3) {
                auto &a = (*batch)[k];
                if (a.id != id || a.params != tag)
                    continue;
                auto edge = [&](int i, int j) {
                    auto p = (*batch)[k + i].p, q = (*batch)[k + j].p;
                    return (pos.x - p.x) * (q.z - p.z) - (pos.z - p.z) * (q.x - p.x);
                };
                double u = edge(0, 1), v = edge(1, 2), w = edge(2, 0);
                if ((std::min({u, v, w}) >= 0 || std::max({u, v, w}) <= 0) && abs(u + v + w) > .00001)
                    return true;
            }
        return false;
    };
    for (auto [a, b] : {std::pair{V(4187.65, 0, -77.27), V(4193.58, 0, -91.71)},
                        std::pair{V(4209.38, 0, -67.83), V(4215.47, 0, -82.58)},
                        std::pair{V(4229.38, 0, -60.12), V(4235.83, 0, -74.55)},
                        std::pair{V(4232.09, 0, -55.94), V(4249.31, 0, -48.66)},
                        std::pair{V(4194.71, 0, -69.35), V(4198.69, 0, -67.71)},
                        std::pair{V(4179.69, 0, -28.87), V(4183.89, 0, -27.93)}}) {
        V d = glm::normalize(b - a);
        for (V p : {a - .52 * d, b + .52 * d})
            check(surface(p, 36, 6), "tactile", p);
        for (double t : {.15, .5, .85}) {
            V p = a + (b - a) * t;
            check(surface(p, 5, 202), "crossing", p);
        }
        auto h = map.below(a + 13. * up, 7.);
        auto k = map.below(b + 13. * up, 7.);
        check(h.supports() && k.supports(), "pavement", a);
        for (double height : {.53, 1.8})
            sweep(h.point + height * up, k.point + height * up);
    }
    for (V p : {V(4253.31, 9.3, -389.90), V(4271.60, 9.3, -398.82), V(4277.02, 9.3, -374.83),
                V(4278.46, 9.3, -378.76), V(4280.93, 9.3, -385.50), V(4266.65, 9.3, -372.12),
                V(4255.98, 9.3, -375.95)}) {
        auto hit = map.below(p, 1.);
        check(hit.supports() && abs(hit.point.y - 8.94) < .17, "seat", hit.point);
        sweep(p, p - .7 * up, true);
    }
    // Preserve the actual pedestrian corridors and both terrace approaches.
    for (int id : {38, 39, 40}) {
        const auto &c = paris_walk::courses[id];
        const V a(c.start.x, 8.86, c.start.y);
        const V b = a + double(c.length) * V(c.axis.x, 0., c.axis.y);
        sweep(a, b);
        sweep(a + 1.4 * up, b + 1.4 * up);
        // Probe both lanes and both semicircles, including shoulder clearance.
        for (double s = 0; s < 2 * (c.length + pi * c.radius); s += .04) {
            V p(paris_walk::locate(c, float(s)).point);
            check(!map.intersects(p + .235 * up, p + 2.36 * up, V(.60, .175, .60)), "bench clearance", p);
        }
    }
    for (unsigned opt : {0u, 1u})
        for (const auto &step : cafe::approach(true, opt)) {
            auto p = V(step.point);
            check(!map.intersects(p + .13 * up, p + 1.75 * up, V(.13, .01, .13)), "terrace", p);
        }
    sweep({4176.62, 9.2, -379.85}, {4180.56, 9.2, -379.12}, true);
    sweep({4174.8, 9.24, -377.21}, {4205.7, 9.24, -371.5});
    std::cout << checks << " checks, " << errors << " errors\n";
    return errors != 0;
}
