#include "halles_course.hpp"
#include <iostream>

using namespace ik;

int main() try {
    const auto &map = perthMap(true);
    int checks = 0, errors = 0;
    auto require = [&](bool ok, const char *why, V p) {
        ++checks;
        if (!ok) {
            std::cerr << why << " " << p.x << " " << p.y << " " << p.z << "\n";
            ++errors;
        }
    };
    auto floor = [&](V p, double tolerance) {
        Surface ground = map.below(p + .35 * up, .8);
        require(ground.supports() && std::abs(ground.point.y - p.y) < tolerance, "Sol", p);
    };
    auto sweep = [&](V a, V b) {
        for (auto [x, y] : {std::pair{a, b}, std::pair{b, a}}) {
            Surface hit;
            require(!map.intersects(x, y, V(hull, foot, hull), nullptr, &hit), "Obstacle", hit.point);
        }
    };
    auto route = [&](const char *name, std::initializer_list<V> points) {
        auto last = *points.begin();
        int before = errors;
        for (auto p : points) {
            floor(p, .31);
            if (last != p) {
                for (double y : {.55, 1.8, 2.52})
                    sweep(last + y * up, p + y * up);
            }
            last = p;
        }
        if (errors != before)
            std::cerr << name << " " << errors - before << " défauts\n";
    };
    floor({3078, 6.66, -1778}, .085);
    floor({3700, 36.84, -2772}, .085);
    floor({2934.57, 5.9, -1854.74}, .12);
    floor({4220.75, 14.5, -2301.33}, .15);
    route("Collin", {{3402.53, 34.81, -2835.18},
                     {3397.93, 34.6, -2823.72},
                     {3390.92, 33.73, -2806.16},
                     {3386.10, 33.35, -2794.09},
                     {3380.48, 32.62, -2780.05}});
    route("Briare", {{3904.83, 13.03, -2237.22},
                     {3912.25, 13.50, -2227.33},
                     {3915.11, 13.62, -2223.18},
                     {3928.28, 14.18, -2221.35},
                     {3967.8, 13.32, -2215.86},
                     {4020.49, 11.94, -2208.55}});
    route("Thomas", {{4254, 7.23, -1970.92}, {4277.5, 6.69, -1967.73}});
    route("Coquatrix", {{2826, 7.6, -1604.82},
                        {2849, 8.02, -1602.84},
                        {2886.27, 8.34, -1599.61},
                        {2889.46, 8.36, -1591.01}});
    route("Jouvet", {{2882.58, 8.34, -1609.56}, {2886.27, 8.34, -1599.61}});
    route("Havre", {{2722.54, 5.49, -2020.05},
                    {2752.07, 6, -2018.55},
                    {2802.33, 6.2, -2016.00},
                    {2842.04, 6.25, -2013.97}});
    route("Saint-Lazare", {{2752.07, 6, -2018.55}, {2752.4, 5.77, -2057.68}});
    route("Caumartin", {{2812.82, 6.25, -2015.91},
                        {2812.72, 6.25, -2011.48},
                        {2824.41, 6.28, -2010.82},
                        {2824.64, 6.25, -2015.13}});
    route("Godon", {{3767.34, 25.06, -2458.19}, {3775.36, 27.7, -2482.27}, {3783.37, 30.53, -2506.34}});
    for (V p : {V{3514.86, 17, -2368.19}, V{2894.51, 9.5, -1579.27}, V{2777.25, 37, -2943.87},
                V{3495.87, 37, -2783.77}}) {
        V d{3, 0, 0};
        require(map.intersects(p - d, p + d) && map.intersects(p + d, p - d), "Socle", p);
    }
    const auto top = map.below({2909.57, 54, -1873.53}, 5);
    require(top && std::abs(top.point.y - 51.35) < .1, "Printemps", top.point);
    std::cout << checks << " contrôles, " << errors << " échecs\n";
    return errors > 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
