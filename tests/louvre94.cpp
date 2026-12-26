// Right bank of the Seine. Verify the three stairways, both levels of the
// Louvre ramp, and the new upper rail on the river side of the Tuileries cut.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0, stops = 0, errors = 0;
    auto require = [&](bool ok, const char *why, V p) {
        if (!ok && ++errors < 16)
            std::cerr << why << " at " << p.x << ", " << p.y << ", " << p.z << '\n';
    };
    auto floor = [&](V p, double tolerance) {
        auto g = map.below(p + up * tolerance, tolerance * 2);
        require(g.supports() && abs(g.point.y - p.y) < tolerance, "Wrong step", p);
        ++floors;
    };
    auto flight = [&](V a, V b) {
        const V drone(hull, foot, hull);
        require(!map.intersects(a, b, drone) && !map.intersects(b, a, drone), "Blocked flight", a);
        sweeps += 2;
    };
    auto stop = [&](V a, V b) {
        require(map.intersects(a, b), "Missing surface", a);
        ++stops;
    };
    auto stair = [&](bool twin, double start, double toe, int count) {
        V origin = twin ? V(3470.919, 0., -231.032) : V(3072.044, 0., -357.692);
        V along = glm::normalize(twin ? V(20.91, 0., 2.722) : V(11.352, 0., 4.077));
        V side = glm::cross(along, up);
        double upper = twin ? 6.81 : 8.08, lower = twin ? 2.24 : 2.39;
        double run = (toe - start) / (count - 1), rise = (upper - lower) / count;
        auto at = [&](double u, double v, double y) { return origin + along * u + side * v + up * y; };
        for (double offset : {-.31, 0., .31}) {
            V prev = at(start - .5 * run, offset, upper);
            floor(prev, .018);
            for (int step = 1; step <= count; ++step) {
                V next = at(start + (step - .5) * run, offset, upper - step * rise);
                floor(next, .018);
                for (double h : {.42, 1.2, 1.8})
                    flight(prev + up * h, next + up * h);
                prev = next;
            }
        }
        // Open landing, stair-side support wall, and quay-top grille.
        double mid = (start + toe) * .5;
        V a = at(twin ? 0. : -1., 0., upper);
        for (double h : {.46, 1.2, 1.8})
            flight(a + h * up, a + h * up - 2.25 * side);
        stop(at(mid, 0., upper - .67), at(mid, -1.7, upper - .67));
        stop(at(mid, 0., upper + 1.065), at(mid, -1.7, upper + 1.065));
        if (twin)
            stop(at(mid, 0., (lower + upper) * .5 + .946), at(mid, 1., (lower + upper) * .5 + .946));
        V b = at(toe + run, 0., lower);
        flight(b + .48 * up, b + .48 * up + 1.55 * side);
    };
    stair(true, -1.92, -11.05, 29);
    stair(true, 1.51, 10.76, 27);
    stair(false, .15, 11.65, 35);

    const V d = glm::normalize(V(83.44, 0., 27.72));
    const V n = glm::cross(d, up);
    // Keep the service ramp and the lower towpath independently accessible.
    V prev(3339.667, 5.34, -263.641);
    for (V p : {V(3345.361, 4.69, -261.749), V(3351.055, 4.06, -259.858), V(3356.749, 3.46, -257.966),
                V(3362.443, 2.81, -256.074)}) {
        floor(p, .12);
        stop(p + .47 * up, p + .47 * up + 2.55 * n);
        V upper = p + (6.17 - p.y) * up;
        stop(upper + .47 * up, upper + .47 * up - 2.55 * n);
        for (double h : {.42, 1.2, 1.8}) {
            flight(prev + h * up, p + h * up);
            flight(prev + 3.45 * n + (1.84 + h - prev.y) * up, p + 3.45 * n + (1.84 + h - p.y) * up);
        }
        prev = p;
    }
    const V normal = glm::normalize(V(-81.26, 0., 158.99));
    for (V p : {V(2822.316, 5.63, -495.607), V(2843.687, 4.60, -484.685), V(2865.057, 3.53, -473.762)}) {
        V q = p + 4.4 * normal;
        auto g = map.below(q + 5. * up, 5.);
        require(g.supports() && g.point.y - p.y > 1.6, "Missing high quay", q);
        V high = V(q.x, g.point.y, q.z);
        stop(high + 1.08 * up, high + 1.08 * up - 1.6 * normal);
        flight(p + .5 * up - normal, p + .5 * up + normal);
        flight(high + .5 * up, high + .5 * up + normal);
    }
    std::cout << floors << " floor checks, " << sweeps << " sweeps, " << stops << " contacts, " << errors
              << " errors\n";
    return errors != 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
