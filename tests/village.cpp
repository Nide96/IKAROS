// CPU only. Verify the four open porches, court connection and physical obstacles.
#include "sim.hpp"
#include <iostream>

using namespace ik;
static V at(double u, double v, double y) {
    return {5216.97 + u * cos(-1.053) - v * sin(-1.053), y, 426.31 + u * sin(-1.053) + v * cos(-1.053)};
}

int main() try {
    const auto &map = perthMap(true);
    int checks = 0;
    auto require = [&](bool ok, const char *label) {
        if (!ok)
            throw std::runtime_error(label);
        ++checks;
    };
    auto sweep = [&](V a, V b, bool solid, const char *label, V radius = V(hull, foot, hull)) {
        require(map.intersects(a, b, radius) == solid, label);
        require(map.intersects(b, a, radius) == solid, label);
    };
    auto level = [&](double u, double v, double start, double target, double tolerance, const char *label) {
        auto s = map.below(at(u, v, start), 90.);
        if (!s || std::abs(s.point.y - target) > tolerance)
            throw std::runtime_error(std::string(label) + " Y=" + std::to_string(s.point.y));
        ++checks;
    };
    auto walk = [&](std::initializer_list<V> points, const char *label) {
        auto prev = *points.begin();
        for (auto next : points) {
            double length = glm::distance(prev, next);
            if (length < .0001)
                continue;
            sweep(prev, next, false, label);
            sweep(prev, next, false, label, V(.9));
            int n = int(ceil(length / .1));
            double previous = 0.;
            for (int j = 0; j <= n; ++j) {
                V p = glm::mix(prev, next, double(j) / n);
                auto s = map.below(p, 3.);
                require(s.supports() && s.point.y >= 7.0 && s.point.y < 8.95, "Missing court pavement");
                require(!j || std::abs(s.point.y - previous) < .026, "Ground step in the passage");
                previous = s.point.y;
                require(!furniture::blocked(true, p, .55) && !storefront::contact(true, p, V(.55)).cause,
                        "Shared street furniture or display in passage");
            }
            prev = next;
        }
    };
    walk({at(2.06, -31.6, 9.95), at(2.10, -17., 10.05), at(2.7, 3.10, 9.60), at(1.76, 17.6, 9.15),
          at(1.04, 27.1, 9.10), at(.90, 29.3, 9.10)},
         "Central crossing");
    walk({at(-36.6, -31.7, 9.6), at(-36.9, -19.8, 9.9), at(-40.2, -15., 10), at(-40.3, -7., 10),
          at(-38.7, -3, 9.8), at(-34., 3., 9.6), at(-32.9, 10., 9.2), at(-32.94, 12., 9.15),
          at(-35.6, 24., 8.85), at(-35.96, 26., 8.85)},
         "Rabelais crossing");
    walk({at(2.7, 3.45, 9.7), at(-35., 3.45, 9.7)}, "Gallery and terrace connection");

    for (auto p : {V(2.1, 10., -21.8), V(1.4, 9.15, 22.1), V(-36.76, 9.90, -24.4), V(-34.27, 8.95, 18.)}) {
        auto inner = at(p.x, p.z, p.y);
        sweep(inner, at(p.x, p.z, p.y + 2.6), true, "Missing porch soffit");
        for (double side : {-1., 1.})
            sweep(inner, at(p.x + side * 2., p.z, p.y), true, "Missing inner lining");
    }
    sweep(at(-27.33, 1.58, 9.62), at(-27.33, -1.34, 9.62), false, "West loggia");
    sweep(at(-27.33, 1.58, 9.62), at(-27.33, -2.62, 9.62), true, "West loggia rear wall");
    sweep(at(-25.91, 1.58, 9.62), at(-25.91, -1.34, 9.62), true, "West loggia pillar");
    sweep(at(-17.65, 2.1, 9.52), at(-17.65, .18, 9.52), false, "East loggia");
    sweep(at(-17.65, 2.1, 9.52), at(-17.65, -1.19, 9.52), true, "East loggia rear wall");
    sweep(at(-28.63, 10.32, 9.24), at(-28.63, 10.32, 11.44), true, "Café canopy");
    sweep(at(-29.62, 9.52, 9.22), at(-29.62, 9.52, 8.26), true, "Café table");
    sweep(at(-31.25, 8.35, 9.31), at(-31.25, 8.35, 8.10), true, "Tub beside the terrace");
    sweep(at(-38.43, -12.34, 10.06), at(-37.1, -12.34, 10.06), true, "Existing tree in Cour Rabelais");
    // No roof or street replaced. Levels are those of the source map.
    level(2.1, -21.8, 39., 29.116, .01, "Central west roof");
    level(1.4, 22.1, 39., 26.822, .01, "Central east roof");
    level(-36.76, -24.4, 39., 27.677, .01, "Rabelais west roof");
    level(-34.27, 18., 39., 27.838, .01, "Rabelais east roof");
    level(-40.3, -13., 10., 8.548, .01, "Rabelais island");
    level(-25.4, 3.1, 10., 8.044, .01, "Connecting walk");
    level(-36.6, -31., 10., 7.937, .025, "Rue des Jardins-Saint-Paul");
    level(1.1, 29., 10., 7.511, .025, "Rue Saint-Paul");

    // A later street overlay may legitimately inherit the terrain tile.
    // Identify this district by its first newly appended block instead.
    std::ifstream archive(resource("assets/paris/village.ikh"), std::ios::binary);
    char magic[4];
    uint32_t firstAdded = 0;
    require(archive.read(magic, 4) && !memcmp(magic, "IKH1", 4) &&
                archive.read(reinterpret_cast<char *>(&firstAdded), sizeof(firstAdded)),
            "Missing Village header");
    const auto area = map.metro.blocks.at(firstAdded).overlayArea;
    require(area != 0, "Village archive absent from reader");
    unsigned blocks = 0;
    for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
        auto &b = map.metro.blocks[i];
        if (b.overlayArea != area)
            continue;
        require(b.layer != 3 && (b.layer != 0 || i == 2296), "Unexpected terrain or tree block");
        for (const auto &q : map.metro.load(i)) {
            if (!std::isfinite(glm::length(q.p)) || q.id == 7)
                throw std::runtime_error("Invalid geometry or changed lamp");
        }
        ++blocks;
    }
    require(blocks >= 8, "Village layer absent");
    std::cout << checks << " checks, four porches, two galleries and connected courtyards\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
