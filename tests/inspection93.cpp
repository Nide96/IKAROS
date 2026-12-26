// CPU check of the five sites in Paris 2 and 3. See docs/v93/inspection-2-3.md.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, contacts = 0, failed = 0;
    const char *site = "Menars";
    auto check = [&](bool ok, const char *problem, V p) {
        if (!ok) {
            ++failed;
            std::cerr << site << " " << problem << " " << p.x << " " << p.y << " " << p.z << '\n';
        }
    };
    auto floor = [&](V p, double tol = .024) {
        Surface ground = map.below(p + .25 * up, .5);
        check(ground.supports() && abs(ground.point.y - p.y) < tol, "sol", p);
        ++floors;
    };
    auto route = [&](std::initializer_list<V> line) {
        for (auto p = line.begin(); p + 1 != line.end(); ++p)
            for (double h : {.56, 1.65, 1.80, 1.94}) {
                V a = *p + h * up, b = p[1] + h * up;
                check(!map.intersects(a, b), "aller", a);
                check(!map.intersects(b, a), "retour", b);
                sweeps += 2;
            }
    };
    auto solid = [&](V a, V b) {
        check(map.intersects(a, b) && map.intersects(b, a), "contact absent", a);
        ++contacts;
    };
    auto axis = [](V p) { return glm::normalize(V(p.x, 0, p.z)); };
    // Offset from the OSM line, with a continuous approach and return to it.
    auto detour = [&](V a, V b, double offset) {
        V side = offset * glm::cross(axis(b - a), up);
        V p = glm::mix(a, b, .23) + side, q = glm::mix(a, b, .78) + side;
        route({a, p, q, b});
        for (double t : {0., .25, .50, .75, 1.})
            floor(glm::mix(p, q, t), .15);
    };
    V west(3585.3, 7.99, -1374.34), east(3594.7, 7.85, -1374.33);
    detour(west, east, 1.);
    detour(west, east, -3.6);
    solid({3589.74, 9., -1377.}, {3589.74, 9., -1375.});
    for (V p : {V(3588.33, 7.965, -1374.37), V(3590.33, 7.927, -1374.37)})
        floor(p);
    {
        route({west, east});
        for (V p : {V(3588.33, 7.965, -1374.37), V(3590.33, 7.927, -1374.37)}) {
            V d = axis(p.x < 3589 ? V(46.51, 0, -.31) : V(6.27, 0, .05));
            route({p - d, p + d});
        }
    }
    site = "Grenier";
    V south(4707.5, 7.91, -614.30), north(4699.21, 7.91, -625.82);
    for (double d : {-1., 1.})
        detour(south, north, d);
    floor({4703.09, 7.908, -620.43});
    // La console conserve le foyer. Le fût est désormais en retrait de la voie.
    route({{4702.47, 7.91, -622.39}, {4702.47, 7.91, -620.39}});
    solid({4701.21, 9.7, -621.47}, {4701.21, 9.7, -619.47});
    site = "Roche";
    route({{4980.3, 9., -352.01}, {4969.62, 9., -360.51}, {4966.5, 9., -363.09}});
    floor({4966.5, 9., -363.09}, .15);
    V approach(4966.5, 10.44, -363.09);
    check(map.intersects(approach, {4963.8, 10.44, -365.25}), "portail absent", approach);
    ++contacts;
    auto stairs = [&](V origin, V dir, double start, int count, double rise) {
        for (int i = 0; i < count; ++i)
            for (double d : {-.26, 0., .26})
                floor(origin + (start + (i + .45) * .32) * dir + (i + 1.) * rise * up +
                      d * glm::cross(dir, up));
    };
    site = "Maure";
    V start(4626.15, 6.79, -526.96), top(4627.76, 9.19, -531.85);
    route({{4617.83, 6.64, -528.31},
           {4625.74, 6.79, -525.71},
           start,
           top,
           {4630.11, 9.19, -538.56},
           {4632.39, 9.19, -537.82},
           {4633.26, 9.19, -540.63},
           {4645.83, 9.03, -536.37}});
    stairs(start, axis({3.96, 0, -11.6}), .08, 16, .15);
    for (V p : {V(4628.09, 9.19, -532.79), V(4628.93, 9.19, -535.20), V(4629.78, 9.19, -537.61),
                V(4631.25, 9.19, -538.19), V(4632.82, 9.195, -539.23)})
        floor(p);
    site = "Sainte-Foy";
    V denis(4553.40, 8.07, -1239.78), bend(4492.35, 11.05, -1266.57), gate(4485.90, 10.985, -1275.96);
    V dir = axis(bend - denis), base = denis + .64 * up;
    route({denis - 1.75 * dir, base + 58.18 * dir, base + 62.04 * dir + 2.34 * up, bend,
           gate + 1.25 * axis(gate - bend)});
    stairs(base, dir, 58.18, 13, .18);
    for (V p : {V(4499.44, 9.25, -1263.45), V(4496.74, 10.871, -1264.63), V(4494.91, 11.05, -1265.43),
                V(4493.26, 11.05, -1266.16)})
        floor(p);
    std::cout << map.metro.blocks.size() << " blocs, " << sweeps << " segments, " << floors << " sols, "
              << contacts << " obstacles, " << failed << " erreurs\n";
    return failed != 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
