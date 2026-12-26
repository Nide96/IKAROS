#include "halles_course.hpp"
#include <iostream>

using namespace ik;

int main() try {
    const auto &map = perthMap(true);
    int checks = 0, errors = 0;
    auto require = [&](bool ok, const char *why, V p) {
        ++checks;
        if (!ok) {
            std::cerr << why << " " << p.x << " " << p.y << " " << p.z << "\n";
            ++errors;
        }
    };
    auto floor = [&](V p, double tolerance) {
        Surface ground = map.below(p + .35 * up, .8);
        require(ground.supports() && std::abs(ground.point.y - p.y) < tolerance, "Sol", p);
    };
    auto sweep = [&](V a, V b) {
        for (auto [x, y] : {std::pair{a, b}, std::pair{b, a}}) {
            Surface hit{};
            const bool blocked = map.intersects(x, y, V(hull, foot, hull), nullptr, &hit);
            require(!blocked, "Obstacle", hit.point);
        }
    };
    // Le même niveau de vol doit passer à l'aller et au retour, gabarit inclus.
    auto passage = [&](V a, V b) {
        V left = normalize(cross(b - a, up));
        for (double offset : {-.22, 0., .22})
            for (double dy : {-.35, 0., .35})
                sweep(a + left * offset + dy * up, b + left * offset + dy * up);
    };
    passage({420.37, 3.64, -518.43}, {476.74, 3.63, -556.3});        // bourdonnais
    passage({478.38, 3.63, -556.60}, {533.06, 3.6, -586.15});        // bourdonnais2
    passage({85.71, 8.61, -95.66}, {72.39, 8.54, -80.07});           // chirac
    passage({435, 9.02, 139}, {442, 9, 108});                        // brouardel
    passage({636, 9.15, -61.7}, {609, 9.2, -55.82});                 // ferrie
    passage({1209, 11.46, 742.31}, {1227, 11.43, 716.27});           // unesco
    passage({2978.4, 3.7, -251.47}, {2951.37, 3.66, -264.72});       // loridan
    passage({2700.8, 11.18, 246.8}, {2706, 10.77, 250.27});          // luynes
    passage({2159.3, 11.31, 868.2}, {2175, 12.02, 863.21});          // passage
    passage({1747, 10.51, -709.1}, {1744.2, 10.36, -663.5});         // alexandre-est
    passage({1720.29, 10.48, -662}, {1723.45, 10.38, -703});         // alexandre-ouest
    passage({1703.632, 4.12, -683.247}, {1765.391, 4.12, -677.789}); // alexandre-berge
    passage({3114, 9.6, -1154.33}, {3135, 9.6, -1147.85});           // marche
    passage({3047, 8.6, -752.83}, {3073, 8.6, -740.5});              // feuillants
    passage({3997, 8.84, -521}, {4000, 9.68, -528});                 // supervielle
    passage({4187, 9.85, -605}, {4191, 9.33, -616});                 // rambuteau
    passage({3220, 25.55, -2634.92}, {3308, 26.14, -2604.88});       // chaptal
    passage({3859.1, 15.15, -2245.05}, {3876.1, 15.0, -2241.62});    // choron
    passage({5742, 24.7, -2300.26}, {5751, 24.7, -2295.88});         // camus
    passage({2953.27, 10.53, -1483.76}, {2955.17, 10.53, -1474.74}); // scribe
    passage({4690.18, 27.68, -2558.97}, {4684.4, 27.68, -2562.29});  // dunkerque
    passage({4706.1, 9.71, -616.25}, {4699.21, 9.71, -625.82});      // grenier
    passage({4813.57, 9.9, -1542.85}, {4818.12, 9.9, -1540.94});     // brady
    passage({4111.92, 9.40, 473.29}, {4124.91, 10.64, 442.05});      // chat
    passage({4147.93, 23.17, 976.79}, {4161.63, 23.30, 951.56});     // bouvart
    passage({4268.55, 3.91, 512.54}, {4293.45, 3.99, 529.21});       // monte
    passage({4761.4, 4.12, 766.76}, {4789.1, 4.12, 782.14});         // tournelle
    passage({4781.9, 19.85, 1522}, {4785.2, 19.87, 1544.44});        // boule
    floor({428.6, 1.86, -524.25}, .11);
    floor({2962, 1.84, -259.34}, .11);
    floor({2704.58, 9.05, 249.32}, .16);
    floor({4282, 2.50, 521.55}, .20);
    floor({4776, 2.59, 774.89}, .22);
    std::cout << checks << " contrôles, " << errors << " échecs\n";
    return errors > 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
