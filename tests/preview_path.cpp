#include "gpu/pilot.hpp"
#include "gpu/preview_path.hpp"
#include "gpu/paris_inspection.hpp"
#include <iostream>
using namespace ik;
int main() try {
    if (gpu::previews::inspectDistricts().size() != 200)
        return 1;
    // Load the real streamed contacts, including a split across two
    // different previous districts. Check both obstructions and openings.
    const auto &land = perthMap(true);
    auto vertical = [&](double x, double z, double low, double high) {
        return land.intersects({x, low, z}, {x, high, z}, V(.18));
    };
    if (!vertical(2157.46, -184.43, 62., 74.) || !vertical(2172.98, -176.61, 62., 74.) ||
        vertical(2165.22, -180.49, 56., 76.) || !vertical(666.98, -1190.4, 76., 83.) ||
        !vertical(4736.10, 1660.70, 47., 53.) || !vertical(819.21, -554.43, 34., 40.) ||
        !vertical(-756.7, 749.58, 11., 26.) || vertical(-755.26, 750.97, 17., 21.))
        throw std::runtime_error("Silhouettes ou passages parisiens incorrects");
    int count = 0;
    for (int map = 0; map < 3; ++map) {
        gpu::Pilot pilot(map == 0, 0, false, false, true, map == 2, true);
        const auto n = map == 0 ? parisSites.size() : map == 1 ? perthSites.size() : alpineSites.size();
        for (int i = 0; i < int(n); ++i) {
            pilot.startFree(i);
            clip::Key key{map, i};
            gpu::PreviewPath path(key, pilot.f);
            if (!path.clear(map)) {
                std::cerr << "Obstacle " << key.file() << '\n';
                continue;
            }
            auto prev = path.pose(0);
            for (unsigned j = 0; j < clip::frames; ++j) {
                auto p = path.pose(j);
                // A short sweep wholly inside a wall can miss every triangle.
                // Only the Eiffel Tower and Place du Tertre start under cover.
                if (map != 2 && !(map == 0 && (i == 2 || i == 42)) &&
                    perthMap(map == 0).below({p.p.x, 420., p.p.z}, 425.).point.y > p.p.y)
                    throw std::runtime_error("Caméra sous un toit " + key.file());
                if (glm::distance(p.p, prev.p) > .65 || glm::dot(prev.q * ahead, p.q * ahead) < .998 ||
                    std::abs(glm::length(p.q) - 1.) > 1.e-6 || glm::length(p.v) > 13. ||
                    glm::distance(p.p, path.subject) < 3.)
                    throw std::runtime_error("Mouvement invalide " + key.file());
                prev = p;
            }
            if (glm::distance(prev.p, path.pose(0).p) < 3.)
                throw std::runtime_error("Vol figé " + key.file());
            ++count;
        }
    }
    std::cout << count << " départs dégagés sur les trois cartes\n";
    return count != int(parisSites.size() + perthSites.size() + alpineSites.size());
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
