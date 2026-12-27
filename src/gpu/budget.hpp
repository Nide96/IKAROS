#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ik::gpu {
// Only visual details follow this budget. Input, weather time, motion
// and collisions keep their own clocks and never depend on the selected tier.
struct Budget {
    static constexpr uint64_t period = 16'666'667;
    static constexpr double target = 1000. / 60., floor = 1000. / 48.;
    // Only legacy --medium has a built-in cap. A user-selected limit is
    // applied after the interactive frame, outside this quality budget.
    enum Profile { Balanced, LegacyMedium, Extreme110 = 110, Extreme125 = 125, Extreme150 = 150 };
    Profile profile = Balanced;
    static Budget preset(Profile mode) {
        Budget q;
        q.profile = mode;
        if (q.cinematic()) {
            q.minimum = q.maximum = q.level = 2;
            q.load = 1.;
        }
        return q;
    }
    // Clear the adaptation counters between benchmark sequences without
    // discarding the selected cap or the fixed cinematic resolution.
    void resetHistory() { *this = preset(profile); }
    constexpr bool cinematic() const {
        return profile == Extreme110 || profile == Extreme125 || profile == Extreme150;
    }
    constexpr uint64_t waitNs(uint64_t begin, uint64_t end) const {
        return profile == LegacyMedium ? delay(begin, end) : 0;
    }
    int level = 1, minimum = 1, maximum = 1, changes = 0;
    float cost = 0;
    unsigned slow = 0, fast = 0, settle = 0;
    double load = 0, lastMs = 0;
    float sweep = 0.f;
    bool rapidPitch = false;

    // At 60 Hz a 540 deg/s pitch moves the view by nine degrees per
    // frame. Anticipate the returning skyline before the cost EMA reacts.
    // Restore distant detail over a few frames as the pilot levels out.
    void pitchSweep(bool enabled, float degPerSecond) {
        if (!enabled || cinematic()) {
            sweep = 0.f;
            rapidPitch = false;
            return;
        }
        float rate = std::clamp((std::abs(degPerSecond) - 240.f) / 300.f, 0.f, 1.f);
        sweep = std::max(sweep - .20f, rate * rate * (3.f - 2.f * rate));
        // Hysteresis keeps TAA from alternating buffers near the threshold.
        rapidPitch = sweep >= (rapidPitch ? .20f : .50f);
    }

    // Sustained load reduces the reflection first. A transient pitch
    // override leaves the normal pressure counters and stage intact.
    struct Resolution {
        static constexpr int reduced = 90, rotation = 70;
        int stage = 0, changes = 0;
        unsigned pressure = 0, headroom = 0;

        int scenePercent() const { return stage == 2 ? reduced : 100; }
        int mirrorPercent() const { return stage ? reduced : 100; }
        static uint32_t extent(uint32_t size, int percent = reduced) {
            return std::max(1u, uint32_t((uint64_t(size) * percent + 50) / 100));
        }

        void observe(double ms, float cost) {
            // Around 0.4 s above budget per step, 0.25 s below 48 FPS.
            if (stage < 2 && ms > 17.1)
                pressure += ms > floor ? 2 : 1;
            else
                pressure = pressure > 1 ? pressure - 2 : 0;
            // Going from 90 to 100% can add 23% more pixels. Require
            // sustained headroom, allowing an occasional streaming stall.
            if (stage && cost < (stage == 2 ? 13.3f : 14.5f) && ms < target)
                ++headroom;
            else
                headroom = headroom > 3 ? headroom - 4 : 0;
            if (pressure >= 24 || headroom >= 150) {
                stage += pressure >= 24 ? 1 : -1;
                ++changes;
                pressure = headroom = 0;
            }
        }
    } resolution;

    int scale(bool mirror) const {
        if (cinematic())
            return static_cast<int>(profile);
        return rapidPitch ? Resolution::rotation
               : mirror   ? resolution.mirrorPercent()
                          : resolution.scenePercent();
    }

    // CPU + submission + fence completion. Never feed deliberate sleep,
    // a screenshot, or the time spent waiting for a presentable image here.
    void observe(double ms) {
        lastMs = ms;
        if (!std::isfinite(ms) || ms <= 0. || ms > 250.)
            return;
        cost = float(cost > 0 ? cost * .90 + ms * .10 : ms);
        // Extreme records the full time, but never changes resolution,
        // actor detail or reflections in response to load.
        if (!cinematic())
            adapt(ms, cost);
    }
    void adapt(double ms, float normalized) {
        resolution.observe(ms, normalized);
        load += .05 * (level - 1. - load);
        if (settle) {
            --settle;
            if (ms < floor)
                return;
        }
        // A single streaming hitch should not change an entire district.
        slow = ms > floor ? slow + 3 : ms > 17.1 ? slow + 1 : slow ? slow - 1 : 0;
        fast = normalized < 13.6f && ms < target ? fast + 1 : 0;
        int next = level;
        if (slow >= 12)
            next = std::max(0, level - 1);
        else if (fast >= 90)
            next = std::min(2, level + 1);
        if (next != level) {
            ++changes;
            minimum = std::min(minimum, next);
            maximum = std::max(maximum, next);
            level = next;
            slow = fast = 0;
            settle = 30;
        }
    }

    static constexpr uint64_t delay(uint64_t begin, uint64_t end) {
        if (end < begin || end - begin >= period)
            return 0;
        return period - (end - begin);
    }
};
} // namespace ik::gpu
