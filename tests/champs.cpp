// Geometric tests on the packaged Paris map. These do not measure graphics.
#include "perth.hpp"
#include "paris_traffic.hpp"
#include "terrace.hpp"
#include <iostream>

using namespace ik;
namespace {
int errors = 0;
V at(double s, double t, double y) {
    const V origin(392.22036, 0., -1881.3108), dir(.89684878, 0., .44233728);
    return origin + dir * s + V(-dir.z, 0., dir.x) * t + y * up;
}
void check(bool valid, const char *what, double s, double t) {
    if (!valid && ++errors < 18)
        std::cerr << what << " à " << s << " m, déport " << t << " m.\n";
}
void passage(const Perth &city) {
    // Independent decimetre trace. Sweep the entire hull in both halves,
    // from one open ramp to the other, including both portal seams.
    struct Point {
        double s, t, h;
    };
    constexpr Point path[]{
        {-249., -20.6, 27.1}, {-230., -20.8, 27.1}, {-211., -20.8, 26.3}, {-181.4, -20.7, 25.},
        {-94., -21.9, 24.2},  {-78., -23.3, 24.1},  {-13., -34.7, 23.9},  {12., -35.8, 23.9},
        {41., -31.2, 23.8},   {60., -27.3, 23.8},   {85., -23.5, 23.7},   {154., -21.5, 23.7},
        {195., -21.1, 23.7},  {210., -21.1, 24.1},  {236., -21.1, 25.4},  {247., -21., 25.6},
    };
    for (double offset : {-1.32, 0., 1.32}) {
        V prev{};
        for (auto &p : path) {
            V next = at(p.s, p.t + offset, p.h + 1.19);
            if (&p != path)
                check(!city.intersects(prev, next), "Trajectoire obstruée", p.s, p.t + offset);
            prev = next;
            const auto floor = city.below(next, 1.7);
            check(floor && std::abs(floor.point.y - p.h) < .21, "Sol discontinu", p.s, p.t);
            if (std::abs(p.s) < 169.) {
                check(city.intersects(next, next + 1.5 * up), "Plafond absent", p.s, p.t);
                check(!city.intersects(next, next + .92 * up), "Gabarit insuffisant", p.s, p.t);
            }
        }
    }
    for (auto &p : path) {
        if (std::abs(p.s) > 168.)
            continue;
        V a = at(p.s, p.t, p.h + 1.);
        for (double offset : {-4.2, 4.2})
            check(city.intersects(a, at(p.s, p.t + offset, a.y)), "Paroi absente", p.s, p.t + offset);
    }
}
void etoile(const Perth &city) {
    // Surface-height samples above the two lower returns on the Arc apron.
    // Probe across each boundary and include exact vertices and shared edges.
    int supports = 0;
    for (int x = 360; x <= 384; ++x)
        for (int z = -1918; z <= -1896; ++z) {
            V p(x, 32.2, z);
            auto hit = city.below(p, 1.2);
            check(hit && hit.kind == Site::Terrain && hit.supports(), "Raccord du parvis nord", x, z);
            supports += hit.supports();
        }
    for (int x = 352; x <= 360; ++x)
        for (int z = -1892; z <= -1878; ++z) {
            V p(x, 32.2, z);
            auto hit = city.below(p, 1.2);
            check(hit && hit.kind == Site::Terrain && hit.supports(), "Raccord du parvis ouest", x, z);
            supports += hit.supports();
        }
    for (V p : {V(374.1, 31.63, -1904.3), V(356.1, 31.51, -1886.1)}) {
        auto deck = city.below(p + .4 * up, 1.);
        check(deck && abs(deck.point.y - p.y) < .07 && city.clearToLand(deck, deck.tilt(), .084),
              "Atterrissage sur le parvis", p.x, p.z);
        check(city.intersects(p + .42 * up, p - .32 * up) &&
                  !city.intersects(p - .32 * up, p - 3. * up),
              "Collision du parvis", p.x, p.z);
    }
    std::cout << supports << " appuis au pied de l'Arc\n";
}
void centre(const Perth &city) {
    struct Pair {
        double s, t;
    };
    // Centres independently rounded to centimetres. A painted circle or
    // solitary sprite cannot replace either the full mast or the basin rim.
    constexpr Pair basins[]{{1197.36, -23.58}, {1198.24, 23.68},  {1227.84, -36.53},
                            {1228.76, 36.43},  {1258.09, -23.57}, {1259.33, 23.63}};
    for (auto [s, t] : basins) {
        const auto grass = city.below(at(s + 5.2, t, 14), 12.);
        check(bool(grass), "Pelouse absente", s, t);
        const double y = grass.point.y;
        for (double h : {2., 11.9})
            check(city.intersects(at(s - .5, t, y + h), at(s + .5, t, y + h)), "Mât absent", s, t);
        check(!city.intersects(at(s, t, y + 13.65), at(s, t, y + 15.)), "Mât trop haut", s, t);
        auto lip = city.below(at(s + 4.46, t, y + 1.), 1.8);
        check(lip && lip.point.y > y + .09, "Margelle absente", s, t);
    }
    struct Stairs {
        double start, end, t;
    };
    constexpr Stairs entrances[]{{149.92, 140.28, -32.34},  {432.22, 424.23, -19.91},
                                 {443.92, 439.07, -19.99},  {457.55, 451.69, 20.12},
                                 {978.01, 971.14, 18.93},   {978.40, 971.88, -18.73},
                                 {1003.84, 1009.71, 18.90}, {1004.11, 1010.13, -18.73}};
    for (auto [s, end, t] : entrances) {
        const auto top = city.below(at(s - .1 * (end - s), t, 36.), 35.);
        const auto lower = city.below(at(.16 * s + .84 * end, t, top.point.y + .5), 4.);
        check(top && lower && top.point.y - lower.point.y > 1.65, "Escalier bouché", s, t);
    }
    int visible = 0, patrons = 0;
    cafe::visit(
        true, F(at(700., 0., 18.)), 455.f, 12.,
        [&](const cafe::Table &table) {
            ++visible;
            V p(table.center);
            auto base = city.below(p + .36 * up, .5);
            check(base && std::abs(base.point.y - p.y) < .02, "Terrasse flottante", p.x, p.z);
            check(!table.parasol && city.intersects(p + 2. * up, p + 3.2 * up), "Toile absente ou double",
                  p.x, p.z);
        },
        [&](const auto &p, double, unsigned, bool) { patrons += p.manner.seated; });
    check(visible == 72 && patrons == 144, "Tables ou clients manquants", 700, 0);
}

void checkRefuges() {
    // Probe the interior of all seven median refuges. Test the actual poses
    // returned by the traffic manager, including the tricolour car.
    constexpr double offsets[]{1260.5, 1397.5, 1495.2, 1617.3, 1734.4, 1952.3, 2009.5};
    int samples = 0, special = 0;
    for (int k = 0; k < 800; ++k)
        parisTraffic().visit(F(at(1630., 0., 7.)), .6 * k, 418.f, [&](const auto &p, float) {
            if (p.parked)
                return;
            F d = p.position - champs::origin;
            const double s = glm::dot(d, champs::axis), t = glm::dot(d, champs::side);
            if (s < 1254. || s > 2017. || std::abs(t) > 10.)
                return;
            ++samples;
            special += p.deuche;
            for (double x : offsets)
                if (std::abs(s - x) < 1.86)
                    check(t < -1.02 || t > .67, "Voiture sur un refuge", s, t);
        });
    std::cout << samples << " positions dont " << special << " de la 2 CV\n";
    check(samples > 200 && special > 0, "Trafic absent", 1630., 0.);
}
} // namespace

int main() {
    const auto &city = perthMap(true);
    etoile(city);
    passage(city);
    centre(city);
    checkRefuges();
    if (errors)
        std::cerr << errors << " contrôles en échec.\n";
    return errors != 0;
}
