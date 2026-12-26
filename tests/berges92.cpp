// Low quay, stone arch and street surfaces at the Louvre.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0, stops = 0, errors = 0;
    auto require = [&](bool ok, const char *why, V p) {
        if (!ok) {
            if (++errors < 16)
                std::cerr << why << " at " << p.x << ", " << p.y << ", " << p.z << '\n';
        }
    };
    auto floor = [&](V p, double tolerance) {
        auto g = map.below(p + up * tolerance, tolerance * 2);
        require(g.supports() && abs(g.point.y - p.y) < tolerance, "Wrong grade", p);
        ++floors;
    };
    auto sweep = [&](V a, V b) {
        require(!map.intersects(a, b) && !map.intersects(b, a), "Blocked flight", a);
        sweeps += 2;
    };
    auto stop = [&](V a, V b) {
        require(map.intersects(a, b), "Missing surface", a);
        ++stops;
    };
    const V origin(3152.394, 0, -326.633);
    const V d = glm::normalize(V(3209.111, 0, -305.871) - origin);
    auto at = [&](double u, double v, double y) { return origin + d * u + glm::cross(d, up) * v + y * up; };
    // Offset around the existing stone abutment, then pass inland of the mooring iron.
    for (double offset : {-.26, 0., .26}) {
        auto path = [&](double u) {
            double v = 3.34 * std::clamp(std::min((u - 2.) / 10., (59. - u) / 11.), 0., 1.);
            return at(u, v + offset, 2.08);
        };
        V p = path(0);
        for (double u = .25; u <= 61; u += .25) {
            V q = path(u);
            floor(q, .125);
            for (double h : {.39, 1.8})
                sweep(p + h * up, q + h * up);
            p = q;
        }
    }
    for (double u : {16., 30., 44.}) {
        stop(at(u, 3.3, 3.2), at(u, 3.3, 9.));
        stop(at(u, 3.3, 3.2), at(u, 0., 3.2));
    }
    stop(at(42.68, 3.7, 2.4), at(42.68, 4.65, 2.4));
    sweep(at(42.68, 3.7, 3.8), at(42.68, 4.65, 3.8));
    auto walk = [&](std::initializer_list<V> pts) {
        V a = *pts.begin();
        floor(a, .15);
        for (auto k = pts.begin() + 1; k != pts.end(); ++k) {
            for (int j = 1; j <= 10; ++j)
                floor(glm::mix(a, *k, j / 10.), .15);
            for (double h : {.4, 1.8})
                sweep(a + h * up, *k + h * up);
            a = *k;
        }
    };
    walk({{3058.740, 2.080, -354.070}, {3080.700, 2.050, -346.690}});
    walk({{2332.65, 6.09, -750.82}, {2334.17, 6.09, -749.59}, {2343.97, 5.95, -744.59}});
    walk({{2607.49, 6.26, -610.68}, {2610.71, 6.27, -609.06}, {2615.20, 6.30, -606.81}});
    walk({{2824.95, 6.51, -538.91},
          {2837.42, 6.51, -533.55},
          {2845.58, 6.49, -529.54},
          {2851.26, 6.50, -524.55}});
    walk({{3060.2, 3.1, -661.9},
          {3068.1, 4.75, -678},
          {3076.1, 6.35, -694.2},
          {3078.7, 6.67, -699.6},
          {3081.3, 6.87, -705}});
    walk({{3720.775, 7.940, -262.824},
          {3727.871, 7.970, -282.247},
          {3730.390, 7.970, -292.211},
          {3733.258, 7.990, -300.961},
          {3738.212, 7.990, -315.153},
          {3742.042, 8.020, -322.994},
          {3750.228, 8.030, -346.522}});
    // Separate the two lanes of the tunnel from the upper terrace and
    // verify both approaches. The side lane passes east of the columns.
    walk({{2968.665, 6.40, -472.933}, {2982.650, 3.48, -501.715}, {2985.272, 2.98, -507.112}});
    const V south(2985.272, 0, -507.112), middle(3012.210, 0, -564.719), north(3059.342, 0, -660.084);
    const V side = glm::normalize(glm::cross(north - south, up));
    auto line = [&](double u) {
        return u < 63.59 ? glm::mix(south, middle, u / 63.59) : glm::mix(middle, north, (u - 63.59) / 106.37);
    };
    for (double v : {-2., 0., 2.9, 7.23}) {
        auto path = [&](double u) {
            double grade = 2.4 + std::max(0., .58 - .061 * u) + std::max(0., .52 - .050 * (169.96 - u));
            return line(u) + side * v + up * grade;
        };
        V a = path(-.25);
        for (double u = 0.; u <= 170.; u += .25) {
            V b = path(u);
            floor(b, .14);
            for (double h : {.42, 2., 3.64})
                sweep(a + h * up, b + h * up);
            a = b;
        }
        for (double u : {10., 25., 63., 88., 136., 157.}) {
            V p = line(u) + v * side;
            stop(p + up * 5., p + up * 7.98);
            floor(p + up * 8.29, .29);
            sweep(p + up * 8.96 - side, p + up * 8.96 + side);
        }
    }
    stop(line(85.) + up * 4., line(85.) + up * 4. + side * 6.);
    // The survey probes two metres to either side. At these stations
    // the probe leaves the paved strip. Verify the walkable centre and
    // its riverward edge independently, without flattening either bank.
    for (V p : {V(3423.61, 1.831, -235.94), V(3437.95, 1.851, -232.93), V(3443.68, 1.836, -231.73),
                V(3448.87, 1.842, -230.96), V(3452.08, 1.907, -230.53), V(3531.46, 2.252, -217.06),
                V(3534.08, 2.247, -216.16), V(3541.96, 2.247, -213.45), V(3544.58, 2.248, -212.55),
                V(3549.83, 2.251, -210.74), V(3551.72, 2.249, -210.08), V(3554.29, 2.244, -209.18),
                V(3556.87, 2.148, -208.27), V(3559.45, 1.905, -207.37), V(3611.97, 1.116, -195.43),
                V(3614.92, 1.087, -194.83), V(3642.69, 1.883, -189.63), V(3685.76, 2.191, -181.34),
                V(3688.36, 2.183, -180.86)}) {
        floor(p, .073);
        floor(p + V(0., 0., .45), .116);
        sweep(p + V(-.24, 1.8, 0.), p + V(.24, 1.8, 0.));
    }
    const V low(3333.22, 1.824, -262.09), foot(3364.15, 1.823, -251.82);
    for (int k = 0; k < 12; ++k) {
        V p = glm::mix(low, foot, k / 11.);
        floor(p, .13);
        sweep(p + V(-.26, 1.8, 0.), p + V(.26, 1.8, 0.));
    }
    // Césaire, outside the retaining wall but behind the railing.
    for (int k = 0; k < 31; ++k) {
        V p = glm::mix(V(2796.4, 7.304, -515.6), V(2876.3, 8.011, -474.76), k / 30.);
        auto hit = map.below(p + up, 2.);
        require(hit.supports() && abs(hit.point.y - p.y) < .26, "Césaire", p);
        p.y = hit.point.y;
        V v(.27, 0, .138);
        sweep(p + up - v, p + up + v);
        stop(p + .95 * up, p + .95 * up + V(-.91, 0., 1.78));
    }
    // Pass on the river side of a real tree planted on the OSM line.
    stop(V(3015.61, 2.38, -372.16), V(3016.61, 2.38, -372.16));
    sweep(V(3014.83, 2.9, -371.74), V(3017.12, 2.9, -370.78));
    floor(V(2975.46, 7.447, -396.09), .24);
    // Root positions from the municipal inventory, tested well below the new crowns.
    for (V p : {V(3720.83, 8.43, -269.02), V(3737.42, 8.45, -316.46), V(3744.13, 8.45, -334.95),
                V(3422.31, 2.31, -237.59), V(3321.98, 2.31, -267.17)})
        stop(p - V(.32, 0, 0), p + V(.32, 0, 0));
    std::cout << floors << " floor checks, " << sweeps << " sweeps, " << stops << " contacts, " << errors
              << " errors\n";
    return errors ? 1 : 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
