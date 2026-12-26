// Two porches, a private gate and the three ways down to the canal.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, stops = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto floor = [&](V p) {
        const auto ground = map.below(p + .13 * up, .28);
        require(ground.supports() && abs(ground.point.y - p.y) < .024, "Landing", p);
        ++floors;
    };
    auto stop = [&](V a, V b) {
        require(map.intersects(a, b), "Missing contact", a);
        ++stops;
    };
    auto fly = [&](V a, V b, double span) {
        const V side = glm::normalize(glm::cross(b - a, up));
        for (double d : {-span, 0., span})
            for (double y : {.55, 1.8, 2.38}) {
                V p = a + d * side + y * up, q = b + d * side + y * up;
                require(!map.intersects(p, q) && !map.intersects(q, p), "Corridor", p);
                sweeps += 2;
            }
    };
    auto porch = [&](V a, V d, double begin, double end, double span, double wall, double last) {
        d = glm::normalize(d);
        V p = a + begin * d, q = a + end * d;
        q.y = last;
        fly(p, q, span);
        floor(p);
        floor(q);
        V mid = (p + q) * .5 + 1.6 * up;
        stop(mid, mid + 3. * up);
        for (double r : {-wall, wall})
            stop(mid, mid + r * glm::cross(d, up));
    };
    porch({5434.25, 16.33, -2178.05}, {8.19, 0, -15.28}, -3.1, 18.6, .6, 1.88, 16.28);
    porch({5478.15, 15.95, -2178.84}, {6.26, 0, 3.73}, -2., 10.4, .74, 2.6, 15.45);
    const V metal{5424.38, 16.33, -2178.09}, m = glm::normalize(V(2.19, 0, -4.38));
    fly(metal + .44 * m, metal + 6.74 * m, .38);
    for (double u : {.4, 1.4, 2.4, 3.4, 4.})
        floor(metal + u * m + std::min(.005, -.06 + u * .08) * up);
    stop(metal + 6.8 * m + 1.6 * up, metal + 8.37 * m + 1.6 * up);
    for (double d : {-1., 1.}) {
        V p = metal + 2.25 * m + .98 * up;
        stop(p, p + d * glm::cross(m, up));
    }
    const V corner{5471.25, 16.29, -2153.21}, quay{5476.63, 16.29, -2152.91};
    const V canal = glm::normalize(V(7.92, 0, -13.13));
    fly({5463.38, 15.56, -2139.52}, corner, .42);
    fly(corner, quay, .35);
    fly(quay, quay + 14. * canal, .57);
    floor(corner);
    floor(quay);
    // Check both levels of the promenade, including contact below the handrail.
    const V right = glm::cross(canal, up);
    const V lower = quay + 3.45 * right - 1.32 * up;
    fly(lower, lower + 13. * canal + .22 * up, .45);
    for (double u : {0., 4., 8., 12.}) {
        V high = quay + u * canal + 1.4 * right;
        V low = lower + u * canal + .016 * u * up;
        floor(high);
        floor(low);
        stop(low + .56 * up, low + .56 * up - 1.7 * right);
    }
    V p = quay + 5. * canal + .98 * up;
    stop(p, p + 2.4 * glm::cross(canal, up));
    V path = glm::normalize(V(15.11, 0, -26.29));
    V parking = corner - 3.5 * path + 1.53 * up;
    stop(parking, parking + 1.69 * glm::cross(path, up));
    auto stairs = [&](V a, V d, double rise, double grade, double slopeStart) {
        d = glm::normalize(d);
        int n = 0;
        for (double start : {2.51, 6.34}) {
            for (int i = 0; i < 3; i++) {
                double u = start + .342 * i + .16;
                floor(a + u * d -
                      (rise * ++n + grade * std::max(0., u - slopeStart) / (8.35 - slopeStart)) * up);
            }
        }
        fly(a + 1.5 * d, a + 8.3 * d - (rise * 6 + grade) * up, .4);
        stop(a + 3.46 * d + (1. - rise * 3) * up,
             a + 3.46 * d + (1. - rise * 3) * up + 1.3 * glm::cross(d, up));
    };
    stairs({5467.29, 15.9, -2146.31}, {7.20, 0, 4.13}, .153, .07, 5.5);
    stairs({5463.38, 15.56, -2139.52}, {7.13, 0, 4.17}, .12, .01, 1.33);
    const V top{5484.55, 16.27, -2166.04}, d = glm::normalize(V(1.41, 0, -2.4));
    for (int i = 0; i < 7; i++)
        floor(top + (.33 + i * .388) * d - .16 * (i + 1) * up);
    fly(top - .6 * d, top + 3.1 * d - 1.12 * up, .75);
    V wall{5432.70, 18.03, -2175.39}, w = glm::normalize(V(38.55, 0, 22.18));
    for (int i = 0; i < 12; i++) {
        V q = wall + (2.25 + (i + .5) * 3.61) * w;
        stop(q, q - 1.9 * glm::cross(w, up));
    }
    V centre{5435.24, 16.24, -2150.67};
    stop(centre + V(2.83, 0, 0), centre);
    std::cout << sweeps << " sweeps, " << floors << " floor checks, " << stops << " contacts\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
