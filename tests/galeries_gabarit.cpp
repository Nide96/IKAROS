// Static swept volume of the quad, including off-centre runs at the four doors.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int through = 0, contacts = 0, levels = 0;
    auto passage = [&](V west, V turn, V east, double height) {
        const auto axis = [&](double t) {
            V a = t < turn.x ? west : turn, b = t < turn.x ? turn : east;
            return a + (b - a) * ((t - a.x) / (b.x - a.x));
        };
        auto check = [&](V a, V b) {
            for (int sense = 0; sense < 2; ++sense) {
                Surface hit;
                if (map.intersects(a, b, V(hull, foot, hull), nullptr, &hit))
                    throw std::runtime_error("Obstruction at " + std::to_string(hit.point.x) + ", " +
                                             std::to_string(hit.point.y) + ", " + std::to_string(hit.point.z));
                ++through;
                std::swap(a, b);
            }
        };
        for (double offset : {-.7, 0., .7})
            for (double h : {.35, 1.8, 2.38, 3.}) {
                V shift(0., h, offset);
                check(axis(west.x - 1.) + shift, turn + shift);
                check(turn + shift, axis(east.x + 1.) + shift);
            }
        for (double x = west.x + .25; x < east.x - .2; x += .25) {
            V p = axis(x);
            for (double d : {-.95, 0., .95}) {
                auto floor = map.below(p + V(0., .22, d), .45);
                if (!floor.supports() || abs(floor.point.y - p.y) > .09)
                    throw std::runtime_error("Floor mismatch at X=" + std::to_string(x));
                ++levels;
            }
            // Glazing, shop doors and masonry must still stop a transverse flight.
            // The Palestro jambs are 1.03 m apart in X. Follow the
            // transverse direction of the current bay, not the global Z axis.
            const V side = glm::normalize(glm::cross(x < turn.x ? turn - west : east - turn, up));
            for (double d : {-1.95, 1.95}) {
                if (!map.intersects(p + 1.4 * up, p + 1.4 * up + d * side))
                    throw std::runtime_error("Open side at X=" + std::to_string(x) + " side " + std::to_string(d));
                ++contacts;
            }
        }
        for (auto p : {axis(west.x + .8), axis(east.x - .8)}) {
            if (!map.intersects(p + (height - .3) * up, p + (height + .3) * up))
                throw std::runtime_error("Missing lintel over porch");
            ++contacts;
        }
    };
    passage({4311.37, 7.68, -865.31}, {4325.11, 7.596, -860.84}, {4424., 7.01, -833.51}, 5.28);
    passage({4435.75, 7.13, -825.71}, {4472.75, 7.64, -820.04}, {4483.19, 7.79, -815.806}, 4.65);
    std::cout << through << " sweeps, " << levels << " support points, " << contacts << " wall/porch contacts\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
