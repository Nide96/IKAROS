// Static swept hull and cross-sections, including the two bends and the landings.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int through = 0, contacts = 0, levels = 0;
    auto span = [&](V a, V b, double left, double right, bool steps = false) {
        const double length = horiz(b - a);
        const V side = glm::normalize(glm::cross(b - a, up));
        auto require = [](bool ok, const char *what, V p) {
            if (!ok)
                throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                         std::to_string(p.y) + ", " + std::to_string(p.z));
        };
        for (double offset : {-.7, 0., .7})
            for (double h : {.35, 1.8, 2.38, 3.}) {
                if (steps && !offset && h < 1.)
                    continue; // central handrail
                V p = a + offset * side + h * up;
                V q = b + offset * side + h * up;
                for (int sense = 0; sense < 2; ++sense) {
                    Surface hit;
                    bool blocked = map.intersects(p, q, V(hull, foot, hull), nullptr, &hit);
                    require(!blocked, "Obstruction", hit.point);
                    std::swap(p, q);
                    ++through;
                }
            }
        for (double u = left; u < length - right; u += .25) {
            V p = glm::mix(a, b, u / length);
            for (double d : {-.87, 0., .87}) {
                if (steps)
                    break;
                V pos = p + d * side;
                auto ground = map.below(pos + .22 * up, .45);
                require(ground.supports() && abs(ground.point.y - pos.y) < .1, "Floor", pos);
                ++levels;
            }
            for (double d : {-2.55, 2.55}) {
                V q = p + 1.57 * up;
                // Two cross-galleries replace the former grilles, keeping their jambs.
                double gap = std::min(horiz(q - V(3801.14, 0., -1498.36)),
                                      horiz(q - V(3807.55, 0., -1530.88)));
                if (gap <= 1.)
                    require(!map.intersects(q, q + d * side), "Transverse gallery", q);
                else if (gap >= 1.55)
                    require(map.intersects(q, q + d * side), d < 0 ? "West wall" : "East wall", q);
                else
                    continue;
                ++contacts;
            }
        }
    };
    V a(3797.01, 9.88, -1473.41), b(3801.14, 10.052, -1498.36), c(3821.50, 10.77, -1601.77);
    V d(3828.79, 10.38, -1635.93), e(3851.94, 9.86, -1721.68), f(3841.86, 8.21, -1723.86);
    V g(3852., 7.41, -1765.64), h(3854.15, 7.07, -1777.05), j(3863.83, 6.24, -1846.86),
        k(3871.52, 5.88, -1852.49);
    auto extend = [](V p, V q) { return p + 1.25 * glm::normalize(p - q); };
    span(extend(a, b), b, .85, 0.);
    span(b, extend(c, b), 0., 2.25);
    span(extend(d, e), e, 1.58, 2.55);
    V across = glm::normalize(V(f.x - e.x, 0, f.z - e.z));
    V top = e + 3.35 * across, footstep = e + 6.95 * across - 1.65 * up;
    span(e, top, 2.2, 0., true);
    span(top, footstep, 0., 0., true);
    span(footstep, f, 0., 2.2, true);
    span(f, extend(g, f), 2.52, 1.7);
    span(extend(h, j), j, 1.57, 2.4);
    span(j, extend(k, j), 1.72, 1.57);
    for (int i = 0; i < 10; ++i) {
        V p = top + (.18 + .36 * i) * across - .165 * (i + 1) * up;
        if (!map.intersects(p + 1.18 * up, p + .52 * up))
            throw std::runtime_error("Handrail missing");
    }
    std::cout << through << " sweeps, " << levels << " support points, " << contacts
              << " wall contacts, 10 handrail probes\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
