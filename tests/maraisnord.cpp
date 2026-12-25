// CPU only. Sweeps and terrain samples on the actual Marais archives.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
struct Frame {
    double x, z, a;
    V operator()(double u, double v, double y) const {
        return {x + u * cos(a) - v * sin(a), y, z + u * sin(a) + v * cos(a)};
    }
};
static constexpr Frame sale{5308.655, -280.98, -.8286}, carna{5348., -6., -1.118},
    market{5293.88, -645.90, .659};

int main() try {
    const auto &map = perthMap(true);
    int checks = 0;
    auto passage = [&](V a, V b, bool hit, const char *label) {
        for (int i = 0; i < 2; ++i) {
            if (map.intersects(a, b, V(hull, foot, hull)) != hit)
                throw std::runtime_error(label);
            std::swap(a, b);
            ++checks;
        }
    };
    auto height = [&](V p, double expected, double tolerance, const char *label) {
        auto s = map.below(p, 60.);
        if (!s || std::abs(s.point.y - expected) > tolerance)
            throw std::runtime_error(std::string(label) + " Y=" + std::to_string(s.point.y));
        ++checks;
    };
    for (double u : {-.65, .38, 1.31}) {
        for (double y : {10.05, 11.1, 12.12})
            passage(sale(u, 31.7, y), sale(u, 3., y), false, "Hôtel Salé carriage entrance");
        passage(sale(u, 31.7, 14.95), sale(u, 24., 14.95), true, "Hôtel Salé upper lintel");
    }
    for (double u : {-2.25, 2.95})
        passage(sale(u, 31., 11.), sale(u, 25., 11.), true, "Hôtel Salé side pier");
    height(sale(7., -8.91, 51.), 33.24, .15, "Hôtel Salé ridge");
    height(sale(14., 8., 33.), 15.78, .08, "Picasso gallery");
    height(sale(1., 4.5, 15.), 9.77, .12, "Picasso courtyard");
    height(sale(8., -29., 14.), 9.48, .06, "Picasso garden");
    for (double x : {-22., -21.05, -20.1}) {
        for (double y : {8.74, 9.43, 10.36})
            passage(carna(x, 19.5, y), carna(x, .33, y), false, "Carnavalet entrance");
        passage(carna(x, 17., 12.45), carna(x, 6., 12.45), true, "Carnavalet lintel");
    }
    for (double u : {-23.44, -18.95})
        passage(carna(u, 19., 10.), carna(u, 6., 10.), true, "Carnavalet gate jamb");
    passage(carna(-21.2, 1.1, 8.85), carna(-21.2, -4., 8.85), true, "Statue plinth");
    for (double v : {-37.85, -37.13, -36.42}) {
        for (double y : {9.17, 10.66, 11.81})
            passage(carna(-37.1, v, y), carna(6., v, y), false, "Garden porticoes");
        passage(carna(-37.1, v, 14.22), carna(6., v, 14.22), true, "Garden gallery above passages");
    }
    height(carna(-21., 11., 33.), 21.62, .21, "Sévigné ridge");
    height(carna(-21., 2., 11.), 7.8, .11, "Louis XIV court");
    height(carna(1., -37., 14.), 8.07, .06, "North garden");
    height(carna(-21., -37., 14.), 8.22, .06, "South garden");
    // Paris Data 450081001. The basin replaced part of the old hedge.
    height(carna(8.073, -49.732, 14.), 10.68, .035, "Wallace crown");
    height(carna(8.90, -49.732, 9.5), 7.98, .04, "Wallace paving");
    passage(carna(8.073, -51., 8.57), carna(8.073, -48.4, 8.57), true, "Wallace pedestal");
    passage(carna(8.073, -51., 10.27), carna(8.073, -48.4, 10.27), true, "Wallace dome");
    passage(carna(9.30, -51., 8.45), carna(9.30, -40., 8.45), false, "North gravel path");
    // Grass projects on XZ only. The vertical faces of the four parterres
    // must use the hedge shader, otherwise they form stripes at low altitude.
    unsigned hedgeSides = 0;
    const auto area = map.metro.blocks.at(14365).overlayArea;
    for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
        if (!area || map.metro.blocks[i].overlayArea != area)
            continue;
        for (const auto &v : map.metro.load(i)) {
            if (v.id != 31 || std::abs(int(v.n[1])) > 8)
                continue;
            if (v.params == 22)
                throw std::runtime_error("Flat lawn on a vertical hedge");
            hedgeSides += v.params == 23;
        }
    }
    if (hedgeSides < 500)
        throw std::runtime_error("Missing clipped hedges in the museum gardens");
    ++checks;
    for (double u : {-1., 0., 1.})
        passage(market(u, -1.7, 10.3), market(u, 2., 10.3), true, "Market must stay closed");
    for (int i = 0; i < 4; i++) {
        double u = 4.87 + 3.48 * i;
        passage(market(u, -2.62, 9.72), market(u, -.52, 9.72), true, "Market counter");
        passage(market(u, -1., 10.48), market(u, -1., 12.65), true, "Market awning");
    }
    passage(market(3.55, -2.71, 10.22), market(16., -2.71, 10.22), false,
            "Customers beside the market stalls");
    height(market(11.25, 3.15, 30.), 16.5, .15, "Shop ridge");
    std::cout << checks << " tests on the two townhouses, gallery floors and market facade OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
