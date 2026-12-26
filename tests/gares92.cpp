#include "halles_course.hpp"
#include <iostream>
using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0, stops = 0;
    int failures = 0;
    auto require = [&](bool ok, const char *why, V p) {
        if (!ok) {
            std::cerr << why << " " << p.x << " " << p.y << " " << p.z << "\n";
            ++failures;
        }
    };
    auto floor = [&](V p) {
        Surface ground = map.below(p + .2 * up, .4);
        require(ground.supports() && std::abs(ground.point.y - p.y) < .022, "Floor", p);
        ++floors;
    };
    auto clear = [&](V a, V b) {
        Surface hit;
        bool forward = map.intersects(a, b, V(hull, foot, hull), nullptr, &hit);
        require(!forward, "Passage forward", hit.point);
        bool reverse = map.intersects(b, a, V(hull, foot, hull), nullptr, &hit);
        require(!reverse, "Passage reverse", hit.point);
        sweeps += 2;
    };
    auto stop = [&](V a, V b) {
        require(map.intersects(a, b) && map.intersects(b, a), "Wall", a);
        stops += 2;
    };
    auto porch = [&](V p, V q, double a, double b, double width) {
        V axis = glm::normalize((q - p) * V(1, 0, 1)), side = glm::cross(axis, up);
        V start = p + a * axis, end = q * V(0, 1, 0) + p * V(1, 0, 1) + b * axis;
        for (double d : {-.65, 0., .65}) {
            for (double h : {.36, 1.8, 2.52}) {
                clear(start - 1.6 * axis + d * side + h * up, end + 1.6 * axis + d * side + h * up);
            }
            for (double t : {0., .25, .5, .75, 1.})
                floor(glm::mix(start, end, t) + d * side);
        }
        // Approach each wall and the soffit from inside and outside.
        for (double f : {.18, .5, .82}) {
            V mid = glm::mix(start, end, f) + 1.5 * up;
            for (double v : {-1., 1.})
                stop(mid, mid + (width + .35) * v * side);
            stop(mid, mid + 4. * up);
        }
    };
    porch({4708.33, 20.23, -2141.69}, {4707.17, 20.44, -2131.73}, -0.01, 10.04, 1.63); // 111755373
    porch({5348.99, 8.29, -1325.99}, {5356.72, 8.09, -1331.92}, 0.53, 10.3, 1.54);     // 112622679
    porch({4537.5, 9.23, -1685.65}, {4522.59, 9.53, -1644.58}, -0.93, 42.71, 1.83);    // 111652417
    porch({4711.36, 7.59, -1677.58}, {4707.74, 7.64, -1679.09}, 0.36, 4.26, 1.56);     // 111652422
    porch({5353.06, 16.13, -2120.12}, {5358.24, 15.78, -2117.94}, -0.93, 4.7, 1.81);   // 475453509
    porch({5231.51, 6.75, -1551.42}, {5237.02, 6.87, -1560.75}, 0.74, 11.64, 1.78);    // 112631446
    porch({5773.2, 22.41, -2210.79}, {5777.83, 22.47, -2218.06}, 0.03, 8.64, 1.94);    // 688719921
    porch({5805.54, 24.96, -2392.59}, {5812.67, 25.09, -2401.03}, -0.01, 11.06, 2.31); // 112705279
    porch({5769.24, 23.35, -2309.17}, {5768.25, 23.54, -2321.71}, 0.17, 12.58, 2.06);  // 241759537
    porch({5411.16, 16.28, -2138.52}, {5404.17, 16.1, -2126.24}, 0.48, 14.61, 1.92);   // 112713347
    porch({5437.74, 14.53, -2085.91}, {5425.54, 14.73, -2092.94}, 0.87, 14.97, 1.92);  // 575284527
    porch({4823.27, 18.41, -2145.35}, {4821.97, 18.31, -2135.28}, -0.01, 10.16, 1.47); // 111755374
    porch({4944.0, 7.79, -1543.69}, {4932.71, 7.75, -1549.24}, 0.05, 12.56, 1.68);     // 111764033
    porch({4288.08, 7.11, -1808.99}, {4275.85, 6.78, -1810.19}, -0.09, 12.49, 2.77);   // 69236725
    porch({5069.57, 11.84, -1321.66}, {5065.03, 11.96, -1307.47}, -0.01, 14.75, 2.92); // 182573663
    // On the two wider streets, inspect each narrow pavement above
    // the gutter. The carriageway remains lower than the pedestrian strip.
    auto kerbs = [&](V a, V d, double width) {
        V axis = glm::normalize(d), side = glm::cross(axis, up);
        for (double off : {-width, width})
            floor(a + off * side + .085 * up);
    };
    kerbs({5067.324, 11.90, -1314.640}, {-4.54, 0, 14.19}, 2.4);
    kerbs({4281.91, 6.945, -1809.60}, {-12.23, 0, -1.2}, 2.31);
    auto flight = [&](V start, V direction, double first, double pitch, int count, double rise, double offset,
                      double rail) {
        auto axis = glm::normalize(direction), side = glm::cross(axis, up);
        for (int j = 0; j < count; ++j)
            for (double d : {-.82, .82}) {
                V p = start + (first + (j + .48) * pitch) * axis + (offset + d) * side + (j + 1) * rise * up;
                floor(p);
            }
        // The rail itself remains a collision surface.
        double finish = (count - 1) * pitch + .012;
        V post = start + (first + .5 * finish) * axis + rail * side + (.93 + .5 * count * rise) * up;
        stop(post - .5 * side, post + .5 * side);
        for (double d : {-.82, .82})
            for (double h : {.52, 1.8, 2.5}) {
                V p = start + (first - .06) * axis + (offset + d) * side + h * up;
                clear(p, p + pitch * count * axis + rise * count * up);
            }
    };
    V a{5357.38, 16.79, -2176.75}, b{-25.56, 0, -19.78};
    flight(a, b, .14, .3, 11, .16, -.3, -.3);
    flight(a + 1.8 * up, b, 8.91, .307, 11, .16, -1.62, -1.62);
    flight(a + 3.62 * up, b, 22.36, .317, 10, .157, -.31, -.31);
    flight({4959.38, 11.56, -1290.16}, {61.72, 0, 14.92}, -4.03, .272, 15, .14, 0, 1.93);
    // Verdun: leave the rows of trees and lamps solid, bypass them on
    // both sides, in either direction, without dipping through the terrain.
    V ver{5344.98, 16.55, -2138.77}, e = glm::normalize(V(35.25, 0, -16.89)), n = glm::cross(e, up);
    for (double d : {-1.6, 1.58}) {
        for (double h : {.39, 1.72})
            clear(ver + d * n + h * up, ver + d * n + 34. * e + h * up);
        for (double u : {9., 13., 18.5})
            floor(ver + u * e + d * n - .09 * up);
    }
    for (double u : {3.53, 11.95}) {
        V p = ver + e * u + 1.25 * up;
        stop(p - 1.6 * n, p + 1.6 * n);
    }
    // Rue d'Hauteville and the upper boulevard Saint-Martin.
    V haute{4396.6, 0, -1508.3}, axis = glm::normalize(V(6.74, 0, -38.));
    for (auto [u, y] : {std::pair{10., 10.77}, {15., 10.39}, {19., 10.14}, {24., 10.07}, {27., 10.05}})
        floor(haute + u * axis + y * up);
    clear(haute + 10. * axis + 11.34 * up, haute + 27. * axis + 10.52 * up);
    V martin{4959.38, 0, -1290.16}, east = glm::normalize(V(61.72, 0, 14.92));
    for (auto [u, y] : {std::pair{4., 13.78}, {29., 14.28}, {44., 14.63}, {52., 14.84}})
        floor(martin + u * east + y * up);
    clear(martin + 3. * east + 14.34 * up, martin + 55. * east + 15.48 * up);
    std::cout << floors << " floor checks, " << sweeps << " sweeps, " << stops << " contacts, " << failures
              << " failures\n";
    return failures > 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
