// Second pass over the union of two alerts lists. Use the same bare ground
// and sampling as v88, then look for an individual mesh explaining the contact.
#include "halles_course.hpp"
#include <iostream>
#include <iomanip>

using namespace ik;
int main() try {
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
    auto level = [&](V p) {
        Surface ground;
        double y = .001;
        terrain.lower(p + 100. * up, y, ground);
        if (!ground)
            throw std::runtime_error("Missing surface");
        return ground.point.y;
    };
    std::cout << std::fixed << std::setprecision(3);
    int id;
    double x, z, dx, dz;
    while (std::cin >> id >> x >> z >> dx >> dz) {
        const V p{x, 0, z}, d{dx, 0, dz}, n{-dz, 0, dx}, r(hull, foot, hull);
        const double h = level(p);
        const V a = p - d + (h + 1.8) * up, b = a + 2. * d;
        std::cout << "diag " << id << " " << h << " " << level(p - d) << " " << level(p + d) << " "
                  << level(p - 2. * n) << " " << level(p + 2. * n);
        if (!city.intersects(a, b) && !city.intersects(b, a)) {
            std::cout << " 0 - - -\n";
            continue;
        }
        const int steps = std::max(1, int(ceil(2 * glm::length((b - a) / r))));
        auto touches = [&](const auto &mesh) {
            for (int j = 0; j <= steps; ++j) {
                V q = glm::mix(a, b, double(j) / steps);
                if (mesh.hit({F(q - r), F(q + r)}, q, 1. / r, nullptr))
                    return true;
            }
            return false;
        };
        int block = -1, layer = -1;
        V mid = (a + b) * .5;
        if (!touches(city)) {
            for (unsigned k = 0; k < city.metro.blocks.size(); ++k) {
                const auto &candidate = city.metro.blocks[k];
                if (!candidate.overlaps({F(mid - 1.5 * V(1)), F(mid + 1.5 * V(1))}))
                    continue;
                CollisionMesh m;
                m.vertices = city.metro.load(k);
                if (m.vertices.empty())
                    continue;
                m.buildIndex();
                if (touches(m)) {
                    block = int(k);
                    layer = candidate.layer;
                    break;
                }
            }
            if (block < 0)
                throw std::runtime_error("Unattributed contact " + std::to_string(id));
        }
        std::cout << " 1 " << block << " " << layer << " ";
        double clear = 0;
        for (double off : {-.5, .5, -1., 1., -1.5, 1.5}) {
            const V q = p + off * n;
            const V u = q + (level(q) + 1.8) * up - d, v = u + 2. * d;
            if (!city.intersects(u, v) && !city.intersects(v, u)) {
                clear = off;
                break;
            }
        }
        if (clear)
            std::cout << clear;
        else
            std::cout << "-";
        std::cout << "\n";
    }
    return std::cin.eof() ? 0 : 1;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
