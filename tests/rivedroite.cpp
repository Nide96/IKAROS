// The same controller flies the visible inspection and this CPU-only regression.
#include "rivedroite_course.hpp"
#include <iostream>

using namespace ik;
using rivedroite_course::Course;

int main(int argc, char **argv) try {
    static_assert(Course::frames == 326 * 60);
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
    if (!f.grounded || !f.paris || f.departure != 10 || !f.liveTraffic)
        throw std::runtime_error("Expected departure at Pont Neuf with traffic");
    // Ordered checkpoints ensure a high or lateral detour cannot silently bypass a site.
    constexpr V gates[]{{4062.3, 10.1, -75.4},   {4903.8, 14.49, 160.7},   {4934.71, 14.57, 174.14},
                        {5024.2, 13.54, 192.63}, {4908., 17., 261.92},     {5079., 9.9, 423.5},
                        {5066., 10.1, 417.8},    {5178.59, 11.86, 414.77}, {5195.98, 9.91, 411.95},
                        {5241., 9.19, 439.},     {5282.2, 10., 363.25},    {5264.06, 10.4, 355.08},
                        {5486.83, 10.03, 99.02}, {5544.69, 11.34, 114.9},  {5634., 10.09, 137.13},
                        {5377.6, 10.05, 803.9},  {5327.46, 10.05, 845.27}, {5285.8, 9.1, 879.64}};
    size_t gate = 0;
    double length = 0.;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        const auto previous = f.a.p;
        const auto input = course.advance(f);
        const double delta = glm::distance(previous, f.a.p);
        if (!f.paris || !f.liveTraffic || f.mode != ACRO || f.crashed || f.grounded || f.inWater() ||
            !(f.a.rpm > 0 && delta < .55 && abs(f.flying - (i + 1) / 60.) < 1.e-6))
            throw std::runtime_error("Discontinuity in Acro flight");
        if (gate < std::size(gates) && glm::distance(f.a.p, gates[gate]) < 3.5)
            ++gate;
        length += delta;
        if (trace.is_open()) {
            freestyle::Sample{f, input, zone}.write(trace, i);
            trace << '\n';
        }
    }
    if (trace.is_open() && !trace.flush())
        throw std::runtime_error("Incomplete trace");
    std::cout << Course::frames << " Acro frames, " << length << " m, " << gate << "/" << std::size(gates)
              << " checkpoints\n";
    if (gate != std::size(gates) || length < 4100 || length > 4320)
        throw std::runtime_error("Incomplete flight");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
