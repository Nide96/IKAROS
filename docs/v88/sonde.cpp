// Diagnostic de la couche de sol nue. Les ponts et les escaliers sont filtrés en amont.
#include "halles_course.hpp"
#include <iomanip>
#include <iostream>

using namespace ik;
int main() {
    const auto &city = perthMap(true);
    Bounds area{{1450, -50, -3650}, {6500, 150, 500}};
    CollisionMesh terrain;
    for (unsigned i = 0; i < city.metro.blocks.size(); ++i) {
        const auto &b = city.metro.blocks[i];
        if (b.layer == 0 && area.overlaps(b)) {
            auto v = city.metro.load(i);
            terrain.vertices.insert(terrain.vertices.end(), v.begin(), v.end());
        }
    }
    terrain.buildIndex();
    std::cerr << city.metro.blocks.size() << " blocs\n";
    std::cout << std::fixed << std::setprecision(3);
    int id;
    double x, z, dx, dz;
    while (std::cin >> id >> x >> z >> dx >> dz) {
        const V p{x, 0, z}, d{dx, 0, dz}, n{-dz, 0, dx};
        std::cout << "sol " << id;
        double h = -999.;
        for (auto q : {p - d, p, p + d, p - 2. * n, p + 2. * n}) {
            Surface ground;
            double y = .001;
            terrain.lower(q + 100. * up, y, ground);
            if (q == p && ground)
                h = ground.point.y;
            std::cout << ' ' << (ground ? ground.point.y : -999.);
        }
        const V a = p - d + (h + 1.8) * up, b = a + 2. * d;
        const bool hit = h != -999. && (city.intersects(a, b) || city.intersects(b, a));
        std::cout << ' ' << hit << '\n';
    }
    return std::cin.eof() ? 0 : 1;
}
