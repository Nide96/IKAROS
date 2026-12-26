#include "halles_course.hpp"
#include <iostream>
using namespace ik;
V loc(double u, double v, double y) {
    constexpr double a = -.469;
    return {5487. + u * cos(a) - v * sin(a), y, -1680. + u * sin(a) + v * cos(a)};
}
int main() {
    const auto &m = perthMap(true);
    constexpr double axis = -103.16;
    unsigned done = 0, errors = 0;
    // Sample all seven assigned heights from the Temple to Jaurès. Water
    // must stop a flight but cannot support a take-off, even at low speed.
    for (V p : {V(5655.549, 1.96, -1345.064), V(5636.555, 4.39, -1382.685),
                V(5623.281, 6.97, -1409.47), V(5404.63, 12.72, -1962.947),
                V(5621.988, 14.02, -2339.413), V(5677.095, 18.42, -2435.006),
                V(5868.891, 18.42, -2765.154), V(5963.03, 20.07, -2928.878)}) {
        const auto water = m.below(p + 1.7 * up, 2.);
        if (water.kind != Site::Pool || water.supports() || abs(water.point.y - p.y) > .022 ||
            m.intersects(p + .34 * up, p + 2.2 * up) || parisBoundary(p).gap < 65.) {
            std::cerr << "Canal water or boundary at " << p.x << " " << p.z << '\n';
            ++errors;
        }
        ++done;
    }
    auto segment = [&](V a, V b, bool blocked, const char *label) {
        for (int k = 0; k < 2; k++) {
            if (m.intersects(a, b) != blocked) {
                if (errors < 20)
                    std::cerr << label << " failed at " << a.x << " " << a.y << " " << a.z << "\n";
                ++errors;
            }
            ++done;
            std::swap(a, b);
        }
    };
    // At Maria Pacôme the former ground dipped through the carriageway.
    // Check the crossing in its skew frame, both above and below the deck.
    auto pacome = [](double u, double v, double y) {
        return V(5716.7025 + .72225266 * u + .49655532 * v, y,
                 -2503.515 + .69162931 * u - .86800508 * v);
    };
    for (double u = -5.; u <= 5.; u += .5) {
        for (double v = -15.; v <= 15.; v += .5) {
            const auto water = m.below(pacome(u, v, 19.15), 1.);
            if (water.kind != Site::Pool || water.supports() || abs(water.point.y - 18.42) > .015) {
                if (errors < 20)
                    std::cerr << "Pacôme dry channel at " << u << " " << v << "\n";
                ++errors;
            }
            ++done;
        }
        for (double y : {18.78, 19.5, 20.25, 21., 22.5, 23.45})
            segment(pacome(u, -15., y), pacome(u, 15., y), false, "Pacôme underpass");
        segment(pacome(u, 0, 20.25), pacome(u, 0, 25.2), true, "Pacôme soffit");
    }
    for (double v : {-8., -3., .5, 4.2, 8.}) {
        for (double u = -12.; u <= 12.; u += .5) {
            double y = 24.83 - .0015 * u * u + (abs(v) > 6.2 ? .145 : 0.);
            const auto deck = m.below(pacome(u, v, y + .42), .6);
            if (!deck || !deck.supports() || abs(deck.point.y - y) > .02) {
                if (errors < 20)
                    std::cerr << "Pacôme deck at " << u << " " << v << " measured " << deck.point.y
                              << " expected " << y << "\n";
                ++errors;
            }
            ++done;
        }
        segment(pacome(-12., v, 25.46), pacome(12., v, 25.46), false, "Pacôme deck");
    }
    // The existing lamp beside the east approach stands outside the span.
    // The post must still stop the drone and leave both sides of the walk open.
    segment(pacome(12., -8.16, 25.46), pacome(16., -8.16, 25.46), true, "Pacôme lamp");
    for (double v : {-9., -7., -3., .5, 4.2, 8.})
        segment(pacome(-16., v, 25.46), pacome(16., v, 25.46), false, "Pacôme approaches");
    for (double sign : {-1., 1.})
        segment(pacome(0., sign * 9.5, 26.02), pacome(0., sign * 11.6, 26.02), true, "Pacôme rail");
    auto level = [&](double u, double v, double expected, const char *label, double tolerance = .014,
                     bool water = false) {
        auto q = m.below(loc(u, v, expected + .41), 1.);
        if (!q || abs(q.point.y - expected) > tolerance || (water && q.kind != Site::Pool)) {
            if (errors < 20)
                std::cerr << label << " failed " << u << " " << v << " " << q.point.y << " expected "
                          << expected << "\n";
            ++errors;
        }
        ++done;
    };
    // Canal regressions from tests/reperes.cpp, including both directions.
    level(0, -212., 12.72, "canal", .022, true);
    level(0, -174., 12.72, "canal", .022, true);
    level(0, -122., 9.84, "canal", .022, true);
    level(0, 35., 6.97, "canal", .022, true);
    for (double z : {-198.73, -142.17, -83.66}) {
        auto y = z < -145. ? 13.3 : z < -94. ? 10.33 : 8.82;
        segment(loc(1.34, z - 1.6, y), loc(1.34, z + .65, y), true, "lock gate");
    }
    level(.21, -196.04, 18.89, "bridge", .14);
    level(.21, -103.16, 15.07, "bridge", .14);
    level(.21, -89.66, 9.82, "bridge", .14);
    level(.21, 72.19, 13.19, "bridge", .14);
    segment(loc(.5, 43., 9.2), loc(.5, 106., 9.2), false, "low bridge pass");
    segment(loc(1., -211., 15.4), loc(1., -169., 15.4), false, "upper chamber");
    segment(loc(0., -119., 12.2), loc(0., -98., 12.2), false, "lower chamber");
    // All lanes under the central arch. Water and embankments are unchanged.
    for (double u = -3.25; u <= 3.25; u += .25) {
        level(u, axis, 9.84, "under bridge", .022, true);
        for (double y : {10.12, 10.76, 11.44, 12.2, 12.94, 13.80})
            segment(loc(u, -109., y), loc(u, -98., y), false, "across lock");
    }
    for (double side : {-1., 1.}) {
        segment(loc(0, axis + side * 2., 14.51), loc(0, axis + side * 1.1, 14.51), true, "nameplate");
        segment(loc(3.395, axis + side * 2., 14.20), loc(3.395, axis + side * .97, 14.20), true, "cast rib");
        for (double dv : {-.75, -.3, 0., .3, .75}) {
            double v = axis + dv;
            level(side * 17.90, v, 10.026, "lower sill");
            level(side * 17.56, v, 10.168, "upper sill");
            level(side * 17.27, v, 10.32, "last original tread");
            segment(loc(side * 18.6, v, 10.48), loc(side * 17.33, v, 10.55), false, "landing");
            segment(loc(side * 17.33, v, 10.94), loc(side * 13.58, v, 12.56), false, "stairs");
            for (int j = 0; j < 16; ++j) {
                auto x = side * 13.58 * j / 16;
                auto xx = side * 13.58 * (j + 1) / 16;
                double y = 15.07 - 3.13 * (j / 16.) * (j / 16.);
                double yy = 15.07 - 3.13 * ((j + 1) / 16.) * ((j + 1) / 16.);
                level(x, v, y, "original path");
                for (double h : {.30, .72, 1.04, 1.8})
                    segment(loc(x, v, y + h), loc(xx, v, yy + h), false, "over deck");
            }
        }
        for (double bank : {-1., 1.}) {
            segment(loc(bank * 17.27, axis, 10.78), loc(bank * 17.27, axis + side * 1.9, 10.78), true,
                    "newel");
            for (double u : {4.8, 5.4, 6.})
                segment(loc(bank * u, axis, 11.25), loc(bank * u, axis + side * 3., 11.25), false, "towpath");
        }
    }
    std::cout << done << " CPU checks and " << errors << " errors\n";
    return errors ? 1 : 0;
}
