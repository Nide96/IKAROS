// The same controller flies the visible inspection and this CPU-only regression.
#include "chatelet_course.hpp"
#include <iostream>

using namespace ik;
using chatelet_course::Course;

int main(int argc, char **argv) try {
    static_assert(Course::frames == 120 * 60);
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
    if (!f.grounded || !f.paris || f.departure != 20 || !f.liveTraffic)
        throw std::runtime_error("Expected departure in the garden with traffic");
    // Ordered checkpoints ensure a high or lateral detour cannot silently bypass a site.
    constexpr V gates[]{{4168, 12.8, -532}, {4245, 12.3, -503},      {4260, 15, -391}, {4215, 12, -348},
                        {4153, 11, -357},   {4149.54, 7.9, -370.22}, {4154, 11, -354}, {4193, 12, -259},
                        {4221, 13, -178},   {4189, 16, -47},         {4233, 16, -30},  {4208, 20, -27},
                        {4181, 27, 31}};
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
    if (gate != std::size(gates) || length < 1170 || length > 1230)
        throw std::runtime_error("Incomplete flight");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
