// CPU contacts only. Probe the actual packed tiles, not a reconstruction of their envelope.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static V local(double u, double v, double y) {
    constexpr double a = -.282;
    return {4149.65 + u * cos(a) - v * sin(a), y, -361.30 + u * sin(a) + v * cos(a)};
}

int main() {
    const auto &map = perthMap(true);
    int checks = 0;
    auto passage = [&](V start, V end, bool blocked, const char *why) {
        for (int i = 0; i < 2; ++i) {
            check(map.intersects(start, end, V(hull, foot, hull)) == blocked, why);
            std::swap(start, end);
            ++checks;
        }
    };
    for (double u : {-4.54, -1.08, 2.38, 5.84})
        for (double y : {10.5, 11.2})
            passage(local(u, 5., y), local(u, -4., y), false, "False wall in station portal");
    for (double u : {-6.27, -2.81, .65, 4.11, 7.57})
        passage(local(u, 1., 10.), local(u, -2., 10.), true, "Missing portal jamb");
    passage(local(2.38, 14., 10.76), local(2.38, -9., 10.76), false, "FPV ingress");
    passage(local(2.38, 3., 12.25), local(2.38, -1., 12.25), true, "Station transom");
    passage(local(2.38, -6., 11.), local(2.38, -6., 14.), true, "Glazed roof contact");
    passage(local(-1., -4., 10.), local(-1., -4., 6.), true, "Moving stair surface");
    const auto roof = map.below(local(1., -7., 27.), 24.);
    const auto footwell = map.below(local(1., -7., 10.), 10.);
    check(roof && roof.point.y > 12.85 && roof.point.y < 13.25, "IGN canopy height");
    check(footwell && footwell.point.y > 5.8 && footwell.point.y < 6.3, "Old street in escalator well");
    const auto landing = map.below(local(0., -14.1, 8.), 6.);
    check(landing && std::abs(landing.point.y - 3.27) < .02, "Missing lower landing");
    passage(local(-2.2, -14., 4.1), local(-.3, -14., 4.1), false, "Passenger turning space");
    for (bool west : {true, false}) {
        auto facade = [&](double u, double v, double y) {
            const double a = west ? -1.176 : 1.955;
            return V((west ? 4173. : 4245.66) + u * cos(a) - v * sin(a), y,
                     (west ? -54.4 : -22.15) + u * sin(a) + v * cos(a));
        };
        // The middle bays of the west stage front stop below its recessed attic.
        // On the east the high gallery is flush with the five arched bays.
        auto cornice = map.below(facade(0., -1., 55.), 45.);
        check(cornice && std::abs(cornice.point.y - (west ? 24.72 : 29.84)) < .18, "Theatre ledge");
        auto drum = map.below(facade(0., west ? -12.1 : -7.6, 55.), 45.);
        check(drum && std::abs(drum.point.y - (west ? 40.89 : 41.46)) < .2, "Stage roof");
        for (int i = -2; i <= 2; ++i) {
            double u = 4.9 * i;
            passage(facade(u, 1.4, 17.), facade(u, -1.2, 17.), true, "Missing arched bay");
            passage(facade(u, 3.6, 20.), facade(u, 1.1, 20.), false, "Leftover window or balcony");
        }
    }
    std::cout << checks << " sweeps, Navarre doorways, canopy, escalators and both theatre fronts OK\n";
}
