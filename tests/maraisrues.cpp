// CPU only. Exercise the active collision mesh, signs, walkers and shared
// vehicle index after applying all Paris district overlays in game order.
#include "paris_traffic.hpp"
#include <iostream>

using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void streets(const Perth &map) {
    // Class 2 IGN medians at the retained 12 m stations. The ground patches
    // use the existing grade so vehicles, pedestrians and skids agree.
    for (V p : {V(5021.567, 7.94, -54.300), V(5069.513, 8.31, -18.615), V(5126.473, 8.695, 24.843),
                V(5190.734, 9.27, 78.887), V(5419.145, 9.28, -476.802), V(5268.140, 8.29, -358.277),
                V(4947.299, 8.10, -7.259), V(5257.469, 8.20, 24.828), V(5188.874, 9.40, 105.279),
                V(5376.877, 9.74, -458.093), V(5157.504, 8.69, -77.969), V(5385.140, 7.45, 54.482),
                V(5180.166, 7.705, -772.321), V(5316.913, 9.08, -638.516), V(5365.089, 9.33, -602.777)}) {
        auto s = map.below(p + 1.8 * up, 3.);
        check(s.kind == Site::Deck && s.supports() && abs(s.point.y - p.y) < .17, "Marais paving or grade");
        check(!map.intersects(p + .8 * up, p + 1.9 * up, V(.15)), "Furniture in a street");
    }
    V seat(5245.439, 8.511, 55.080), table(5335.503, 9.096, -615.141), shop(5072.089, 8.445, -20.153);
    check(map.intersects(seat + .22 * up, seat + .65 * up, V(.08)), "No bench at Pavée–Malher");
    for (V p : {V(5258.867, 8.199, 17.362), V(5255.638, 8.239, 22.902),
                V(5241.377, 8.820, 60.139), V(5238.597, 8.803, 60.139)})
        check(map.intersects(p + .25 * up, p + .62 * up, V(.08)), "Missing timber seat");
    check(map.intersects(table + .55 * up, table + .88 * up, V(.08)), "Missing café table");
    check(map.intersects(shop + 2.15 * up, shop + 2.82 * up, V(.08)), "No takeaway awning");
    check(!map.intersects(shop + .35 * up, shop + 1.95 * up, V(.18)), "Blocked takeaway queue");

    // Follow both directions on the Saint-Paul cycleway, including the
    // second cut of a tile that already contains the south Marais overlay.
    V a(4998.21, 0., 144.04), b(5230.44, 0., 229.65);
    V lateral = glm::normalize(glm::cross(b - a, up));
    for (double offset : {-1.29, 1.29})
        for (int i = 1; i < 124; ++i) {
            V p = glm::mix(a, b, i / 124.) + offset * lateral;
            auto s = map.below(p + 10. * up, 4.);
            check(s.kind == Site::Deck && s.supports(), "Saint-Paul cycleway interrupted");
            check(!map.intersects(s.point + .50 * up, s.point + 1.8 * up, V(.18)), "Blocked cycleway");
        }

    const auto area = map.metro.blocks.at(2039).overlayArea; // Rosiers, west of the takeaway
    check(area != 0, "Missing Rosiers terrain");
    unsigned trim = 0, close = 0, windows = 0;
    for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
        const auto &block = map.metro.blocks[i];
        if (block.overlayArea != area || block.layer != 2)
            continue;
        trim += block.detail == 58;
        close += block.detail == 132;
        for (const auto &v : map.metro.load(i))
            windows += v.id == 45;
    }
    check(trim == 9 && close == 9 && windows == 28 * 6, "Marais detail or window missing");
}

static void trafficCheck(const ParisTraffic &net) {
    const auto &crossing = net.junctions().at(354);
    check(crossing.a.route == 765 && crossing.footOnly && crossing.pedestrian(), "Lost crossing at Debelleyme");
    check(net.sumoApproaches() == 413 && net.headway(765) == 0, "Inconsistent Marais SUMO references");
    crossing.signs([](const auto &) { check(false, "Stray vehicle sign"); });
    for (V p : {V(5147.015, 7.995, -812.654), V(5163.206, 8.162, -794.938), V(5183.756, 8.456, -772.019),
                V(5199.664, 8.723, -754.048), V(5215.570, 8.948, -736.077), V(5309.214, 9.882, -642.162)}) {
        check(!net.hit(p, 0., .05), "Invisible parked car on rue de Bretagne");
        net.visit(F(p), 0., .5f, [](const auto &car, float) { check(!car.parked, "Parking on market approach"); });
    }
    check(net.hit(V(5210.314, 9.022, -732.721), 0., .05), "Missing opposite parking");
    check(net.hit(V(5158.158, 8.255, -791.330), 0., .05), "Lost slot after removals");

    constexpr unsigned routes[] = {308, 325, 348, 644};
    constexpr unsigned drivers[] = {8, 21, 14, 9};
    F previous[4][21]{};
    unsigned samples = 0, walking = 0;
    for (int k = 0; k < 180 * 16; ++k) {
        double seconds = k / 16.;
        unsigned count[4]{};
        bool seen[4][21]{};
        crossing.walker(seconds, [&](paris_walk::Place p, double, unsigned, bool) {
            check(!net.hit(V(p.point) + .75 * up, seconds, .12), "Vehicle on pedestrian crossing");
            walking += p.manner.moving > .5f;
        });
        net.visit(F(5300, 9, -310), seconds, 620.f, [&](const ParisTraffic::Pose &car, float) {
            check(car.route != 765, "Through traffic on pedestrian Debelleyme");
            for (int j = 0; j < 4; ++j) {
                if (car.route != routes[j])
                    continue;
                unsigned id = car.driver;
                check(!car.parked && id < drivers[j] && !seen[j][id], "Duplicate Marais driver");
                seen[j][id] = true;
                check(!k || glm::distance(previous[j][id], car.position) < 1.f, "Teleport at traffic seam");
                previous[j][id] = car.position;
                check(net.hit(V(car.position), seconds, .05), "Missing Marais vehicle contact");
                ++count[j];
                ++samples;
            }
        });
        for (int j = 0; j < 4; ++j)
            check(count[j] == drivers[j], "Missing Marais driver");
    }
    check(walking > 0, "Missing walker at Vieille-du-Temple");
    std::cout << "Marais: 15 grades, 28 windows, 246 bike samples, " << samples << " driver contacts and "
              << walking << " moving crossing samples\n";
}

int main() {
    streets(perthMap(true));
    trafficCheck(roadTraffic(true));
}
