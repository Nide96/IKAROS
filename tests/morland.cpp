// CPU only. Exercise the passage and its physical obstacles on the packed tiles.
#include "sim.hpp"
#include <iostream>

using namespace ik;
static V at(double u, double v, double y) {
    return {5329. + u * cos(.881) - v * sin(.881), y, 844. + u * sin(.881) + v * cos(.881)};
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
    // Two approaches through the garden. The diagonal stays over paving.
    // The straight path flies above planted beds. Each sweep is reversible.
    for (double offset : {0., -5.5}) {
        V path[] = {at(0., -63., 10.05), at(0., -49., 10.05), at(offset, -38., 10.05),
                    at(0., -31., 10.05), at(0., 29., 10.05),  at(0., 56., 9.1)};
        for (unsigned j = 1; j < std::size(path); ++j) {
            sweep(path[j - 1], path[j], false, "Passage de l'île Louviers");
            sweep(path[j - 1], path[j], false, "Passage clearance", V(.94));
            if (!offset)
                continue;
            int n = int(ceil(glm::distance(path[j - 1], path[j]) / .10));
            double previous = 0.;
            for (int i = 0; i <= n; ++i) {
                V p = glm::mix(path[j - 1], path[j], double(i) / n);
                auto s = map.below(p, 4.);
                require(s.supports() && s.point.y > 6.56 && s.point.y < 7.8, "Missing passage paving");
                require(!i || std::abs(s.point.y - previous) < .008, "Discontinuous paving");
                previous = s.point.y;
                require(!furniture::blocked(true, p, .45) && !storefront::contact(true, p, V(.45)).cause,
                        "Street furniture in the passage");
            }
        }
    }
    // Both bypasses around the market and both covered paths to the garden.
    for (double x : {-10.1, 13.2})
        sweep(at(x, 1.8, 9.78), at(x, 28.1, 9.78), false, "Market bypass");
    for (double x : {-25.3, 27.3})
        sweep(at(x, -57., 10.), at(x, -24.4, 10.), false, "Garden portico");
    int columns = 0;
    auto pier = [&](double u, double v, double y) {
        sweep(at(u - 1., v, y), at(u + 1., v, y), true, "Missing concrete pier", V(.065));
        ++columns;
    };
    for (int i = 0; i < 6; i++)
        pier(-21.42 + 44.84 * i / 5., -52.8, 8.35);
    for (double x : {-21.82, 23.82})
        for (double z : {-46.28, -41.06, -35.84})
            pier(x, z, 8.44);
    for (int i = 0; i < 10; i++)
        pier(-21.5 + 5. * i, -29.66, 8.45);
    for (double x : {-3.19, 4.81})
        for (double z : {4.38, 11.55, 18.72, 25.89})
            pier(x, z, 8.35);
    for (double x : {-3.22, 4.97})
        for (double z : {31.95, 38.52, 44.88, 51.57})
            pier(x, z, 8.04);
    require(columns == 38, "Morland column distribution");
    sweep(at(-3.2, -61, 11.96), at(-3.2, -47, 11.96), true, "Springing on the boulevard");
    sweep(at(0., -12, 9.75), at(0., -12, 16.), true, "Tower soffit");
    sweep(at(0., 3.3, 11.28), at(0., 5.2, 11.28), true, "Market transom");
    sweep(at(2.2, 7.44, 8.3), at(6., 7.44, 8.3), true, "Market shelf");
    sweep(at(-9., 9.38, 10.17), at(-6., 9.38, 10.17), true, "Market glass");
    sweep(at(0., 39., 9.5), at(0., 39., 14.), true, "River vault");
    sweep(at(-16., -41., 8.77), at(-14., -41., 8.77), true, "Tree trunk");
    sweep(at(-100.67, -65., 9.), at(-100.67, -60., 9.), true, "Closed entrance at the Pavillon");
    sweep(at(-100.67, -65., 16.), at(-100.67, -60., 16.), true, "Pavillon fanlight");
    sweep(at(-107., -63., 9.3), at(-94., -63., 9.3), false, "Pavillon pavement");
    level(0., -52., 70., 32.19, .035, "Hostel");
    level(0., -34., 11., 7.71, .035, "Garden");
    level(0., -11., 72., 61.49, .035, "Tower");
    level(-41., 7., 50., 38.1, .035, "West wing");
    level(32.4, 7., 50., 38.08, .035, "East wing");
    level(-34., -17., 49., 42.79, .035, "Plant room");
    level(0., 15., 42., 28.56, .035, "Housing");
    level(0., 40., 38., 31.03, .035, "River gate");
    level(-100.67, -50., 48., 22.78, .16, "Original Pavillon ridge");
    level(-100.67, -64., 12., 7.32, .09, "Original pavement");
    const auto area = map.metro.blocks.at(17452).overlayArea;
    require(area && map.metro.blocks.at(17453).overlayArea == area &&
                map.metro.blocks.at(2488).overlayArea == area &&
                map.metro.blocks.at(2489).overlayArea == area,
            "Missing Morland overlay");
    unsigned surfaces = 0;
    for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
        auto &b = map.metro.blocks[i];
        if (b.overlayArea != area)
            continue;
        if (!b.layer) {
            require(i == 2488 || i == 2489, "Ground changes outside Morland");
            ++surfaces;
        }
        for (const auto &q : map.metro.load(i)) {
            if (!std::isfinite(glm::length(q.p)) || q.id == 7)
                throw std::runtime_error("Invalid geometry or changed lamp");
        }
    }
    require(surfaces == 2, "Unexpected ground replacement count");
    std::cout << checks << " checks, " << columns
              << " columns, 2 passages and their bypasses, closed Pavillon\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
