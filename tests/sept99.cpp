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
            Surface hit;
            require(!map.intersects(x, y, V(hull, foot, hull), nullptr, &hit), "Obstacle", hit.point);
        }
    };
    // Le même niveau de vol doit passer à l'aller et au retour, gabarit inclus.
    auto passage = [&](V a, V b) {
        V left = normalize(cross(b - a, up));
        for (double offset : {-.22, 0., .22})
            for (double dy : {-.35, 0., .35})
                sweep(a + left * offset + dy * up, b + left * offset + dy * up);
    };
    passage({2496.52, 9.39, 298.51}, {2551.25, 10.51, 316.16});  // bac
    passage({2610.77, 10.52, 271.48}, {2597, 10.71, 290.25});    // grenelle
    passage({2600, 10.72, 321.33}, {2640.92, 10.5, 314.08});     // raspail
    passage({206.8, 5.96, -214.7}, {276.2, 6.01, -286.76});      // iena
    passage({201.55, 6.05, -219.76}, {270.95, 6.1, -291.82});    // iena-pietons
    passage({224, 11.07, -268.8}, {260, 11.07, -233.25});        // superieur
    passage({2782.77, 11.69, 579.19}, {2789.70, 12.17, 518.89}); // recamier
    passage({852, 4.57, -663.97}, {904, 4.45, -665.65});         // halimi
    passage({1059.02, 8.56, -648.46}, {1396.02, 8.38, -656.3});  // bourg
    passage({1431.3, 8.86, -658.56}, {1499.61, 9.02, -659.96});  // est
    passage({2551.25, 10.51, 316.16}, {2556.5, 10.56, 317.39});  // patio1
    passage({2556.5, 10.56, 317.39}, {2560.96, 10.65, 312.18});  // patio2
    passage({2560.96, 10.65, 312.18}, {2571.86, 10.7, 315.37});  // patio3
    passage({2571.86, 10.7, 315.37}, {2580.36, 10.7, 316.3});    // patio4
    passage({2580.36, 10.7, 316.3}, {2593.38, 10.72, 322.51});   // patio5
    passage({2593.38, 10.72, 322.51}, {2600, 10.72, 321.33});    // patio6
    passage({2580.36, 10.7, 316.3}, {2597, 10.71, 290.25});      // branche
    // Superposition du quai bas et du tablier d'Iéna, puis approche du pont.
    floor({241.635, 9.31, -250.875}, .05);
    floor({241.635, 3.75, -250.875}, .05);
    floor({233.802, 9.38, -259.162}, .1);
    // IGN 0647/0648_6863. Repère géographique indépendant des portes du jeu.
    auto iena = [](double s, double t, double y) {
        return V(95.98, y, -375.43) + s * acrossIena + t * upstream;
    };
    for (double t : {6., 13., 17., 23.}) {
        for (double s : {-2., -.05, .2, 9.5, 14., 75., 141., 146., 154., 155.5, 156., 157., 159., 162.})
            floor(iena(s, t, 9.46), .21);
    }
    for (double s : {11., 78., 144.}) {
        floor(iena(s, 28., 9.58), .1); // trottoir amont
        require(!map.intersects(iena(s, -10., 8.), iena(s, -10., 11.)), "Ancien tablier", iena(s, -10., 9.));
    }
    passage(iena(-6., 14.5, 10.35), iena(179., 14.5, 10.35));
    for (double s : {5., 150.8}) {
        auto p = iena(s, 13.78 + .011 * s, 9.94);
        require(map.intersects(p + 5. * upstream, p + 7. * upstream), "Jardinière absente", p);
    }
    // Chemin OSM 1484355844. La sonde de terrain seule se place sur la voie inférieure.
    floor({235.822, 9.31, -257.174}, .08);
    sweep({235.109, 11.11, -257.875}, {236.535, 11.11, -256.473});
    floor({1205, 6.70, -652}, .12);
    floor({2784.37, 10.11, 554.97}, .12);
    std::cout << checks << " contrôles, " << errors << " échecs\n";
    return errors > 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
