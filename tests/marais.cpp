// The same controller flies the visible inspection and this CPU-only regression.
#include "marais_course.hpp"
#include <iostream>

using namespace ik;
using marais_course::Course;

int main(int argc, char **argv) try {
    static_assert(Course::frames == 240 * 60);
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
    if (!f.grounded || !f.paris || f.departure != 23 || !f.liveTraffic)
        throw std::runtime_error("Expected departure at République with traffic");
    // Ordered checkpoints ensure a high or lateral detour cannot silently bypass a site.
    constexpr V gates[]{{5296.2, 11.6, -654.5},  {5309.5, 11.6, -642.6},   {5377., 20.44, -457.},
                        {5289., 18., -310.},     {5324.7, 14., -267.4},    {5329.4, 11.1, -262.43},
                        {5351.44, 9.43, 19.15},  {5341.15, 11.65, 10.13},  {5301.17, 10.64, 5.19},
                        {5257., 11.7, -10.7},    {4986.43, 11.28, -75.99}, {5071.8, 10.9, -16.37},
                        {5197.38, 11.16, 84.23}, {5173., 11.7, 132.4},     {5209., 11.48, 220.52},
                        {5255., 13.65, 238.74},  {5410.46, 9.54, 315.94},  {5428.07, 9.7, 277.37},
                        {5458.34, 9.84, 233.25}, {5464.29, 10.44, 229.89}, {5500., 30., 207.}};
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
    if (gate != std::size(gates) || length < 2800 || length > 2840)
        throw std::runtime_error("Incomplete flight");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
