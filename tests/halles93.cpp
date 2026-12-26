// Street geometry as loaded by the simulator. No renderer or GPU needed.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

int main() {
    const auto &map = perthMap(true);
    int checks = 0, errors = 0;
    auto check = [&](bool ok, const char *what, V p) {
        ++checks;
        if (!ok && ++errors < 18)
            std::cerr << what << " " << p.x << " " << p.y << " " << p.z << "\n";
    };
    auto sweep = [&](V a, V b, bool blocked = false) {
        V ext(hull, foot, hull);
        check(map.intersects(a, b, ext) == blocked, blocked ? "missing contact" : "obstructed", a);
        check(map.intersects(b, a, ext) == blocked,
              blocked ? "missing reverse contact" : "reverse obstructed", b);
    };
    // Sweep the real drone volume in both directions. Check both the
    // envelope of the opening and the solid piers above and beside it.
    auto porch = [&](V a, V b, double half, double ceiling) {
        V side = glm::normalize(glm::cross(b - a, up));
        for (double offset : {-half, 0., half})
            for (double h : {.42, 1.8, 2.38})
                sweep(a + offset * side + h * up, b + offset * side + h * up);
        V middle = (a + b) * .5 + 1.6 * up;
        sweep(middle, middle + side * (half + 1.35), true);
        sweep(middle, middle - side * (half + 1.35), true);
        sweep(middle, {middle.x, ceiling + .24, middle.z}, true);
    };
    porch({3925.21, 9.25, -458.87}, {3922.78, 9.57, -447.12}, .53, 12.52);
    porch({4129.1, 7.36, -746.81}, {4118.36, 7.24, -747.37}, .31, 10.18);
    // Outer gates on the private passage remain closed to the street.
    sweep({4099.97, 8.48, -748.32}, {4102.33, 8.48, -748.19}, true);
    sweep({4152.98, 8.65, -745.58}, {4149.45, 8.65, -745.76}, true);

    const V first(4216.12, 8.75, -353.48), last(4218.22, 8.52, -365.29);
    const V lateral = glm::normalize(glm::cross(last - first, up));
    for (double v : {-5.8, -.95, 3.90}) {
        V a = first + lateral * v;
        V b = last + lateral * v + V(.34, 0, -1.92);
        porch(a, b, .98, 13.56);
        sweep(a + 4.05 * up, b + 4.05 * up);
    }
    sweep(first + 1.8 * up, last + V(.49, 1.8, -2.77));
    auto path = [&](std::initializer_list<V> points) {
        V previous{};
        for (V p : points) {
            auto hit = map.below(p + .31 * up, .55);
            check(hit.supports() && abs(hit.point.y - p.y) < .105, "grade", p);
            if (previous.y > 0)
                for (double h : {.44, 1.8})
                    sweep(previous + h * up, hit.point + h * up);
            previous = hit.point;
        }
    };
    path({{3922.78, 9.57, -447.12}, {3920.41, 9.70, -435.02}, {3918.58, 9.84, -425.8}});
    path({{4029.65, 8.12, -510.21},
          {4032.54, 8.22, -509.12},
          {4035.43, 8.33, -508.03},
          {4042.71, 8.65, -505.29},
          {4044.85, 8.76, -504.48}});
    sweep({4035.43, 9.31, -508.03}, {4034.63, 9.31, -505.9}, true);
    // Clear the three pedestrian axes at eye level without losing contact
    // with the trunks where the crowns have been raised.
    path({{4290.90, 8.12, -646.70}, {4292.70, 8.14, -646.0}});
    path({{4301.10, 8.19, -631.90}, {4303.10, 8.19, -631.90}});
    path({{4173.30, 9.30, -246.40}, {4172., 9.31, -244.90}});
    for (V root : {V(4291.13, 8.17, -644.6), V(4302.77, 8.19, -633.16), V(4173.65, 9.34, -244.34)})
        sweep(root + V(-.56, .57, 0), root + V(.56, .57, 0), true);
    // Either fork from Pont Neuf must retain its grade under the pavements.
    path({{3782.16, 9.87, 15.70},
          {3788.06, 9.33, 19.34},
          {3806.93, 9.18, 30.54},
          {3848.31, 8.70, 87.66},
          {3851.86, 8.66, 92.55},
          {3857.18, 8.58, 99.9},
          {3860.43, 8.46, 102.92},
          {3875.29, 7.62, 111.34}});
    path({{3806.93, 9.18, 30.54},
          {3841.17, 8.8, 39.6},
          {3883.97, 8.49, 50.93},
          {3885.96, 8.45, 51.56},
          {3897.44, 7.85, 57.61},
          {3906., 7.53, 62.12}});
    sweep({3835.89, 10.32, 43.4}, {3835.89, 9.38, 43.4}, true);
    std::cout << checks << " checks, " << errors << " errors\n";
    return errors != 0;
}
