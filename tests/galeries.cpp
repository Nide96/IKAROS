// FPV round trip with the production Acro controller, traffic and collision hull.
#include "galeries_course.hpp"
#include <iostream>

using namespace ik;
using galeries_course::Course;

int main(int argc, char **argv) try {
    static_assert(Course::frames == 96 * 60);
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        if (!trace)
            throw std::runtime_error("Cannot open trace");
        trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    }

    Course course;
    auto f = course.launch();
    if (!f.grounded || !f.paris || !f.liveTraffic || glm::distance(f.a.p, V(4306.37, 7.69, -866.935)) > .10)
        throw std::runtime_error("Wrong launch pad in rue Dussoubs");
    const auto &map = perthMap(true);
    // A gate at each end of each passage in both directions. Check the
    // observed track against the two bends, independently of controller keys.
    constexpr V cerf[]{{4311.37, 7.61, -865.31}, {4325.11, 7.54, -860.84}, {4424, 7.02, -833.51}};
    constexpr V bourg[]{{4435.6, 7.19, -825.73}, {4472.75, 7.66, -820.04}, {4483.55, 7.82, -815.66}};
    constexpr V gates[]{cerf[0], cerf[2], bourg[0], bourg[2], {4488., 7.87, -813.85},
                        bourg[2], bourg[0], cerf[2], cerf[0], {4306., 7.61, -867.05}};
    size_t gate = 0;
    int roofChecks[2][2]{};
    double length = 0., deviation = 0.;
    double lowest = 100., highest = 0.;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        const auto previous = f.a.p;
        const auto input = course.advance(f);
        const V p = f.a.p;
        const double delta = glm::distance(previous, p);
        if (!f.paris || !f.liveTraffic || f.mode != ACRO || f.crashed || f.grounded || f.inWater() ||
            !(f.a.rpm > 0 && delta < .15 && abs(f.flying - (i + 1) / 60.) < 1.e-6))
            throw std::runtime_error("Discontinuity in Acro flight");
        if (gate < std::size(gates) && horiz(p - gates[gate]) < .45)
            ++gate;
        length += delta;
        for (const V *axis : {cerf, bourg}) {
            if (p.x < axis[0].x || p.x > axis[2].x)
                continue;
            const auto leg = axis + (p.x > axis[1].x);
            const auto ref = leg[0] + (leg[1] - leg[0]) * ((p.x - leg[0].x) / (leg[1].x - leg[0].x));
            deviation = std::max(deviation, abs(ref.z - p.z));
            const auto floor = map.below(p, 3.);
            lowest = std::min(lowest, p.y - floor.point.y);
            highest = std::max(highest, p.y - floor.point.y);
            if (deviation > .25 || !floor.supports() || abs(floor.point.y - ref.y) > .25 ||
                lowest < 1.15 || highest > 2.55)
                throw std::runtime_error("Outside gallery at " + std::to_string(f.flying));
            // Exclude the solid porch roofs. Sample opposite sides of the
            // glass on each leg so the central ridge cannot hide a gap.
            const bool grand = axis == cerf;
            if (grand ? (4326 < p.x && p.x < 4399) : (4448 < p.x && p.x < 4472)) {
                const bool back = f.a.v.x < 0;
                const V ridge{p.x, grand ? 19.17 : 15.24, ref.z + (back ? -.55 : .55)};
                if (!map.intersects(ridge + .7 * up, ridge - 1.1 * up))
                    throw std::runtime_error("Missing glass roof at " + std::to_string(f.flying));
                ++roofChecks[grand][back];
            }
        }
        if (trace.is_open()) {
            freestyle::Sample{f, input, zone}.write(trace, i);
            trace << '\n';
        }
    }
    if (trace.is_open() && !trace.flush())
        throw std::runtime_error("Incomplete trace");
    std::cout << Course::frames << " Acro frames, " << length << " m, " << gate << "/" << std::size(gates)
              << " gates, max Z error " << deviation << " m, clearance " << lowest << " to " << highest << " m\n";
    for (int j = 0; j < 2; ++j) {
        std::cout << (j ? "Grand-Cerf" : "Bourg-l’Abbé") << " roof probes " << roofChecks[j][0]
                  << " eastbound, " << roofChecks[j][1] << " westbound\n";
        if (std::min(roofChecks[j][0], roofChecks[j][1]) < (j ? 900 : 285))
            throw std::runtime_error("Missing passage under one of the roofs");
    }
    if (gate != std::size(gates) || length < 386 || length > 390)
        throw std::runtime_error("Incomplete passage flight");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
