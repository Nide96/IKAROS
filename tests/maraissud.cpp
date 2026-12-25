// CPU contacts only. Exercise the last loaded surfaces, including recut terrain.
#include "perth.hpp"
#include <iostream>

using namespace ik;

namespace {
struct Frame {
    double x, z, angle;
    V operator()(double u, double v, double y) const {
        return {x + u * cos(angle) - v * sin(angle), y, z + u * sin(angle) + v * cos(angle)};
    }
};
constexpr Frame paul{5256.29, 265.36, .414}, court{5410.46, 315.94, .436}, garden{5445, 232, .26};
} // namespace

int main() {
    const auto &map = perthMap(true);
    int checks = 0, faults = 0;
    auto passage = [&](V start, V end, bool blocked, const char *why) {
        for (int i = 0; i < 2; ++i) {
            Surface impact;
            if (map.intersects(start, end, V(hull, foot, hull), nullptr, &impact) != blocked) {
                std::cerr << why << " start " << start.x << ' ' << start.y << ' ' << start.z << " hit "
                          << impact.point.x << ' ' << impact.point.y << ' ' << impact.point.z << '\n';
                ++faults;
            }
            std::swap(start, end);
            ++checks;
        }
    };
    auto level = [&](V p, double wanted, double tolerance, const char *why) {
        auto contact = map.below(p, p.y);
        if (!contact || std::abs(contact.point.y - wanted) > tolerance) {
            std::cerr << why << " at " << p.x << " " << p.y << " " << p.z << " expected " << wanted << " got "
                      << contact.point.y << "\n";
            ++faults;
        }
        ++checks;
    };
    for (double x : {-9.56, 0., 9.56}) {
        for (double y : {9., 10.4})
            passage(paul(x, -7., y), paul(x, 3.54, y), false, "Blocked church door");
        passage(paul(x, 3.54, 9.42), paul(x, 6.11, 9.42), true, "Vestibule screen");
        passage(paul(x, -5., 12.11), paul(x, 2.7, 12.11), true, "Door transom");
    }
    passage(paul(-11., 3.965, 9.6), paul(11., 3.965, 9.6), false, "Vestibule crossing");
    for (double x : {-12.5, -5.1, -3.57, 3.57, 5.1, 12.5})
        passage(paul(x, -3.87, 14.), paul(x, 2.5, 14.), true, "Missing stone order");
    level(paul(0, -7., 11.), 7.64, .045, "Parvis");
    level(paul(0, 3.12, 10.), 8.385, .014, "Vestibule landing");
    level(paul(0., 2.21, 60.), 47.2, .11, "Pediment");
    level(paul(-.1, 38.7, 80.), 68.579, .13, "Crown of crossing");
    level(paul(5.609, 39.452, 70.), 52.5, .16, "IGN dome profile");
    level(paul(.21, 17.205, 62.), 50.38, .46, "Belfry");
    for (double u : {-.84, 0., .84})
        for (double y : {8.89, 9.63, 10.06})
            passage(court(u, 6., y), court(u, -53., y), false, "Gate, court and logis");
    for (double u : {-2.6, 2.73}) {
        passage(court(u, 2.5, 9.), court(u, -10., 9.), true, "Gate jamb");
        passage(court(u, -29., 10.), court(u, -46., 10.), true, "Logis jamb");
    }
    passage(court(0, 3., 10.91), court(0, -1., 10.91), true, "Timber fan");
    passage(court(0, -37., 9.6), court(0, -37., 13.4), true, "Logis vault");
    level(court(0, -3.5, 24.), 13.09, .025, "Terrace above the gate");
    level(court(0, -20., 12.), 7.32, .025, "Paved court");
    level(court(0, -37., 10.), 8.06, .025, "Logis floor");
    level(court(0, -49., 10.), 7.71, .05, "Garden terrace");
    level(court(-7., -37.78, 44.), 26.46, .17, "Logis ridge");
    level(garden(-3.4, 19.5, 11.), 7.40, .035, "Garden intersection");
    passage(court(0, -50., 9.64), garden(-3.4, 19.5, 9.64), false, "South garden walk");
    passage(garden(-3.4, 19.5, 9.64), garden(-2.3, 4.4, 9.64), false, "North garden walk");
    passage(garden(-2.3, 4.4, 9.64), garden(13.18, 5.1, 9.64), false, "Orangery approach");
    for (double x : {12.72, 13.18, 13.65}) {
        for (double y : {9.28, 10.12})
            passage(garden(x, 7., y), garden(x, -14., y), false, "Door to the west arcade");
    }
    for (double x : {-11., -6., 0., 6., 10.5, 14.74})
        passage(garden(x, 5., 9.41), garden(x, -.62, 9.41), true, "Orangery wall");
    passage(garden(13.18, 4., 11.84), garden(13.18, -.34, 11.84), true, "Orangery lintel");
    passage(garden(13.18, -2.4, 10.), garden(33., -2.4, 10.), false, "South arcade");
    passage(garden(13.18, -7., 10.), garden(21., -7., 10.), false, "West arcade exit");
    passage(garden(23.3, -2.4, 10.), garden(23.3, -12., 10.), false, "South arcade exit");

    // Sample all the risers as well as the old/new terrain seam under
    // the corner pavilion. Probe low enough to miss the passage vaults.
    auto walk = [&](V start, V end, double low, double high) {
        int n = int(std::ceil(glm::distance(start, end) / .1));
        double last = 0;
        for (int i = 0; i <= n; ++i) {
            V p = glm::mix(start, end, double(i) / n);
            auto s = map.below(p, 4.);
            if (!s.supports() || s.point.y < low || s.point.y > high ||
                (i && std::abs(last - s.point.y) > .16)) {
                std::cerr << "Discontinuous walk at " << p.x << " " << p.z << " previous " << last
                          << " measured " << s.point.y << " normal " << s.normal.y << "\n";
                ++faults;
            }
            last = s.point.y;
            ++checks;
        }
    };
    for (double x : {-9.56, 0., 9.56})
        walk(paul(x, -8., 9.5), paul(x, 3.8, 9.5), 7.58, 8.4);
    for (double x : {-.75, 0., .75})
        walk(court(x, 1., 9.5), court(x, -53., 9.5), 6.70, 8.08);
    walk(court(0, -53., 9.5), garden(-3.4, 19.5, 9.5), 7.16, 7.77);
    walk(garden(-3.4, 19.5, 9.5), garden(-2.3, 4.4, 9.5), 7.25, 7.54);
    walk(garden(-2.3, 4.4, 9.5), garden(13.18, 5.1, 9.5), 7.25, 7.54);
    for (double x : {12.72, 13.18, 13.65})
        walk(garden(x, 5.1, 9.5), garden(x, -13., 9.5), 7.23, 8.34);
    level(court(-2.12, -37.64, 35.), 28.735, .07, "West chimney");
    level(court(3.91, -37.63, 35.), 28.827, .07, "East chimney");
    level(garden(4., -2., 28.), 18.91, .16, "Orangery ridge");
    level(paul(-7.72, -10.50, 9.), 8.31, .04, "Forecourt bollard");

    // Check the draw distances of the overlays applied on top of toits.ikh.
    for (unsigned index : {7655u, 7656u, 21449u, 25035u, 28621u, 32205u}) {
        const auto &b = map.metro.blocks.at(index);
        if (b.overlayArea != 87 || b.layer != 2 || b.detail != 0) {
            std::cerr << "Lost roof detail in block " << index << "\n";
            ++faults;
        }
        ++checks;
    }
    std::cout << checks << " CPU checks, " << faults
              << " failures • Saint-Paul, Sully and Place des Vosges\n";
    return faults ? 1 : 0;
}
