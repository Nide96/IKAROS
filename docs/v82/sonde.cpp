// Static flight hull, CPU only. See README.md for the geometry and CSV conventions.
#include "halles_course.hpp"
#include <iomanip>
#include <iostream>

using namespace ik;
int main() try {
    const auto &city = perthMap(true);
    // Use bare ground in covered streets to avoid mistaking their roofs
    // for the pavement. A surveyed crossing supplies its own upper bound.
    Bounds area{{3100, -50, -3150}, {6150, 150, -430}};
    CollisionMesh terrain;
    for (unsigned i = 0; i < city.metro.blocks.size(); ++i) {
        const auto &b = city.metro.blocks[i];
        if (b.layer == 0 && area.overlaps(b)) {
            auto v = city.metro.load(i);
            terrain.vertices.insert(terrain.vertices.end(), v.begin(), v.end());
        }
    }
    if (terrain.vertices.empty())
        throw std::runtime_error("Missing Paris terrain");
    terrain.buildIndex();
    std::cerr << "Hull " << hull << " x " << foot << " m, " << city.metro.blocks.size() << " blocks\n";
    std::cout << std::fixed << std::setprecision(3);
    int id;
    double x0, z0, x1, z1, deck;
    while (std::cin >> id >> x0 >> z0 >> x1 >> z1 >> deck) {
        V a{x0, 0, z0}, b{x1, 0, z1};
        if (!(glm::length(a - b) > 0. && glm::length(a - b) <= 5.001))
            throw std::runtime_error("Invalid segment");
        V n = glm::normalize(V(z0 - z1, 0, x1 - x0));
        V median = (a + b) * .5;
        Surface ground;
        double y = .001;
        if (deck > 0) {
            ground = city.below(median + (deck + .45) * up, 6.5);
            if (ground.kind == Site::Pool)
                throw std::runtime_error("Missing deck at sample " + std::to_string(id));
            y = ground.point.y;
        } else {
            terrain.lower(median + 100. * up, y, ground);
        }
        if (!ground)
            throw std::runtime_error("Missing ground at sample " + std::to_string(id));
        unsigned mask = 0, bit = 1;
        for (double h : {1.8, 3.0})
            for (double offset : {0., -.7, .7}) {
                V m = (y + h) * up + offset * n;
                if (city.intersects(a + m, b + m) || city.intersects(b + m, a + m))
                    mask |= bit;
                bit <<= 1;
            }
        std::cout << "probe " << id << ' ' << y << ' ' << mask << '\n';
    }
    return std::cin.eof() ? 0 : 1;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
