// CPU only. Verify pedestrian surfaces and access to the four approaches
// with both late Châtelet overlays, plus shared traffic and contact timing.
#include "paris_traffic.hpp"
#include <iostream>

using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

int main() {
    const auto &map = perthMap(true);
    // IGN class 2 medians near the street axes. The raw sample and
    // interpolation residuals are documented alongside the metric plan.
    for (V p : {V(4220., 8.78, -347.3), V(4276.16, 8.89, -306.71), V(4275.28, 8.26, -515.76),
                V(4203.76, 9.09, -274.32), V(4193.51, 9.24, -60.69)}) {
        auto ground = map.below(p + 1.8 * up, 3.);
        check(ground.kind == Site::Deck && ground.supports() && abs(ground.point.y - p.y) < .19,
              "Missing or displaced paving");
        check(!map.intersects(p + 1.10 * up, p + 1.65 * up, V(.15)), "Furniture in pedestrian corridor");
    }
    V centre(4194.64, 9.24, -63.47);
    V seat(4197.787, 9.24, -62.184);
    check(map.intersects(seat + .15 * up, seat + .70 * up, V(.08)), "No contact on stone seat");
    check(!map.intersects(centre + .25 * up, centre + .70 * up, V(.08)), "Blocked west approach");

    const auto &net = roadTraffic(true);
    check(net.headway(369) == 0 && net.headway(519) == 0, "Rambuteau reopened");
    constexpr unsigned deliveries[] = {435, 814};
    F previous[2]{};
    unsigned samples = 0;
    for (int k = 0; k < 120 * 16; ++k) {
        double seconds = k / 16.;
        unsigned count[2]{};
        net.visit(F(4210, 9, -335), seconds, 395.f, [&](const ParisTraffic::Pose &car, float) {
            check(car.route != 411 && car.route != 519 && car.route != 369, "Through traffic on pedestrian street");
            for (int j = 0; j < 2; ++j) {
                if (car.route != deliveries[j])
                    continue;
                check(!car.parked && car.driver == 0 && car.variant == 15, "Wrong delivery driver or model");
                check(!k || glm::distance(previous[j], car.position) < 1.f, "Teleport at delivery seam");
                previous[j] = car.position;
                check(net.hit(V(car.position), seconds, .05), "Missing delivery contact");
                ++count[j];
                ++samples;
            }
        });
        for (auto n : count)
            check(n == 1, "Missing or duplicate delivery van");
    }
    std::cout << "Halles: 5 grades, west approach, no circulating Palmier traffic, " << samples
              << " continuous van poses with contacts\n";
}
