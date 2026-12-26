// Street thresholds, retaining walls and the skew passage on Boulevard de Magenta.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto floor = [&](V p) {
        Surface ground = map.below(p + .25 * up, .5);
        require(ground.supports() && abs(ground.point.y - p.y) < .034, "Floor", p);
        ++floors;
    };
    auto run = [&](V start, V end, double a, double b, double offset, double width, bool vault,
                   double canopySpan = .55) {
        const V axis = glm::normalize((end - start) * V(1, 0, 1)), side = glm::cross(axis, up);
        const V p = start + a * axis + offset * side;
        const V q = start + b * axis + offset * side + (end.y - start.y) * up;
        for (double d : {-.55, 0., .55}) {
            for (double h : {.56, 1.8, 2.52}) {
                double shift = h > 1.8 ? d * canopySpan / .55 : d;
                V x = p + shift * side + h * up, y = q + shift * side + h * up;
                require(!map.intersects(x, y) && !map.intersects(y, x), "Passage", x);
                sweeps += 2;
            }
        }
        floor(p);
        floor(q);
        V mid = (p + q) * .5 + up * 1.8;
        if (vault) {
            for (double d : {-width, width})
                require(map.intersects(mid, mid + d * side), "Pier", mid);
            require(map.intersects(mid, mid + 4. * up), "Roof", mid);
        } else {
            V probe = mid - 1.6 * up;
            require(map.intersects(probe, probe + width * side), "Wall", probe);
        }
    };
    run({4891.94, 7.97, -1502.7}, {4881.36, 8.13, -1506.92}, -2, 14, 0, 2.65, true);
    run({4699.95, 8.12, -1577.83}, {4688.96, 7.763, -1581.99}, -2, 14, 0, 2.25, true);
    run({4699.95, 8.23, -1577.83}, {4688.96, 8.23, -1581.99}, -29, -19, 0, 1.75, true);
    run({5065.59, 10.49, -1878.58}, {5058.72, 10.54, -1882.57}, -2, 10, 0, 2., true);
    for (double d : {-.99, 2.12})
        run({5083.22, 9.13, -1788.64}, {5086.58, 9.43, -1801.29}, -2, 18, d, 1.48, true);
    run({4690.15, 17.33, -2018.5}, {4707.72, 16.79, -2012.53}, 0, 24, 0, 2.4, false);
    run({4517.34, 19.1, -2345.45}, {4519.62, 20.0, -2355.52}, 0, 12, 0, 2.4, false);
    run({4589.35, 19.74, -2332.14}, {4590.41, 20.38, -2344.94}, 0, 12, 0, -2.4, false);
    V a{5659.15, 0, -2262.82}, axis = glm::normalize(V(57.81, 0, -12.19)), side = glm::cross(axis, up);
    for (int u = 6; u < 57; u++) {
        V p = a + double(u) * axis;
        floor(p + 3.5 * side + 16.31 * up);
        V q = p + 18.0 * up;
        require(map.intersects(q + 3. * side, q + 1.9 * side), "Retaining wall", q);
    }
    run(a + 20.36 * up, a + 59. * axis + 21.05 * up, 5, 57, 0, 2.43, false, .22);
    // Keep the existing tree at the mouth of the promenade and its low crown.
    V limb = a + 7. * axis + .55 * side + 22.91 * up;
    require(map.intersects(limb - axis, limb + axis), "Crown", limb);
    std::cout << sweeps << " sweeps, " << floors << " floor checks\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
