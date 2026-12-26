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
    passage({4348.2, 18.9, 1787.7}, {4365.6, 18.35, 1786.6}); // postes
    passage({4347.6, 20.86, 1749}, {4365, 19.8, 1748.6}); // calvin
    passage({4368, 18.35, 1786.4}, {4382, 18.5, 1785.3}); // patriarches
    passage({4249.4, 18.1, 954.4}, {4253, 16.4, 942.9}); // bruneau
    passage({4324.5, 10, 2204}, {4306.6, 10.2, 2259.75}); // pascal
    passage({4189, 11, 2176}, {4167, 11, 2240}); // broca
    passage({4906.15, 16, 1563.44}, {4916.31, 16, 1589.82}); // mangin
    passage({4371.57, 25.99, 1598.5}, {4372.54, 25.76, 1607.34}); // mouffetard
    passage({4210, 25.2, 998.9}, {4194, 25.2, 1003}); // boeufs
    passage({4849, 12.9, 1425}, {4860, 12.85, 1441}); // honneur
    passage({4762, 4.3, 767.1}, {4787.9, 4.35, 781.47}); // quai bas de la Tournelle
    // Le tablier et la rue en contrebas doivent tous deux porter le drone.
    for (V p : {V{4315.25, 13.67, 2232.77}, V{4177.91, 15.46, 2207.16}}) {
        V d{.95, 0., .312};
        for (int i = -5; i <= 5; ++i)
            floor(p + double(i) * d, .06);
        sweep(p - 9. * d + 1.8 * up, p + 9. * d + 1.8 * up);
    }
    // Rejouer au niveau du boulevard les quatre signaux de la sonde de terrain nu.
    for (V p : {V{4312.617, 13.67, 2228.258}, V{4320.682, 13.67, 2229.637},
                V{4175.43, 15.46, 2203.233}, V{4183.736, 15.46, 2205.252}}) {
        floor(p, .08);
        V d = p.x > 4300 ? V{.986, 0, .168} : V{.972, 0, .236};
        sweep(p - d + 1.8 * up, p + d + 1.8 * up);
    }
    floor({4315.25, 8.32, 2232.77}, .06);
    floor({4177.91, 9.63, 2207.16}, .06);
    floor({4545.24, 27, 1405.66}, .07);
    floor({4547.18, 27, 1406.13}, .07);
    floor({4549.21, 21.9, 1406.62}, .07);
    floor({4546.01, 24.45, 1410.99}, .08);
    floor({4911.74, 14.05, 1577.97}, .07);
    std::cout << checks << " contrôles, " << errors << " échecs\n";
    return errors > 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
