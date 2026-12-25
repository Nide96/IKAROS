// CPU contacts only. Check both the repaired blocks and the final world.
#include "perth.hpp"
#include <iostream>

using namespace ik;

namespace {
V sens(double u, double v, double y) {
    return {5055.87 + u, y, 410.57 + v};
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
    // Offset axis of the street and court arches. An old wall across
    // either orifice, even behind the new surfaces, must fail this sweep.
    for (double dv : {-1., -.51, 0., .51, 1.}) {
        for (double y : {8.55, 9.90, 11.38}) {
            const auto a = sens(31.13, 12.95 + dv, y), b = sens(23.3, 12.95 + dv, y),
                       c = sens(16.4, 10.9 + dv, y), d = sens(10.53, 7.23 + dv, y);
            passage(a, b, false, "Rue du Figuier");
            passage(b, c, false, "Vault");
            passage(c, d, false, "Court arch");
            if (y == 9.90) {
                walk(a, b, 7.55, 8.07);
                walk(b, c, 7.55, 8.07);
                walk(c, d, 7.55, 8.07);
            }
        }
    }
    passage(sens(10.53, 7.23, 10.10), sens(4.5, .43, 10.4), false, "Court");
    passage(sens(4.5, .43, 10.4), sens(6.13, -6.57, 11), false, "North court");
    passage(sens(6.13, -6.57, 11), sens(16.2, -10.50, 15.5), false, "Above street grille");
    passage(sens(16.2, -10.50, 15.5), sens(22, -12.56, 15.5), false, "Above street grille");
    for (double z : {5., 8.93, 10.69, 15.45, 17.29, 20.05})
        passage(sens(27, z, 9.83), sens(20, z, 9.83), true, "Jamb, side gate, or wing");
    for (double z : {-7.7, -10.45, -13.1})
        passage(sens(22, z, 10.47), sens(11, z, 10.47), true, "Wrought iron");
    passage(sens(19.89, 11.94, 10.), sens(19.89, 11.94, 14.), true, "Vault ceiling");
    passage(sens(-.42, 5.24, 10.18), sens(-5.95, 8.16, 10.18), true, "Stair tower door");
    passage(sens(1.78, -3.93, 10.2), sens(-6.19, -9.07, 10.2), true, "Logis");
    passage(sens(12.32, 6.21, 9.73), sens(16.56, 1.52, 9.73), true, "Side loggia back");
    passage(sens(12.32, 6.21, 9.73), sens(14.55, 3.8, 9.73), false, "Side loggia entrance");
    level(sens(23.3, 12.3, 10.), 7.72, .085, "Gate");
    level(sens(3, 0, 10.), 7.93, .038, "Court grade");
    level(sens(12.1, -8.65, 11.), 8.22, .07, "North court grade");
    level(sens(-6.54, 8.17, 44.), 36.96, .965, "Stair spire");
    level(sens(-22.63, 14.20, 44.), 25.58, .44, "Garden turret");
    level(sens(22.46, 20.39, 44.), 26.26, .44, "Southeast turret");
    level(sens(22.51, 7.39, 44.), 26.06, .44, "East turret");
    level(sens(4.75, -12.36, 44.), 27.94, .26, "North turret");
    level(sens(-5.16, -6.24, 44.), 26.91, .56, "Logis ridge");
    level(sens(11.56, 17.55, 44.), 24.84, .22, "South ridge");
    level(sens(20.04, 11.25, 44.), 24.53, .39, "Gate roof");
    level(sens(2.51, 18.88, 44.), 26.64, .15, "South stack");
    // All four bisectors of the ornamental parterre, the street gate
    // and the small northern stair. Sample the walking support as well
    // as flying the hull in both directions.
    const V centre = sens(-28.1, -12.2, 10.75);
    level(centre, 8.42, .022, "Gravel crossing");
    for (auto end : {sens(-40.5, -18.8, 10.75), sens(-15.6, -5.5, 10.75), sens(-23.7, 1.9, 10.75),
                     sens(-32.1, -26.2, 10.75), sens(-42.1, -7.9, 10.75), sens(-14., -16.3, 10.75)}) {
        passage(centre, end, false, "Garden paths");
        walk(centre, end, 8.37, 8.72);
    }
    for (double offset : {-.47, 0., .47}) {
        V a = sens(-26.39 + offset, 14.74, 10.25), b = sens(-22.48 + offset, 7., 10.25);
        passage(a, b, false, "Garden gate");
        walk(a, b, 8.06, 8.79);
    }
    V top = sens(-19.53, -28.33, 11.72), bottom = sens(-20.76, -26., 11.72);
    passage(top, bottom, false, "Stair handrails");
    walk(top, bottom, 8.45, 9.71, .16);
    for (int i = 0; i < 7; ++i)
        level(glm::mix(top, bottom, (i + .5) / 7), 9.625 - i * 1.04 / 7, .024, "Stone stair");
    for (double x : {-32., -41., -46.})
        passage(sens(x, (x + 53.96) * .618 - 2.4, 10.15), sens(x, (x + 53.96) * .618 - 6.4, 10.15), true,
                "South enclosure");

    for (double dv : {-.41, 0., .41}) {
        V upper = sens(-19.38 + dv * .884, -28.61 + dv * .467, 11.72);
        V lower = sens(-21.61 + dv * .884, -24.48 + dv * .467, 11.72);
        walk(upper, lower, 8.35, 9.76, .16);
        passage(upper, lower, false, "Approach via 7 steps");
    }
    walk(sens(-21.61, -24.48, 10.75), centre, 8.37, 8.68);
    walk(sens(-34.8, .5, 10.75), centre, 8.37, 8.68);

    // Check the actual support of all twenty mapped seats. A displaced
    // board or a missing bench must read as gravel rather than seat height.
    constexpr double benches[][3] = {
        {-27.95, 5.19, 9.055},   {-31.31, 3.43, 9.055},   {-35.56, 1.95, 9.082},   {-40.96, -1.63, 9.055},
        {-45.28, -3.66, 9.055},  {-46.91, -8.94, 9.055},  {-44.46, -13.17, 9.055}, {-20.03, 5.45, 9.055},
        {-13.95, -4.58, 9.082},  {-17.43, 0.08, 9.055},   {-12.43, -9.05, 9.055},  {-10.46, -12.79, 9.055},
        {-14.89, -22.27, 9.055}, {-8.08, -18.66, 9.055},  {-10.92, -20.1, 9.055},  {-42.12, -19.5, 9.082},
        {-38.34, -25.14, 9.055}, {-35.84, -29.39, 9.055}, {-30.57, -30.49, 9.055}, {-26.69, -28.45, 9.055},
    };
    for (auto [u, v, y] : benches)
        level(sens(u, v, 10.), y, .015, "Garden bench");
    const auto paths = [&](std::initializer_list<V> line) {
        for (auto p = line.begin() + 1; p != line.end(); ++p) {
            walk(p[-1], *p, 8.36, 8.72);
            passage(p[-1], *p, false, "Peripheral path");
        }
    };
    paths({sens(-47.3, -6.1, 10.8), sens(-43.9, -4.3, 10.8), sens(-34.8, .5, 10.8), sens(-25.8, 5.3, 10.8),
           sens(-22.5, 7., 10.8), sens(-20.7, 3.7, 10.8), sens(-15.6, -5.5, 10.8), sens(-10.6, -14.5, 10.8),
           sens(-9., -17.6, 10.8), sens(-12.3, -19.4, 10.8), sens(-21.6, -24.5, 10.8),
           sens(-30.4, -29.4, 10.8), sens(-33.8, -31.3, 10.8), sens(-35.6, -28., 10.8),
           sens(-40.5, -18.8, 10.8), sens(-45.3, -9.7, 10.8), sens(-47.3, -6.1, 10.8)});
    paths({sens(-43.9, -4.3, 10.8), sens(-42.1, -7.9, 10.8), sens(-45.3, -9.7, 10.8)});
    paths({sens(-35.6, -28., 10.8), sens(-32.1, -26.2, 10.8), sens(-30.4, -29.4, 10.8)});
    paths({sens(-12.3, -19.4, 10.8), sens(-14., -16.3, 10.8), sens(-10.6, -14.5, 10.8)});
    paths({sens(-25.8, 5.3, 10.8), sens(-23.7, 1.9, 10.8), sens(-20.7, 3.7, 10.8)});
    for (auto [i, count] :
         {std::pair{7474u, 72u}, {17394u, 676u}, {21282u, 12u}, {24868u, 4u}, {28453u, 12u}, {32038u, 4u}}) {
        const auto &block = map.metro.blocks.at(i);
        if (block.overlayArea != 90 || block.count != count || block.layer != (i == 17394 ? 1u : 2u) ||
            block.detail != 0) {
            std::cerr << "Unexpected Sens source block " << i << "\n";
            ++faults;
        }
        ++checks;
    }
    for (unsigned i = 52764; i < 52780; ++i) {
        const auto &b = map.metro.blocks.at(i);
        if (b.overlayArea != 90 || !b.count || b.count > 7000 || (b.layer != 1 && b.layer != 2)) {
            std::cerr << "Unexpected Sens group " << i << "\n";
            ++faults;
        }
        ++checks;
    }
    std::cout << checks << " CPU checks, " << faults << " failures • Hôtel de Sens and garden\n";
    return faults ? 1 : 0;
}
