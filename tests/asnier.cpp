// CPU contacts only. Check both the repaired blocks and the final world.
#include "perth.hpp"
#include <iostream>

using namespace ik;

namespace {
V chalon(double u, double v, double y) {
    return {4893.5 - .59281103 * u - .8053416 * v, y, 251.2 + .8053416 * u - .59281103 * v};
}
V ours(double u, double v, double y) {
    return {4932.8 + .86218455 * u - .50659431 * v, y, 178.8 + .50659431 * u + .86218455 * v};
}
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
    auto walk = [&](V a, V b, double low, double high, double step = .085) {
        int n = int(std::ceil(glm::distance(a, b) / .08));
        double last = 0;
        for (int i = 0; i <= n; ++i) {
            V p = glm::mix(a, b, double(i) / n);
            auto hit = map.below(p, 4.);
            if (!hit.supports() || hit.point.y < low || hit.point.y > high ||
                (i && std::abs(hit.point.y - last) > step)) {
                std::cerr << "Walk at " << p.x << " " << p.z << " previous " << last << " got " << hit.point.y
                          << " normal " << hit.normal.y << "\n";
                ++faults;
            }
            last = hit.point.y;
            ++checks;
        }
    };
    for (double x : {-.08, .06, .2}) {
        V a = chalon(x, 3.8, 11.63), b = chalon(x, -18., 11.63);
        passage(a, b, false, "Chalon carriage entrance");
        walk(a, b, 9.68, 10.48);
    }
    passage(chalon(.06, -18., 11.63), chalon(.06, -18., 35), false, "Court descent");
    passage(chalon(-1.07, 2., 11.63), chalon(-1.07, -2., 11.63), true, "Closed leaf");
    passage(chalon(2.94, 2., 11.63), chalon(2.94, -2., 11.63), true, "Street wing");
    passage(chalon(.06, -5., 11.63), chalon(.06, -5., 16.), true, "Soffit");
    passage(chalon(-.75, -48., 12.9), chalon(-.75, -62., 12.9), false, "Garden");
    walk(chalon(-.75, -48., 12.9), chalon(-.75, -62., 12.9), 10.75, 11.45);
    level(chalon(.11, -29.12, 35.), 28.26, .19, "Front ridge");
    level(chalon(.11, -36.55, 35.), 28.30, .19, "Rear ridge");
    level(chalon(.11, -33.5, 35.), 26.65, .17, "Valley");
    for (double u : {2.09, 2.16, 2.23}) {
        V a = ours(u, -3., 10.4), b = ours(u, 6., 10.4);
        passage(a, b, false, "Shop door 46");
        walk(a, b, 8.68, 9.3);
    }
    passage(ours(-2.87, -2., 10.4), ours(-2.87, 2., 10.4), true, "Closed door 44");
    passage(ours(-.23, 12.77, 32.), ours(-.23, 12.77, 13.4), false, "Timber gallery");
    passage(ours(-.23, 12.77, 15.), ours(-.23, 12.77, 11.), true, "Light well floor");
    level(ours(-.23, 12.77, 32.), 12.55, .14, "Light well");
    level(ours(0., 6.081, 39.), 27.56, .19, "Ourscamp ridge");
    for (auto [i, n] : {std::pair{7409u, 228u},
                        {7410u, 96u},
                        {17362u, 3689u},
                        {17363u, 2219u},
                        {21218u, 171u},
                        {21219u, 24u},
                        {24804u, 57u},
                        {24805u, 8u},
                        {28389u, 165u},
                        {28390u, 24u},
                        {31974u, 55u},
                        {31975u, 8u}}) {
        const auto &b = map.metro.blocks.at(i);
        if (b.overlayArea != 94 || b.count != n || b.detail ||
            b.layer != ((i == 17362 || i == 17363) ? 1u : 2u)) {
            std::cerr << "Unexpected Asnier block " << i << '\n';
            ++faults;
        }
        ++checks;
    }
    for (auto [a, b] : {std::pair{chalon(.06, 3.8, 11.63), chalon(.06, -18., 11.63)},
                        {ours(2.16, -3., 10.4), ours(2.16, 6., 10.4)},
                        {ours(-.23, 12.77, 32.), ours(-.23, 12.77, 15.2)}}) {
        double r = 0;
        while (r < 2. && !map.intersects(a, b, V(r + .01)))
            r += .01;
        std::cout << "Free half-extent " << r << " m\n";
    }
    std::cout << checks << " CPU checks, " << faults << " failures • Chalon and Ourscamp\n";
    return faults ? 1 : 0;
}
