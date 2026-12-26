// Couloirs du Palais-Royal, coordonnées métriques du repère IGN de la cour.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
namespace {
V point(double u, double v) {
    constexpr double angle = .342085;
    return {3521.013 + u * cos(angle) - v * sin(angle), 7.16, -876.815 + u * sin(angle) + v * cos(angle)};
}
void check(bool good, V p, const char *name) {
    if (!good)
        throw std::runtime_error(std::string(name) + " at " + std::to_string(p.x) + ", " +
                                 std::to_string(p.y) + ", " + std::to_string(p.z));
}
} // namespace

int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, bays = 0;
    auto clear = [&](V a, V b) {
        for (int sense = 0; sense < 2; ++sense) {
            Surface hit;
            if (map.intersects(a, b, V(hull, foot, hull), nullptr, &hit))
                check(false, hit.point, "Obstruction");
            ++sweeps;
            std::swap(a, b);
        }
    };
    auto walk = [&](V a, V b, double offset) {
        const V axis = glm::normalize(b - a), side = glm::cross(axis, up);
        for (double d : {-offset, 0., offset}) {
            for (double h : {.39, 1.80, 3.14})
                clear(a + side * d + up * h, b + side * d + up * h);
            for (double t = .25; t < horiz(b - a); t += .33) {
                const V p = a + t * axis + d * side;
                const auto floor = map.below(p + .29 * up, .55);
                check(floor.supports() && abs(floor.point.y - p.y) < .15, p, "Paving");
                ++floors;
            }
        }
    };
    const V sw = point(-48.10, 113.86), nw = point(-49.50, -116.73), ne = point(48.55, -115.45),
            se = point(46.86, 113.86);
    walk(sw, nw, .72);
    walk(nw, ne, .72);
    walk(ne, se, .72);
    walk(se, sw, .46);
    walk(point(-35.68, 107), point(-35.37, 211.4), .66);
    walk(point(33.83, 106), point(33.86, 189.4), .65);
    walk(point(-35.64, 139.40), point(33.75, 139.40), .49);

    // Les refends sont partis. Les piles, seuils et fonds de boutiques restent solides.
    auto facade = [&](V a, V b, int count) {
        const auto side = glm::normalize(glm::cross(b - a, up));
        for (int i = 0; i < count; ++i) {
            V m = glm::mix(a, b, (i + .5) / count) + 1.60 * up;
            clear(m - 1.10 * side, m + 2.71 * side);
            check(map.intersects(m + 2.90 * side, m + 4.14 * side), m, "Glazing");
            V p = glm::mix(a, b, double(i) / count) + 1.60 * up;
            check(map.intersects(p - .45 * side, p + 1.15 * side), p, "Pier");
            V q = m + 3.70 * side;
            const auto sill = map.below(q, 1.68);
            check(sill.supports() && abs(sill.point.y - 7.246) < .014, q, "Threshold");
            ++bays;
        }
    };
    facade(point(-47.54, -114.79), point(-46.12, 111.89), 71);
    facade(point(46.44, -113.54), point(-47.54, -114.79), 30);
    facade(point(44.81, 111.89), point(46.44, -113.54), 71);
    std::cout << sweeps << " sweeps, " << floors << " floor samples, " << bays << " arcade bays\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
