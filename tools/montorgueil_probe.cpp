// Measure continuous street-facing walls and setbacks on the packed Paris map.
// Build with the same headers as storefront_probe. Run on the preceding overlays.
#include "furniture_survey.hpp"
#include "storefront.hpp"
#include <iomanip>
#include <iostream>

using namespace ik;
int main() {
    const auto &map = perthMap(true);
    int id;
    double x, z, nx, nz;
    std::cout << std::setprecision(12);
    while (std::cin >> id >> x >> z >> nx >> nz) {
        V dir(nx, 0, nz);
        auto ground = map.below({x, 22, z}, 22);
        if (!ground.supports())
            continue;
        V a = ground.point + 1.6 * up;
        Surface wall;
        if (!map.intersects(a, a + 12.5 * dir, V(.112), nullptr, &wall) || std::abs(wall.normal.y) > .002 ||
            glm::dot(wall.normal, dir) > -.87)
            continue;
        const V front = wall.normal, left = glm::cross(front, up);
        V p = wall.point;
        const auto floor = map.below(p + .6 * front, 2.7);
        if (!floor.supports())
            continue;
        p.y = floor.point.y;
        double width = 0, clear = 2.12;
        for (int i = 0; i <= 11; i++) {
            const double half = i * .24;
            bool ok = true;
            double room = clear;
            for (double side : {half, -half}) {
                V c = p + side * left;
                auto base = map.below(c + .7 * up + .5 * front, 1.42);
                if (!base.supports() || std::abs(base.point.y - p.y) > .24) {
                    ok = false;
                    break;
                }
                for (double h : {.42, 1.66, 3.47}) {
                    Surface hit;
                    const V v = c + h * up;
                    if (!map.intersects(v + .23 * front, v - .05 * front, V(.032), nullptr, &hit) ||
                        glm::dot(hit.normal, front) < .999 || glm::length(hit.point - v) > .032) {
                        ok = false;
                        break;
                    }
                }
                if (!ok)
                    break;
                for (double offset : {.29, .58, .87, 1.16, 1.45, 1.74, 2.03}) {
                    if (offset > room)
                        break;
                    V foot = c + front * offset;
                    if (map.intersects(foot + .55 * up, foot + 3.46 * up, V(.16)) ||
                        furniture::blocked(true, foot, .21)) {
                        room = offset - .19;
                        break;
                    }
                }
            }
            if (!ok || room < 1.02)
                break;
            width = 2 * half;
            clear = room;
        }
        if (width < 2.39)
            continue;
        const auto &traffic = roadTraffic(true);
        traffic.tracks(F(p), 8.f, [&](F q, F r) {
            for (V point : {V(q), V(r), .5 * V(q + r)}) {
                if (std::abs(point.y - p.y) < 3 && std::abs(glm::dot(point - p, left)) < width * .5 + 1.4)
                    clear = std::min(clear, std::abs(glm::dot(point - p, front)) - 1.4);
            }
        });
        if (clear >= 1.)
            std::cout << "wall " << id << " " << p.x << " " << p.y << " " << p.z << " " << front.x << " "
                      << front.z << " " << width << " " << clear << "\n";
    }
    return std::cin.eof() ? 0 : 1;
}
