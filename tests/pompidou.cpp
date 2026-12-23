// Headless physics and geometry checks. No graphics API or timing.
#include "pompidou_course.hpp"
#include "paris_traffic.hpp"
#include <iostream>

using namespace ik;
using pompidou_course::Course;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static V local(double u, double v, double y, bool south = false) {
    const double a = south ? .495 : 20.24 * pi / 180.;
    return {(south ? 4475.40 : 4590.44) + u * cos(a) - v * sin(a), y,
            (south ? -211.40 : -372.54) + u * sin(a) + v * cos(a)};
}

static void fly(const Perth &map, std::ostream *trace) {
    Course course;
    auto f = course.launch();
    check(f.grounded && f.paris && f.departure == Course::site && f.liveTraffic, "Piazza launch");
    if (trace)
        *trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    int inside = 0, tube = 0, stacks = 0, east = 0, pool = 0;
    bool entry = false, exit = false, church = false, back = false;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        const auto u = course.advance(f);
        const auto p = course.local(f);
        check(f.mode == ACRO && f.liveTraffic && !f.crashed && !f.grounded && f.a.rpm > 0 &&
                  std::abs(f.flying - (i + 1) / 60.) < 1.e-6,
              "Invalid Acro state");
        if (trace) {
            freestyle::Sample{f, u, zone}.write(*trace, i);
            *trace << '\n';
        }
        // Verify travel through both openings with the canopy in place.
        if (p.z > -22.5 && p.z < -8.1 && p.y < 9.12 && std::abs(p.x + 5.54) < 3.15) {
            const auto floor = map.below(f.a.p, 6.);
            const auto lid = map.below(f.a.p + (16.62 - p.y) * up, 2.);
            check(floor.supports() && abs(floor.point.y - 5.65) < .04 && lid && lid.point.y > 15.5,
                  "Unverified Forum floor or ceiling");
            ++inside;
            entry |= p.x > -5.3;
        }
        exit |= entry && p.z < -23.9 && p.x < -6. && p.y < 9.;
        if (exit && p.z < -36 && p.z > -49 && p.x > -62 && p.x < 54 && p.y > 12.)
            ++tube;
        stacks += tube > 0 && p.y > 62. && p.x > 3 && p.x < 48 && p.z > 3;
        east += stacks > 0 && p.z > 38. && p.x > -59. && p.x < 61. && p.y < 49.;
        if (east && p.x > 114 && p.x < 155 && p.y < 17.5)
            pool += map.below(f.a.p, 13.).kind == Site::Pool;
        church |= pool > 0 && p.x > 158 && p.z < -34;
        back |= church && p.z < -53. && p.x < 51.;
    }
    std::cout << "FPV frames " << Course::frames << ", Forum " << inside << ", tube " << tube << ", roof "
              << stacks << ", east " << east << ", basin " << pool << std::endl;
    check(inside > 80 && exit && tube > 350 && stacks > 80 && east > 300 && pool > 60 && back,
          "Incomplete Beaubourg flight");
}

int main(int argc, char **argv) try {
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        check(bool(trace), "Cannot create flight trace");
    }
    const auto &map = perthMap(true);
    fly(map, trace.is_open() ? &trace : nullptr);
    if (trace.is_open())
        check(bool(trace.flush()), "Truncated reference trace");
    check(parisSites.size() >= 22 && horiz(parisSites[Course::site].probe - local(-70, -22, 0)) < .01,
          "Centre Pompidou must keep its launch index");
    int checks = 0;
    auto crossing = [&](V a, V b, bool hit, const char *why) {
        check(map.intersects(a, b) == hit && map.intersects(b, a) == hit, why);
        checks += 2;
    };
    for (double v : {-4.1, -7.12}) {
        crossing(local(-49, v, 7.77), local(-9, v, 7.77), false, "Blocked entrance");
        crossing(local(-26, v, 10.5), local(-20, v, 10.5), true, "Missing lintel glass");
        crossing(local(-16, v, 7.71), local(-5, v, 7.71), true, "Missing foyer wall");
    }
    for (double v : {-14., .3, 9.3})
        crossing(local(-25.5, v, 7.71), local(-19, v, 7.71), true, "Missing facade glass");
    // The four original 0.21 diagnostic lines still hit the structure.
    // They terminate inside the building, outside the two door openings.
    for (double h : {12., 17., 25., 30.})
        crossing({4520., h, -370.}, {4592., h, -350.}, true, "Missing side of the building");
    for (double v : {7.27, 20.10, 32.86, 45.74}) {
        crossing(local(16., v, 61.2), local(31., v, 61.2), true, "Missing cooling tower");
        crossing(local(16., v, 64.7), local(31., v, 64.7), false, "Obstruction above tower");
    }
    const auto pad = map.below(parisSites[Course::site].probe, 400.);
    const auto entrance = map.below(local(-31.8, -4.07, 8.52), 6.);
    check(pad.supports() && entrance.supports() && abs(pad.point.y - 7.69) < .03 &&
              abs(entrance.point.y - 5.65) < .04,
          "Piazza profile lost");
    check(map.below(local(10.2, -61.1, 13., true), 6.).kind == Site::Pool, "Basin missing");
    check(map.below(local(6.39, -61.1, 13., true), 6.).supports(), "Missing pavement beside basin");
    auto ridge = [&](double u, double v, double h, bool south = false) {
        auto s = map.below(local(u, v, 75., south), 72.);
        check(s && abs(s.point.y - h) < .34, "Roof outside survey tolerance");
    };
    ridge(-66, -88.4, 15.07);
    ridge(-14.65, 1.6554, 38.51, true);
    ridge(-1.27, -8.5, 38.7, true);
    ridge(33.52, 36.3, 59.61);
    const auto &roads = roadTraffic(true);
    int traffic = 0;
    for (int t = 0; t < 180; ++t)
        roads.visit(F(4547, 10, -350), t, 184.f, [&](const ParisTraffic::Pose &car, float) {
            ++traffic;
            auto off = V(car.position) - local(0, 0, 0);
            check(abs(glm::dot(off, local(1, 0, 0) - local(0, 0, 0)) + 53.5) > 22. ||
                      abs(glm::dot(off, local(0, 1, 0) - local(0, 0, 0))) > 57.,
                  "Vehicle in the Piazza");
            off = V(car.position) - local(0, 0, 0, true);
            check(abs(glm::dot(off, local(1, 0, 0, true) - local(0, 0, 0, true)) - 17.2) > 9.7 ||
                      abs(glm::dot(off, local(0, 1, 0, true) - local(0, 0, 0, true)) + 60.8) > 19.2,
                  "Vehicle in basin");
        });
    check(traffic > 0, "Surrounding traffic missing");
    std::cout << checks << " swept tests, " << traffic << " local traffic positions\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
