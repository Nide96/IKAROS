#include "gares_course.hpp"
#include <iostream>

using namespace ik;
int main(int argc, char **argv) try {
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    }
    gares_course::Course course;
    for (int k = 0; k < 5; ++k) {
        auto f = course.launch();
        const auto &s = course.line();
        const auto *zone = course.zone();
        int open = 0;
        for (int j = 0; j < course.leg; ++j) {
            const int i = course.frame;
            const auto u = course.advance(f);
            const auto p = course.m.local(f.a.p - course.m.origin);
            if (!f.paris || !f.liveTraffic || f.mode != ACRO || abs(f.flying - (i + 1) / 60.) > 1.e-6 ||
                abs(p.x + 2.35) > .4 || p.y < 2.65 || p.y > 5. || abs(p.z - (j + 1) * 5.45 / 60.) > .5)
                throw std::runtime_error(std::string(zone) + " • écart de trajectoire à " + std::to_string(j));
            open += s.motion(f.streetTime()).doors > .99;
            if (trace.is_open()) {
                freestyle::Sample{f, u, zone}.write(trace, i);
                trace << '\n';
            }
        }
        if (open < 450)
            throw std::runtime_error("Arrêt à quai manquant");
        std::cout << zone << " • " << course.leg << " images, portes ouvertes sur " << open << std::endl;
    }
    if (argc == 3 && !trace.flush())
        throw std::runtime_error("Écriture de la trace impossible");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
