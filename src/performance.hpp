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
    bool city60 = false, economyMirror = false;
    int window = 0, late60 = 0, quick60 = 0, cooldown = 0;
    void clearWindow() { window = late60 = quick60 = 0; }
    double low = 0;
    float ceiling = 1;
    std::deque<double> times;
    int count = 0, fast = 0, slow = 0;
    void reset() {
        times.clear();
        low = 0;
        count = fast = slow = 0;
        clearWindow();
        economyMirror = false;
        cooldown = 0;
    }
    void paceCity(double ms, float &scale, bool fullMirror) {
        // A single map cut, shader compile or compositor hiccup must not
        // resize the buffers. Require two poor half-second windows.
        late60 += ms > 18.;
        quick60 += ms < 14.5;
        if (++window < 30)
            return;
        slow = late60 >= 4 ? slow + 1 : 0;
        fast = late60 == 0 ? fast + 1 : 0;
        if (cooldown > 0)
            --cooldown;
        if (slow >= 2) {
            if (fullMirror && !economyMirror && scale >= 1.f)
                economyMirror = true;
            else
                scale = std::max(.5f, scale - (late60 >= 18 ? .075f : .05f));
            slow = fast = 0;
            cooldown = 10;
        } else if (!cooldown && fast >= (quick60 >= 27 ? 4 : 12)) {
            // With VSync even an inexpensive frame takes 16.67 ms. Probe
            // slowly in that case, restoring the main image before the river.
            if (scale < ceiling)
                scale = std::min(ceiling, scale + .025f);
            else
                economyMirror = false;
            fast = 0;
        }
        clearWindow();
    }
    void sample(double ms, bool flying, float &scale, bool perth = false, bool fullMirror = false) {
        if (!std::isfinite(ms) || ms <= 0)
            return;
        times.push_back(ms);
        if (times.size() > 240)
            times.pop_front();
        if (++count % 15 == 0)
            low = lowOne({times.begin(), times.end()});
        if (perth) {
            if (city60) {
                if (flying && riverAuto)
                    paceCity(ms, scale, fullMirror);
                else {
                    clearWindow();
                    fast = slow = 0;
                }
                return;
            }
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
