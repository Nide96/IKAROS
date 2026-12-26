// Surface and collision checks on the packed Paris map.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

int main() try {
    const auto &map = perthMap(true);
    int levels = 0, sweeps = 0;
    auto level = [&](V p) {
        Surface ground = map.below(p + .105 * up, .21);
        if (!ground || !ground.supports() || abs(ground.point.y - p.y) > .008)
            throw std::runtime_error("Turbigo level at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.z) + " expected " + std::to_string(p.y) +
                                     " got " + std::to_string(ground.point.y));
        ++levels;
    };
    auto sweep = [&](V a, V b, bool blocked = false) {
        for (int i = 0; i != 2; ++i) {
            if (map.intersects(a, b, V(hull, foot, hull)) != blocked)
                throw std::runtime_error("Turbigo clearance at " + std::to_string(a.x) +
                                         ", " + std::to_string(a.y) + ", " + std::to_string(a.z));
            std::swap(a, b);
            ++sweeps;
        }
    };
    auto flight = [&](V a, V b, int count) {
        for (int j = 0; j < count; ++j) {
            V p = a + ((j + .5) / count) * (b - a);
            p.y = std::lerp(a.y, b.y, (j + 1.) / count);
            level(p);
        }
        sweep(a + 1.45 * up, b + 1.45 * up);
    };

    // Each face of the fan has a separate route. Check both sides of
    // the extra handrail on the broad central steps.
    flight({4133.045, 7.40, -670.89}, {4136.375, 9.06, -668.80}, 12);
    flight({4135.9379, 7.40, -673.9749}, {4138.5394, 9.06, -670.749}, 12);
    flight({4141.0419, 7.40, -675.682}, {4142.332, 9.06, -671.91}, 12);
    flight({4148.27, 7.40, -676.315}, {4146.95, 9.06, -672.555}, 12);
    flight({4139.46, 9.06, -668.155}, {4142., 10.42, -666.75}, 9);
    flight({4142.97, 9.06, -670.79}, {4144.165, 10.42, -668.045}, 9);
    flight({4146.76, 9.06, -671.45}, {4146.32, 10.42, -668.435}, 9);

    // From Montorgueil to the upper landing, and the level fork to the church.
    level({4142.86, 9.06, -671.29});
    level({4137.93, 9.06, -668.57});
    level({4136., 9.06, -664.4});
    level({4144., 10.42, -666.80});
    sweep({4137.93, 10.51, -668.57}, {4135.59, 10.51, -662.4});
    sweep({4142.66, 10.51, -671.88}, {4143.01, 10.51, -670.81});
    sweep({4143.01, 10.51, -670.81}, {4143.96, 11.87, -667.98});
    sweep({4143.96, 11.87, -667.98}, {4144.25, 11.87, -666.50});
    sweep({4140.35, 8.85, -678.79}, {4141.35, 8.85, -675.79});
    sweep({4141.35, 8.85, -675.79}, {4142.66, 10.51, -671.88});
    sweep({4137.80, 9.14, -672.53}, {4140.20, 9.14, -673.33}, true);
    std::cout << "Turbigo: " << levels << " levels and " << sweeps << " directional sweeps\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
