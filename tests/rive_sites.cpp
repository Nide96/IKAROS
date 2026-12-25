// Public street and court clearances, verified against the installed city.
#include "sim.hpp"
#include "mesh.hpp"
#include <iostream>

using namespace ik;
namespace {
struct Frame {
    double x, z, a;
    V at(double u, double v, double y) const {
        return {x + cos(a) * u - sin(a) * v, y, z + sin(a) * u + cos(a) * v};
    }
};
constexpr Frame shops{4059.01, -84.69, .392}, wall{5162.52, 405.61, -1.053};
} // namespace

int main() try {
    const auto &map = perthMap(true);
    int tried = 0, failed = 0;
    auto check = [&](bool ok, const char *why) {
        ++tried;
        if (!ok) {
            std::cerr << why << '\n';
            ++failed;
        }
    };
    auto sweep = [&](V a, V b, bool expected, const char *why) {
        for (int i = 0; i < 2; ++i) {
            Surface s;
            bool hit = map.intersects(a, b, V(hull, foot, hull), nullptr, &s);
            if (hit && !expected)
                std::cerr << s.point.x << ' ' << s.point.y << ' ' << s.point.z << " • ";
            check(hit == expected, why);
            std::swap(a, b);
        }
    };
    // At v=8.12 the swept hull clips the existing street furniture beside
    // Casa Nova. Test both the unobstructed aisle and its physical edge.
    for (double z : {7.38, 7.57, 7.77})
        for (double h : {9.45, 10.22, 10.73})
            sweep(shops.at(-21, z, h), shops.at(43.6, z, h), false, "Plant market aisle");
    for (double h : {9.45, 10.22, 10.73})
        sweep(shops.at(-20, 8.12, h), shops.at(-8, 8.12, h), true, "Market street furniture");
    for (double h : {9.45, 10.22, 10.73})
        sweep(shops.at(-20, 7.92, h), shops.at(-8, 7.92, h), h > 10., "Market edge clearance");
    for (double x : {-18., -3.85, 4.4, 11.3, 39.2}) {
        sweep(shops.at(x, 5.63, 10.27), shops.at(x, 5.63, 13.4), true, "Fabric canopy");
        sweep(shops.at(x, 7.16, 10.09), shops.at(x, 3.8, 10.09), true, "Shop front");
    }
    for (double x : {-53., -37., -18., -4., 0., 4., 17., 34., 44., 52., 63.}) {
        sweep(wall.at(x, 4.11, 11.4), wall.at(x, -.97, 11.4), true, "Historic wall");
    }
    for (double h : {9.82, 11.72, 12.15}) {
        for (double v : {18.1, 18.55, 19.1}) {
            sweep(wall.at(-23, v, h), wall.at(48, v, h), false, "Clear lane beside running track");
        }
        sweep(wall.at(-26.1, 20.1, h), wall.at(-26.1, 27.2, h), false, "Charlemagne west gate");
        sweep(wall.at(54.9, 22.3, h), wall.at(54.9, 29.3, h), false, "Charlemagne east gate");
    }
    sweep(wall.at(15., 22.9, 9.3), wall.at(15., 26.5, 9.3), true, "Outer fence");
    sweep(wall.at(15., 22.9, 12.3), wall.at(15., 26.5, 12.3), false, "Above outer fence");
    sweep(wall.at(8.97, 8.1, 12), wall.at(8.97, 8.1, 9.45), true, "Goal crossbar");
    sweep(wall.at(12., 8.1, 9.1), wall.at(8.45, 8.1, 9.1), false, "Goal mouth");
    sweep(wall.at(8.45, 8.1, 9.1), wall.at(6.3, 8.1, 9.1), true, "Backstop");
    sweep(wall.at(44.99, 17.1, 9.5), wall.at(44.99, 11.1, 9.5), false, "Circular pitch entrance");
    for (int u = -52; u < 50; u += 2)
        for (double v : {3., 7., 10., 13., 16., 20.}) {
            if (v == 20 && u < -22)
                continue;
            V a = wall.at(u, v, 8.33);
            auto h = map.below(a, .84);
            check(h && std::abs(h.point.y - (8.09 - .011 * v)) < .19, "Sports surface discontinuity");
        }
    std::cout << tried - failed << " / " << tried << " street and court checks passed\n";
    return failed ? 1 : 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
