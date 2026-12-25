// CPU only. Exercise the archived geometry with the real flight hull.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

namespace {
struct MironFrame {
    double x, z, angle;
    V operator()(double u, double v, double y) const {
        return {x + u * cos(angle) - v * sin(angle), y, z + u * sin(angle) + v * cos(angle)};
    }
};
const MironFrame houses{4908.77, 156.00, atan2(2.80, 9.52)}, hotel{5009.56, 196.92, atan2(3.39, 28.31)};
} // namespace

int main() try {
    const auto &map = perthMap(true);
    int checks = 0;
    auto passage = [&](V a, V b, bool hit, const char *why) {
        for (int i = 0; i < 2; ++i) {
            if (map.intersects(a, b, V(hull, foot, hull)) != hit)
                throw std::runtime_error(std::string(why) + " at Y=" + std::to_string(a.y));
            std::swap(a, b);
            ++checks;
        }
    };
    auto height = [&](V p, double expected, double tolerance, const char *why) {
        const auto s = map.below(p, 60.);
        if (!s || std::abs(s.point.y - expected) > tolerance)
            throw std::runtime_error(std::string(why) + " Y=" + std::to_string(s.point.y));
        ++checks;
    };

    // Distinct crests, a low section behind the corner and two closed shops.
    height(houses(-2.30, -4.58, 44), 28.81, .135, "Faucheur ridge");
    height(houses(2.39, -3.81, 44), 25.392, .135, "Mouton ridge");
    height(houses(3.87, -12.16, 42), 13.13, .061, "Cloche-Perce annex");
    height(houses(-2.56, 1.73, 11.8), 9.37, .11, "Shop threshold");
    for (double u : {-2.84, -1., 1.02, 2.38, 4.23}) {
        for (double y : {10.01, 11.23, 14.95, 19., 22.01})
            passage(houses(u, 3.8, y), houses(u, -.53, y), true, "Timber houses");
    }
    for (double y : {11., 12.14, 14.39, 18.86}) {
        passage(houses(-5., 1.43, y), houses(5.75, 1.43, y), false, "Old awning or balcony in street");
        passage(houses(6.23, 1.96, y), houses(6.23, -10.28, y), false, "Cloche-Perce alley");
        passage(houses(6.23, -3.46, y), houses(4.82, -3.46, y), true, "Half-timbered return");
    }
    passage(houses(2.39, .14, 26.), houses(2.39, .14, 27.44), false, "Merged gables");
    passage(houses(-2.3, .81, 26.5), houses(-2.3, -1.03, 26.5), true, "Upper gable");

    // Street door shut. A drone can descend into the court and enter the
    // vestibule from the two columns, up to the back of the walnut doors.
    for (double offset : {-.9, 0., .9}) {
        for (double y : {10.18, 11.66, 13.61}) {
            passage(hotel(14.24 + offset, -2.36, y), hotel(14.24 + offset, .39, y), false,
                    "Door recess sealed");
            passage(hotel(14.24 + offset, -2.36, y), hotel(14.24 + offset, 1.63, y), true,
                    "Beauvais double door");
            passage(hotel(13.18 + offset, 22.64, y), hotel(13.18 + offset, 16.76, y), false,
                    "Court colonnade");
            passage(hotel(13.18 + offset, 16.76, y), hotel(14.12 + offset, 1.81, y), false,
                    "Carriage vestibule");
        }
        passage(hotel(13.18 + offset, 22.64, 15.46), hotel(13.18 + offset, 15.8, 15.46), true,
                "Rotunda soffit");
        passage(hotel(13.18 + offset, 25., 42), hotel(13.18 + offset, 25., 10.12), false,
                "Court closed from above");
    }
    for (double x : {11.24, 15.12})
        passage(hotel(x, 19.41, 12.), hotel(x, 17.19, 12.), true, "Missing column");
    for (double y : {11., 15.87, 19.91}) {
        passage(hotel(13.08, 26.11, y), hotel(22., 26.11, y), true, "Missing east screen wall");
        passage(hotel(10.98, 25.9, y), hotel(17.16, 25.9, y), false, "East screen projects too far");
    }
    passage(hotel(14.24, -1.03, 15.42), hotel(14.24, -1.03, 16.58), true, "Curved balcony");
    height(hotel(6.4, 8.1, 42.), 33.98, .16, "Beauvais ridge");
    height(hotel(13.1, 20.55, 13.), 9.15, .048, "Column paving");
    height(hotel(13.1, 24.5, 13.), 9.23, .052, "Court paving");
    height(hotel(13.1, 32.8, 13.), 9.45, .065, "Apse paving");

    // Follow the OSM road centre, including the two bends on Miron.
    const V street[] = {{4873.35, 0, 153.54}, {4880.86, 0, 154.97}, {4900.08, 0, 158.9},
                        {4913.11, 0, 163.61}, {4950.18, 0, 180.89}, {4954.49, 0, 182.55},
                        {4967.86, 0, 187.76}, {4974.41, 0, 188.89}, {4981.65, 0, 189.18},
                        {4998.52, 0, 190.57}, {5038.33, 0, 194.06}};
    for (size_t i = 1; i < std::size(street); ++i)
        for (double y : {12.5, 14.4, 17.3})
            passage(street[i - 1] + y * up, street[i] + y * up, false, "François-Miron flight line");
    std::cout << checks << " Miron collision and height checks OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
