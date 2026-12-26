// The same controller flies the visible inspection and this CPU-only regression.
#include "canal_course.hpp"
#include <iostream>

using namespace ik;
using canal_course::Course;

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
    if (!f.grounded || !f.paris || f.departure != 43 || !f.liveTraffic)
        throw std::runtime_error("Expected departure on the canal quay with traffic");
    // Ordered checkpoints ensure a high or lateral detour cannot silently bypass a site.
    constexpr V gates[]{
        {5446.0, 12.8, -1762.7}, {5440.37, 12.2, -1772.02}, {5428.24, 14.35, -1795.96},
        {5421.46, 15.43, -1809.34}, {5399.3, 15.4, -1855.3}, {5391.4, 16.8, -1899},
        {5403.6, 23, -1960}, {5463, 17.5, -2064}, {5515, 17.5, -2154},
        {5565, 25.5, -2240}, {5613, 26.5, -2324}, {5642, 24.3, -2375},
        {5679, 20.95, -2439}, {5709.254, 21.1, -2490.495}, {5716.7025, 21.1, -2503.515},
        {5724.151, 21.1, -2516.535}, {5749.9, 21.35, -2560}, {5828, 25.5, -2694},
        {5868, 28.5, -2752}, {5846, 23.8, -2716},
    };
    const auto &map = perthMap(true);
    auto checkSpan = [&](double level, double top, const char *name) {
        const auto p = f.a.p;
        const auto water = map.below(p, 4.);
        const V above{p.x, top + .4, p.z};
        const auto deck = map.below(above, .8);
        if (water.kind != Site::Pool || water.supports() || abs(water.point.y - level) > .022 ||
            !deck || !deck.supports() || abs(deck.point.y - top) > .14 || !map.intersects(p, above))
            throw std::runtime_error(std::string("Missing water or overhead deck at ") + name);
    };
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
        const int frame = i + 1;
        if (frame == 8 * 60)
            checkSpan(9.84, 15.07, "Arletty");
        if (frame == 20 * 60)
            checkSpan(12.72, 18.89, "Michèle-Morgan");
        if (frame == 83 * 60)
            checkSpan(18.42, 24.83, "Maria Pacôme");
        // Check the entire 30 m approach, crossing and exit in the skew tunnel.
        if (abs(frame - 83 * 60) <= 90) {
            constexpr V centre{5716.7025, 21.1, -2503.515}, axis{.49655532, 0., -.86800508};
            const double along = (frame - 83 * 60) / 6.;
            const auto water = map.below(f.a.p, 3.);
            if (glm::distance(f.a.p, centre + along * axis) > .35 ||
                water.kind != Site::Pool || water.supports() || abs(water.point.y - 18.42) > .015 ||
                (abs(along) < 9. && !map.intersects(f.a.p, f.a.p + 4.1 * up)))
                throw std::runtime_error("Outside the water passage under Maria Pacôme");
        }
        if (gate < std::size(gates) && glm::distance(f.a.p, gates[gate]) < 1.4)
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
    if (gate != std::size(gates) || length < 1190 || length > 1192)
        throw std::runtime_error("Incomplete flight");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
