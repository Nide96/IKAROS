// Stand-alone Rivoli CPU profile. No OpenGL context or frame pacing.
#include <chrono>
#include "blackbox.hpp"
#include "paris_life.hpp"
using namespace ik;
int main() {
    const auto &cars = perthMap(true).metro.cars;
    ParisWorker wk;
    std::cout
        << "weather,samples,median_us,p95_us,p99_us,mean_pedestrian_triangles,mean_particles,mean_vehicles\n";
    for (int k = 0; k < 3; k++) {
        std::vector<double> cost;
        size_t walkers = 0, drops = 0, actors = 0;
        for (int i = -24; i < 720; ++i) {
            double t = (i + 24) / 60.;
            F eye = F(2843, 8.5, -879) + F(-.894, 0, -.448) * float(t * 5.);
            ParisMoment request{eye, F(-.894f, 0, -.448f), t, parisForecast(k, t), 2, false};
            using Clock = std::chrono::steady_clock;
            auto begin = Clock::now();
            wk.submit(request, cars);
            wk.wait();
            double us = std::chrono::duration<double, std::micro>(Clock::now() - begin).count();
            if (i < 0)
                continue;
            drops += wk.result.drops.size();
            walkers += wk.result.people.idx.size() / 3;
            for (auto &q : wk.result.groups)
                actors += q.size();
            cost.push_back(us);
        }
        std::sort(cost.begin(), cost.end());
        std::cout << k << "," << cost.size() << "," << cost[359] << "," << cost[683] << "," << cost[712]
                  << "," << walkers / 720 << "," << drops / 720 << "," << actors / 720 << "\n";
    }
}
