// Panoramas. Sweep the actual drone hull in both directions along every branch.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, levels = 0, contacts = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto span = [&](V a, V b) {
        double length = horiz(b - a);
        V side = glm::normalize(glm::cross(b - a, up));
        for (double offset : {-.48, 0., .48})
            for (double h : {.45, 1.8, 2.23}) {
                V p = a + offset * side + h * up;
                V q = b + offset * side + h * up;
                for (int sense = 0; sense < 2; ++sense) {
                    Surface hit;
                    bool blocked = map.intersects(p, q, V(hull, foot, hull), nullptr, &hit);
                    require(!blocked, "Obstruction", hit.point);
                    std::swap(p, q);
                    ++sweeps;
                }
            }
        for (double u = .15; u < length; u += .25) {
            V p = glm::mix(a, b, u / length);
            for (double d : {-.78, 0., .78}) {
                V pos = p + d * side;
                auto ground = map.below(pos + .25 * up, .5);
                require(ground.supports() && abs(ground.point.y - pos.y) < .13, "Floor", pos);
                ++levels;
            }
            if (u > 3. && u < length - 3.) {
                V q = p + 1.57 * up;
                for (double d : {-1.86, 1.86}) {
                    require(map.intersects(q, q + d * side), "Wall", q);
                    ++contacts;
                }
                require(map.intersects(q, q + 10. * up), "Roof", q);
            }
        }
    };
    V west(3785.23, 10.02, -1501.44), east(3827.55, 9.66, -1493.77);
    V mont(3801.14, 10.052, -1498.36), var(3807.55, 10.278, -1530.88);
    V nw(3791.89, 10.171, -1534.48), ne(3832.43, 10.02, -1525.);
    span(west, mont);
    span(mont, east);
    span(east, {3876.30, 8.86, -1486.49});
    span({3781.53, 10.1, -1536.85}, nw);
    span(nw, var);
    span(var, ne);
    span({3780.23, 9.91, -1474.68}, west);
    span(west, nw);
    span({3823.19, 9.32, -1467.59}, east);
    span(east, ne);
    // Check both pitches at their expected elevations. A generic covered
    // corridor would pass the overhead contact test but fail these checks.
    int panes = 0;
    auto ridge = [&](V a, V b, double first, double last, double y) {
        V along = glm::normalize(V(b.x - a.x, 0., b.z - a.z));
        V side = glm::cross(along, up);
        for (double u = first + .4; u < last - .4; u += .4) {
            for (double d : {-.54, .54}) {
                V q = a + u * along + d * side;
                q.y = y;
                require(map.intersects(q + .19 * up, q - 1.08 * up), "Glazing", q);
                require(!map.intersects(q - 2.2 * up, q - 4.1 * up), "Headroom", q);
                ++panes;
            }
        }
    };
    ridge(mont, east, 3., 24.7, 19.75);
    ridge(east, {3874.22, 8.86, -1486.80}, 2., 8.5, 19.7);
    ridge(east, {3874.22, 8.86, -1486.80}, 9.5, 33.25, 18.65);
    ridge({3781.53, 10.10, -1536.85}, var, 13., 23.6, 19.86);
    ridge(var, ne, 3., 23., 19.2);
    ridge(east, ne, 10., 28.4, 19.24);
    std::cout << panes << " glazing checks, " << sweeps << " sweeps, " << levels << " support points, "
              << contacts << " wall contacts\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
