#pragma once
#include "world.hpp"
#include <deque>
namespace ik {
inline double lowOne(std::vector<double> times) {
    if (times.empty())
        return 0;
    size_t n = (times.size() + 99) / 100;
    std::partial_sort(times.begin(), times.begin() + n, times.end(), std::greater<double>());
    double sum = std::accumulate(times.begin(), times.begin() + n, 0.);
    return sum > 0 ? 1000. * n / sum : 0;
}
struct Pacing {
    bool detail = false, automatic = false, riverAuto = true;
    double low = 0;
    float ceiling = 1;
    std::deque<double> times;
    int count = 0, fast = 0, slow = 0;
    void reset() {
        times.clear();
        low = 0;
        count = fast = slow = 0;
    }
    void sample(double ms, bool flying, float &scale, bool perth = false) {
        if (!std::isfinite(ms) || ms <= 0)
            return;
        times.push_back(ms);
        if (times.size() > 240)
            times.pop_front();
        if (++count % 15 == 0)
            low = lowOne({times.begin(), times.end()});
        if (perth) {
            // Reserve ~5 ms of the 40 ms budget. Avoid reallocating on a single late frame.
            if (!riverAuto || !flying || count % 15 || times.size() < 15)
                return;
            auto last = times.end() - 15;
            int late = std::count_if(last, times.end(), [](double v) { return v > 35.; });
            int fastFrames = std::count_if(last, times.end(), [](double v) { return v < 26.; });
            fast = fastFrames >= 14 ? fast + 1 : 0;
            if (late >= 3) {
                scale = std::max(.5f, scale - (late >= 10 ? .10f : .05f));
                fast = 0;
            } else if (fast >= 6) {
                scale = std::min(ceiling, scale + .025f);
                fast = 0;
            }
            return;
        }
        if (!automatic || !flying || count % 45 || times.size() < 45)
            return;
        auto it = times.end() - 45;
        int late = std::count_if(it, times.end(), [](double v) { return v > 18.3; });
        slow = late >= 6 ? slow + 1 : 0;
        fast = late <= 1 ? fast + 1 : 0;
        if (slow >= 2 || fast >= 5) {
            scale = clamp(scale + (slow >= 2 ? -.05f : .025f), .5f, ceiling);
            fast = slow = 0;
        }
    }
};
} // namespace ik
