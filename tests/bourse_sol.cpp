// CPU probes on the installed Paris tile. No substitute collision model.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

namespace {
struct Run {
    double start, end, high, low;
    int count;
};
struct Staircase {
    double x, z, angle;
    V at(double s, double w, double h) const {
        return {x + s * cos(angle) - w * sin(angle), h, z + s * sin(angle) + w * cos(angle)};
    }
};
} // namespace

int main() try {
    const auto &map = perthMap(true);
    int levels = 0, sweeps = 0;
    auto level = [&](V p, bool support = true) {
        Surface ground = map.below(p + .105 * up, .21);
        if (!ground || ground.supports() != support || abs(ground.point.y - p.y) > .008)
            throw std::runtime_error("Porte du Louvre level at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.z) + " expected " + std::to_string(p.y) +
                                     " got " + std::to_string(ground.point.y));
        ++levels;
    };
    auto sweep = [&](V a, V b, bool blocked) {
        for (int i = 0; i != 2; ++i) {
            if (map.intersects(a, b, V(hull, foot, hull)) != blocked)
                throw std::runtime_error("Porte du Louvre clearance at " + std::to_string(a.x) +
                                         ", " + std::to_string(a.y) + ", " + std::to_string(a.z));
            std::swap(a, b);
            ++sweeps;
        }
    };
    auto test = [&](Staircase f, double across, std::initializer_list<Run> runs) {
        for (const Run &r : runs) {
            for (int i = 0; i < r.count; ++i) {
                double s = std::lerp(r.start, r.end, (i + .5) / r.count);
                double y = std::lerp(r.high, r.low, (i + 1.) / r.count);
                level(f.at(s, across, y), across != 0.);
            }
            sweep(f.at(r.start, across, r.high + 1.5), f.at(r.end, across, r.low + 1.5), false);
        }
    };
    // Two clear routes along the 50 stone steps and their central handrail.
    constexpr Staircase stairs{3896.75, -589.17, .588};
    for (double offset : {-1.07, 1.07})
        test(stairs, offset, {{0., 5.66, 8.92, 5.73, 20}, {5.66, 7.1, 5.73, 5.73, 1},
                              {7.1, 11.57, 5.73, 3.34, 15}, {11.57, 13.34, 3.34, 3.34, 1},
                              {13.34, 17.92, 3.34, .91, 15}});
    sweep(stairs.at(6., -1., 6.58), stairs.at(6., 1., 6.58), true);
    test({3910.58, -589.95, .699}, 0., {{0., 14.41, 8.92, .91, 40}, {14.41, 15.46, .91, .91, 1}});
    test({3914.67, -590.49, .52}, 0., {{0., 1.22, 8.92, 8.92, 1}, {1.22, 15.52, 8.92, .91, 40},
                                       {15.52, 16.62, .91, .91, 1}});
    // A continuous lower walk. The underground doors and curved wall stop the drone.
    for (double x : {3914., 3918., 3922., 3925.})
        level({x, .91, -577.9});
    sweep({3913., 2.4, -577.9}, {3925., 2.4, -577.9}, false);
    sweep({3929., 2.4, -580.}, {3929., 2.4, -577.}, true);
    sweep({3918., 5., -578.}, {3918., 5., -574.}, true);
    sweep({3918., 9.94, -578.}, {3918., 9.94, -574.}, true);
    sweep({3918., 11., -578.}, {3918., 11., -574.}, false);
    std::cout << "Porte du Louvre: " << levels << " levels and " << sweeps << " directional sweeps\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
