#include "halles_course.hpp"
#include <iostream>

using namespace ik;

int main() try {
    const auto &map = perthMap(true);
    int floors = 0, sweeps = 0, stops = 0, failures = 0;
    auto require = [&](bool ok, const char *why, V p) {
        if (!ok) {
            std::cerr << why << " " << p.x << " " << p.y << " " << p.z << "\n";
            ++failures;
        }
    };
    auto floor = [&](V p) {
        Surface ground = map.below(p + .2 * up, .4);
        require(ground.supports() && std::abs(ground.point.y - p.y) < .008, "Floor", p);
        ++floors;
    };
    auto clear = [&](V a, V b) {
        for (auto [from, to] : {std::pair{a, b}, std::pair{b, a}}) {
            Surface hit;
            bool blocked = map.intersects(from, to, V(hull, foot, hull), nullptr, &hit);
            require(!blocked, "Passage", hit.point);
            ++sweeps;
        }
    };
    auto stop = [&](V a, V b) {
        require(map.intersects(a, b) && map.intersects(b, a), "Contact", a);
        stops += 2;
    };

    // East side of each cast-iron rim. The foot of the tree remains solid.
    for (V p :
         {V{5348.367, 16.523, -2139.879}, V{5355.899, 16.484, -2143.643}, V{5306.388, 16.819, -2120.099},
          V{5425.726, 16.276, -2160.165}, V{5455.15, 16.343, -2158.589}}) {
        // A narrow iron grate is a contact, with landable paving just outside.
        Surface rim = map.below(p + V(.675, .15, 0), .3);
        require(rim.kind == Site::Obstacle && std::abs(rim.point.y - p.y) < .004, "Rim", p);
        ++stops;
        floor(p + V(.75, -.024, 0));
        stop(p + V(-.9, .45, 0), p + V(.9, .45, 0));
        clear(p + V(.81, .26, -.53), p + V(.81, .26, .53));
    }

    // Bolted base, between the original shaft and the rim.
    for (V p : {V{5351.949, 16.477, -2142.215}, V{5336.998, 21.975, -2192.545}, V{5346.295, 20.35, -2183.341},
                V{5353.818, 18.55, -2178.614}}) {
        stop(p + V(.215, .05, -.35), p + V(.215, .05, .35));
        stop(p + V(-.4, 1.8, 0), p + V(.4, 1.8, 0));
    }
    const V stairs = glm::normalize(V(-25.56, 0, -19.78));
    for (V p :
         {V{5353.601, 18.562, -2178.030}, V{5354.825, 18.562, -2179.612}, V{5345.802, 20.362, -2182.397},
          V{5347.026, 20.362, -2183.978}, V{5336.139, 21.992, -2191.531}, V{5337.363, 21.992, -2193.113}}) {
        floor(p);
        for (double y : {.21, 1.8})
            clear(p - .58 * stairs + y * up, p + .60 * stairs + y * up);
    }

    // Both sides of the former contacts on OSM 1498284484 at Fabien.
    const V axis = glm::normalize(V(13.45, 0, 20.68));
    for (V p : {V{5920.96, 28.517, -2290.30}, V{5922.50, 28.54, -2287.93}}) {
        for (double y : {.28, 1.8, 2.18})
            clear(p - axis + y * up, p + axis + y * up);
    }
    for (double y : {.28, 1.8, 2.18})
        clear(V(5920.96, 28.517, -2290.30) - axis + y * up, V(5922.50, 28.54, -2287.93) + axis + y * up);
    const V trunk{5922.195, 28.533, -2289.828};
    for (double y : {.21, 1.34, 1.91})
        stop(trunk + V(-.27, y, 0), trunk + V(.27, y, 0));
    std::cout << floors << " floor checks, " << sweeps << " sweeps, " << stops << " contacts, " << failures
              << " failures\n";
    return failures > 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
