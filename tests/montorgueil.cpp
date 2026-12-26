// Flight clearances and traffic on the packed Paris map. CPU only.
#include "halles_course.hpp"
#include "paris_traffic.hpp"
#include "storefront.hpp"
#include <iostream>

using namespace ik;
int main() {
    const auto &city = perthMap(true);
    int errors = 0, sweeps = 0;
    auto check = [&](bool ok, const char *reason) {
        if (!ok) {
            std::cerr << reason << '\n';
            ++errors;
        }
    };
    auto sweep = [&](V a, V b, bool blocked, const char *reason) {
        const V ext(hull, foot, hull);
        check(city.intersects(a, b, ext) == blocked && city.intersects(b, a, ext) == blocked, reason);
        sweeps += 2;
    };

    const V down = glm::normalize(V(-5.18, 0, -1.71));
    auto stair = [&](double along, double across, double height) {
        return V(4233.36, 8.4958285, -1118.66) + along * down + across * glm::cross(down, up) + height * up;
    };
    for (double offset : {-.6, 0., .6}) {
        for (int i = 0; i < 19; ++i) {
            double u = (i + .5) * (5.45 / 19.);
            // Ground plane fitted at the entrance. The staircase frame
            // follows the sloping kerb, including the lateral camber.
            V expected = stair(u, offset, -.05396 * u + .02891 * offset - .165 * (i + 1));
            const Surface surface = city.below(expected + .17 * up, .36);
            if (!surface || std::abs(surface.point.y - expected.y) > .008) {
                std::cerr << "Step " << i << " observed " << surface.point.y << " expected " << expected.y
                          << '\n';
                ++errors;
            }
        }
        sweep(stair(-.4, offset, 1.05), stair(4.81, offset, -1.75), false, "Obstruction on the stairs");
        sweep(stair(4.81, offset, -1.75), stair(6., offset, -1.75), true, "Missing station end wall");
    }
    const V south = glm::normalize(V(-.1223, 0, .99249));
    auto portal = [&](double along, double across, double height) {
        return V(4218.95, 8.38, -1113.25) + along * south + across * glm::cross(south, up) + height * up;
    };
    for (double offset : {-1.2, 0., 1.2})
        for (double h : {1.6, 3.8})
            sweep(portal(-5., offset, h), portal(5., offset, h), false, "Blocked market gate");
    for (double side : {-1., 1.}) {
        sweep(portal(-2., side * 3.13, .37), portal(2., side * 3.13, .37), true, "Missing planter");
        sweep(stair(2., .7 * side, .42), stair(2., 1.7 * side, .42), true, "Missing railing");
    }
    sweep(portal(-1., 0., 5.42), portal(1., 0., 5.42), true, "Missing hanging lantern");
    // Two rows of flower pots and cakes flank the original double doors.
    // The full hull must be able to approach each one below the canopy.
    for (V origin : {V(4084.17, 7.447, -998.06), V(4184.411, 6.558, -899.839)}) {
        const auto fronts = storefront::locations(true);
        const auto it = std::find_if(fronts.begin(), fronts.end(),
                                     [&](const auto &f) { return glm::length(V(f.wall) - origin) < .01; });
        check(it != fronts.end(), "Missing original storefront");
        if (it == fronts.end())
            continue;
        for (float h : {.29f, .95f, 1.66f})
            for (float offset : {-.15f, 0.f, .15f})
                sweep(it->at(offset, h, .5f), it->at(offset, h, 1.95f), false, "Obstructed central door");
    }
    // Named landmarks have closed glazing and a clear street approach.
    // The lower level of the Variétés projects farther than the bookshops.
    struct Frontage {
        double x, y, z, nx, nz, width;
        const char *name;
    };
    constexpr Frontage venues[] = {
        {4217.311, 10.377, -1168.246, .994068, .108756, 5.10, "Petite Egypte"},
        {3972.621, 11.74, -1562.766, .262104, -.96504, 9.2, "Ici"},
        {4193.519, 8.222, 507.004, .357345, -.933972, 6.2, "Shakespeare and Company"},
        {3390.263, 6.64, -649.678, .376209, -.926535, 7.75, "Delamain"},
        {4040.280, 12.856, -1581.697, -.247493, .96889, 4.46, "Max Linder"},
        {4044.791, 12.743, -1580.545, -.247493, .96889, 4.51, "Nouveautes"},
        {3845.587, 10.838, -1594.953, .251868, -.967761, 11.4, "Varietes"},
    };
    for (const auto &f : venues) {
        const V towards(f.nx, 0., f.nz);
        const V side = glm::cross(towards, up);
        const V origin(f.x, f.y, f.z);
        for (double h : {.7, 1.63, 2.25}) {
            const V at = origin + up * h;
            const V along = .38 * f.width * side;
            sweep(at + 1.31 * towards - along, at + 1.31 * towards + along, false, f.name);
            for (double s : {-1., 0., 1.}) {
                V p = at + s * along;
                Surface contact;
                bool hit = city.intersects(p + 1.31 * towards, p - .12 * towards, V(.024), nullptr, &contact);
                double depth = glm::dot(contact.point - p, towards);
                check(hit && depth > .03 && depth < .94, f.name);
            }
        }
    }
    const auto &net = roadTraffic(true);
    for (unsigned id : {115, 239, 408, 418})
        check(net.headway(id) == 0, "Car loop in pedestrian street");
    check(net.headway(576) > 0, "Through traffic removed");
    bool mixed = false;
    for (const auto &site : net.junctions()) {
        bool open = false;
        site.signs([&](const auto &lane) {
            check(net.headway(lane.route) > 0, "Traffic sign on pedestrian loop");
            open |= lane.route == 576;
        });
        if (site.a.route == 239 && site.b.route == 576)
            mixed = site.closedA && !site.closedB && open;
    }
    check(mixed, "Missing signage on the through street");
    std::cout << "Sentier, 57 step samples, " << sweeps << " directional sweeps, " << errors << " errors\n";
    return errors ? 1 : 0;
}
