// CPU only. Drive the same FPV lens and physics with two different frame
// clocks, including a slow frame in each inversion.
#include "gpu/endurance_flight.hpp"
#include "gpu/benchmark_surface.hpp"
#include <iostream>
using namespace ik;
using namespace ik::gpu;
int main() try {
    // Simulate a delayed configure after the first fullscreen buffer. Both
    // independent dimensions and the fullscreen bit have to stay valid.
    BenchmarkSurface size;
    if (size.ready(0, true, 1920, 1200, 1920, 1200) || size.ready(20, true, 950, 1157, 1920, 1200) ||
        size.ready(140, true, 1920, 1200, 950, 1157) || size.ready(160, true, 1920, 1200, 1920, 1200) ||
        size.ready(280, false, 1920, 1200, 1920, 1200) || size.ready(300, true, 1920, 1200, 1920, 1200) ||
        size.ready(316, true, 1920, 1200, 1920, 1200) || size.ready(419, true, 1920, 1200, 1920, 1200) ||
        !size.ready(420, true, 1920, 1200, 1920, 1200) || size.ready(440, true, 950, 1157, 950, 1157))
        throw std::runtime_error("Taille de la fenêtre instable");
    int count = 0;
    for (const auto &route : endurance::routes) {
        auto make = [&] {
            return Pilot(route.paris(), route.pad, false, route.site == endurance::RivoliStreet, true,
                         route.site == endurance::Chalet, true);
        };
        auto p = make(), q = make();
        long_flight::Runner a(p, route), b(q, route);
        double archClearance = 12.;
        for (int n = 1; a.tick < endurance::ticks; ++n) {
            const int end = std::min(endurance::ticks, n * 480);
            while (a.tick < end) {
                a.advance(p, a.tick + 8);
                // The returning climb must cross above the crown, between the
                // two low passes. Sampling the deck alone would miss the arch.
                if (route.site == endurance::Quay && a.tick >= 79 * 480 && a.tick <= 81 * 480) {
                    const auto pos = p.f.a.p;
                    if (const auto hit = perthMap().below(pos, 12.))
                        archClearance = std::min(archClearance, pos.y - hit.point.y);
                }
            }
            while (b.tick < end) {
                const int next = b.tick + (b.tick % 23 == 0 ? 37 : 5 + b.tick % 9);
                b.advance(q, std::min(next, end));
            }
            if (p.f.a.p != q.f.a.p || p.f.a.q != q.f.a.q || p.eye != q.eye || p.dir != q.dir ||
                p.f.mode != ACRO || p.f.flying != q.f.flying || p.viewId() != 1 || !p.f.env.breeze ||
                !p.f.continuousTraffic || p.weather != route.weather || p.lighting != route.light ||
                glm::distance(a.controller.local(p.f), a.controller.sample(n).pos()) > 7.)
                throw std::runtime_error("Divergence entre les deux cadences");
        }
        if (route.site == endurance::Quay && !(archClearance > 1.2 && archClearance < 4.))
            throw std::runtime_error("Marge au-dessus de l’arche d’Elizabeth Quay");
        if (a.metres < 800. || abs(a.metres - b.metres) > 1. || a.inverted[0] < 30 || a.inverted[1] < 30)
            throw std::runtime_error("Vol ou figure incomplet");
        std::cout << route.name << " : " << a.metres << " m, " << a.tick << " ticks\n";
        static std::array<bool, cityTrials.size()> checked{};
        for (int id : long_flight::trialsFor(route.site)) {
            if (checked.at(id) || cityTrials[id].map != int(!route.paris()))
                throw std::runtime_error("Mauvaise affectation du défi");
            checked[id] = true;
            int state = 0;
            long_flight::race(p, id, [&](int index) {
                if (index != state++ || !p.hud || p.viewId() != 1 || p.race.userFlight() ||
                    p.f.mode != SPORT || (index == 1 && !p.ghostPose()))
                    throw std::runtime_error("État du défi invalide");
            });
            if (state != 3)
                return 1;
            ++count;
        }
    }
    return count != int(cityTrials.size());
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
