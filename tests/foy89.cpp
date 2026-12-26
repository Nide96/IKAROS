// Street thresholds, landings and the elbow inside passage Sainte-Foy.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto span = [&](V a, V b, double offset) {
        const V side = glm::normalize(glm::cross(b - a, up));
        for (double d : {-offset, 0., offset})
            for (double h : {.56, 1.65, 1.94}) {
                V p = a + d * side + h * up;
                V q = b + d * side + h * up;
                for (int sense = 0; sense < 2; ++sense) {
                    require(!map.intersects(p, q), "Obstruction", p);
                    std::swap(p, q);
                    ++sweeps;
                }
            }
    };
    auto floor = [&](V p) {
        Surface ground = map.below(p + .16 * up, .34);
        require(ground.supports() && abs(ground.point.y - p.y) < .024, "Floor", p);
        ++floors;
    };
    auto steps = [&](V origin, V dir, double start, double pitch, int count, double rise, double side) {
        for (int i = 0; i < count; ++i)
            for (double d : {-side, 0., side})
                floor(origin + (start + (i + .45) * pitch) * dir + (i + 1.) * rise * up +
                      d * glm::cross(dir, up));
    };
    auto axis = [](V p) { return glm::normalize(V(p.x, 0, p.z)); };
    V denis(4553.40, 8.07, -1239.78), bend(4492.35, 11.05, -1266.57), gate(4485.90, 10.985, -1275.96);
    V dir = axis(bend - denis), top = axis(gate - bend);
    V stairs = denis + .64 * up;
    span(denis - 1.75 * dir, stairs + 58.18 * dir, .26);
    span(stairs + 58.18 * dir, stairs + 62.04 * dir + 2.34 * up, .26);
    span(stairs + 62.04 * dir + 2.34 * up, bend, .26);
    span(bend, gate + 1.25 * top, .10);
    steps(stairs, dir, 58.18, .32, 13, .18, .34);
    for (double d : {-.55, .55}) {
        V p = gate + 1.15 * up + d * glm::cross(top, up);
        require(map.intersects(p - top, p + top), "Missing gate", p);
    }
    for (double u : {5., 23., 28., 36., 42., 51., 56.})
        for (double d : {-1.35, 1.35}) {
            V p = denis + u * dir + 1.65 * up;
            require(map.intersects(p, p + d * glm::cross(dir, up)), "Side wall", p);
        }
    V boulevard(4401.06, 14.16, -1439.14), west(4397.08, 15.18, -1427.35),
      lune(4416.07, 18.54, -1395.42);
    V primary = axis({.18, 0, 3.9}), secondary = axis({-.13, 0, 3.67}), entry = axis({-.89, 0, 12.42});
    steps(boulevard, primary, .12, .286, 14, .16, .40);
    steps(west, secondary, .08, .31, 12, .15, .34);
    steps(lune, entry, -.56, .28, 6, .15, .78);
    span(boulevard, boulevard + 4. * primary + 2.24 * up, .35);
    span(west, west + 3.67 * secondary + 1.8 * up, .27);
    span(lune - .56 * entry, lune + .96 * entry + .9 * up, .83);
    V porch = lune + .9 * up;
    span(porch + .96 * entry, porch + 3.55 * entry, .83);
    require(map.intersects(porch + 1.5 * up + 3.5 * entry, porch + 1.5 * up + 5. * entry),
            "Missing church door", porch);
    std::cout << sweeps << " sweeps, " << floors << " floor samples, 45 steps\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
