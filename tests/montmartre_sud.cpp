// CPU contacts on rue Montmartre, measured from the unmodified wall planes.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
int main() {
    const auto &map = perthMap(true);
    int errors = 0, sweeps = 0, fronts = 0;
    const V ext(hull, foot, hull);
    auto clear = [&](V a, V b) {
        for (int sense = 0; sense < 2; ++sense) {
            Surface hit;
            ++sweeps;
            if (map.intersects(a, b, ext, nullptr, &hit)) {
                std::cerr << "Obstruction at " << hit.point.x << ", " << hit.point.y << ", " << hit.point.z
                          << '\n';
                ++errors;
            }
            std::swap(a, b);
        }
    };
    // OSM 159099439 and 1317151311. Travel in both directions from the
    // corner to rue du Jour, above the current apron and between shops.
    constexpr V route[]{{4129.37, 7.22, -677.60}, {4124.66, 7.19, -678.84}, {4122.57, 7.19, -679.78},
                        {4120.66, 7.19, -680.96}, {4119.79, 7.19, -682.42}, {4118.35, 7.18, -685.47},
                        {4095.06, 7.04, -745.53}, {4082.59, 6.91, -778.46}};
    for (unsigned i = 1; i < std::size(route); ++i) {
        const V side = glm::normalize(glm::cross(route[i] - route[i - 1], up));
        for (double offset : {-.7, 0., .7})
            for (double h : {.65, 1.8, 3.}) {
                V shift = offset * side + h * up;
                clear(route[i - 1] + shift, route[i] + shift);
            }
    }
    struct Shop {
        double x, y, z, nx, nz;
        const char *name;
    };
    constexpr Shop shops[]{{4133.8, 7.084, -682.4, .09334071, .99563423, "Florida Turbigo"},
                           {4137.7, 7.14, -685.85, .97618706, .21693046, "Florida Montorgueil"},
                           {4128.7, 7.044, -686.65, -.99716412, .07525767, "Florida Montmartre"},
                           {4121.5953, 6.724, -698.0152, -.91915223, .39390250, "Jack Gomme"},
                           {4119.4279, 6.915, -703.0729, -.91915223, .39390250, "Deco Relief"},
                           {4117.2597, 6.955, -708.1323, -.91915223, .39390250, "Jacadi"},
                           {4112.1358, 7.004, -720.0882, -.91914683, .39391509, "Des Petits Hauts"},
                           {4095.6666, 7.145, -719.0633, .93969587, -.34201122, "Les Beaux Quartiers"},
                           {4093.8707, 7.156, -723.9978, .93969587, -.34201122, "Vogue Optique"},
                           {4107.4053, 6.992, -731.1255, -.91913132, .39395129, "Nat et Nin"},
                           {4103.4929, 6.941, -741.6671, -.94311733, .33246007, "Presto Fresco"},
                           {4095.8268, 6.917, -763.0369, -.94156493, .33683152, "Mokuba"}};
    for (const auto &shop : shops) {
        const V normal(shop.nx, 0., shop.nz), side = glm::cross(normal, up);
        const V wall(shop.x, shop.y, shop.z);
        for (double h : {1.23, 1.82}) {
            const V pos = wall + h * up;
            clear(pos + 1.23 * normal - 1.86 * side, pos + 1.23 * normal + 1.86 * side);
            for (double u : {-1.7, -.92, 0., .92, 1.7}) {
                Surface hit;
                V p = pos + u * side;
                bool blocked = map.intersects(p + 1.1 * normal, p - .05 * normal, V(.022), nullptr, &hit);
                double depth = glm::dot(hit.point - p, normal);
                ++fronts;
                if (!blocked || depth < .03 || depth > .447) {
                    std::cerr << shop.name << " at " << u << ", " << h << ", depth " << depth << '\n';
                    ++errors;
                }
            }
        }
    }
    // Florida's new awnings must stay high enough for a low pass and
    // still stop a climb. Check both new hoods above the terrace tables.
    for (int i = 0; i < 2; ++i) {
        const Shop &s = shops[i];
        const V n(s.nx, 0., s.nz);
        const V a(s.x, s.y, s.z);
        clear(a + 1.76 * n + 1.95 * up, a + .51 * n + 1.95 * up);
        const V p = a + .92 * n;
        Surface hit;
        if (!map.intersects(p + 2.01 * up, p + 3.26 * up, V(.02), nullptr, &hit) ||
            hit.point.y - s.y < 2.64 || hit.point.y - s.y > 2.85) {
            std::cerr << s.name << " canopy height " << hit.point.y - s.y << '\n';
            ++errors;
        }
    }
    std::cout << "Montmartre: " << sweeps << " sweeps, " << fronts << " facade contacts, " << errors
              << " errors\n";
    return errors ? 1 : 0;
}
