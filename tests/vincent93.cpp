#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0, stops = 0, failures = 0;
    auto require = [&](bool ok, const char *message, V p) {
        if (!ok) {
            if (++failures <= 15)
                std::cerr << message << ' ' << p.x << ' ' << p.y << ' ' << p.z << '\n';
        }
    };
    auto floor = [&](V p, double tolerance = .025) {
        Surface ground = map.below(p + .35 * up, .71);
        require(ground.supports() && std::abs(ground.point.y - p.y) < tolerance, "Sol", p);
        ++floors;
        return ground.point.y;
    };
    auto clear = [&](V a, V b) {
        Surface hit;
        for (int i = 0; i < 2; ++i) {
            bool collision = map.intersects(a, b, V(hull, foot, hull), nullptr, &hit);
            require(!collision, "Obstacle", hit.point);
            std::swap(a, b);
            ++sweeps;
        }
    };
    auto stop = [&](V p, V q) {
        require(map.intersects(p, q) && map.intersects(q, p), "Contact attendu", p);
        stops += 2;
    };

    // Crossing on the landing, then both lateral flights down from the square.
    for (double y : {26.02, 27.1, 28.0})
        for (double offset : {-1., 0., 1.})
            clear({4543., y, -2372.58 + offset}, {4573., y, -2366.82 + offset});
    floor({4558.82, 25.66, -2369.29});
    auto stairs = [&](V a, V b, int n) {
        const V axis = glm::normalize((b - a) * V(1, 0, 1));
        const double length = glm::dot(b - a, axis);
        const double pitch = (length - .20) / (n - 1);
        for (int i = 0; i < n; ++i) {
            V p = a + axis * (.10 + (i + .5) * pitch) + up * ((b.y - a.y) * (i + 1) / n);
            floor(p);
        }
        for (double y : {.48, 1.80})
            clear(a + up * y, b + up * y);
        V p = glm::mix(a, b, .5) + .98 * up;
        stop(p, p + 1.60 * glm::cross(axis, up));
    };
    stairs({4524.79, 25.15, -2384.57}, {4524.06, 21.88, -2377.22}, 22);
    stairs({4595.78, 25.04, -2369.55}, {4593.98, 21.90, -2363.64}, 21);

    // From one boulevard pavement to the other under the Jaurès platforms.
    for (double z : {-2695., -2692.54, -2689.75})
        for (double y : {.40, 1.8, 5.4})
            clear({5899., 24.61 + y, z}, {5926., 23.96 + y, z});
    floor({5909.36, 24.24, -2692.54});
    stop({5912, 27, -2692.54}, {5912, 32, -2692.54});
    stop({5907.52, 25.8, -2691.6}, {5907.52, 25.8, -2683.5});
    for (double offset : {-1.95, 0., 1.95})
        floor({4820.9 + offset, 27.88, -2933.44}, .04);
    clear({4824.7, 28.6, -2943.67}, {4816.1, 28.3, -2920.25});

    clear({4604.89, 27.25, -2452.46}, {4602.35, 27.25, -2438.85});
    clear({5433.8, 12.75, -1835.1}, {5440.2, 12.75, -1822.28});
    stop({4598.8, 27.25, -2446.51}, {4601., 27.25, -2446.51});
    stop({5430.6, 14.8, -1826.90}, {5432.5, 14.8, -1826.90});

    // Railway trench, road and elevated metro. The four approaches may
    // be oblique but neither sidewalk can be interrupted at an abutment.
    auto bridge = [&](V a, V b, double span, double skew, double low, double high, double bed) {
        V dir = glm::normalize(b - a), side = glm::cross(dir, up);
        for (double v : {-30.8, -24., 0., 6.6}) {
            double west = -.455 * v, east = span + skew * v;
            V prev{};
            for (int i = 0; i <= 144; ++i) {
                double t = i / 144.;
                double u = glm::mix(west - 3., east + 3., t);
                V p = a + u * dir + v * side + glm::mix(low, high, t) * up;
                auto ground = map.below(p + 1.1 * up, 2.2);
                require(ground.supports(), "Tablier interrompu", p);
                ++floors;
                if (!ground.supports())
                    continue;
                p.y = ground.point.y;
                if (i) {
                    require(std::abs(prev.y - p.y) < .13, "Ressaut", p);
                    clear(prev + .38 * up, p + .38 * up);
                }
                prev = p;
            }
        }
        const V c = a + span * .44 * dir;
        if (span < 100.)
            clear({5379.70, bed, -3041.43}, {5364.29, bed, -2998.86});
        else
            clear(c + bed * up - 36. * side, c + bed * up + 13. * side);
        stop(c + bed * up, c + (high + 2.) * up);
        stop(c + (high + 2.) * up - 12. * side, c + (low + 9.) * up - 12. * side);
    };
    bridge({4908.78, 0, -2993.}, {4987.89, 0, -3001.14}, 132., 0., 31.31, 30.03, 26.8);
    bridge({5352.85, 0, -3008.06}, {5404.59, 0, -3007.06}, 52., -.425, 26.58, 26.2, 22.4);
    std::cout << floors << " appuis, " << sweeps << " balayages, " << stops << " contacts, " << failures
              << " échecs\n";
    return failures != 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
