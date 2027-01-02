#pragma once
#include "incident.hpp"
#include "review_controls.hpp"
#include <vector>

namespace ik::gpu {
// A presentation-only timeline. The judge, Blackbox, records and player
// profile continue to see the terminal Flight, including during a rewind.
struct FailureReplay {
    static constexpr double window = 5.;
    static constexpr int stride = 8; // 480 Hz physics -> 60 recorded poses/s
    static constexpr size_t capacity = size_t(window / (stride * step) + .5) + 2;
    Flight shown;
    Incident info;
    Sticks controls;
    F2 look{};

    bool pending() const { return state == Pending; }
    bool playing() const { return state == Playing; }
    bool held() const { return playing() && stopped; }
    bool control(SDL_Keycode key) {
        if (!playing() || !review_controls::move(key, cursor, 0., duration(), stopped))
            return false;
        // A rewind may cross the ring boundary or a gate. Search in time order.
        index = 0;
        seek();
        return true;
    }
    bool available() const { return state != Recording; }
    double position() const { return std::clamp(cursor, 0., duration()); }
    double duration() const { return available() ? at(frames.size() - 1).time - start : 0.; }

    // Integrate the captured polyline, including the partial span after a seek.
    // The flown distance is neither obstacle clearance nor a braking prediction.
    double metresLeft() const {
        if (!playing())
            return 0.;
        V previous = shown.a.p;
        double metres = 0.;
        for (size_t i = index + 1; i < frames.size(); ++i) {
            const V &p = at(i).pose.p;
            metres += glm::distance(previous, p);
            previous = p;
        }
        return metres;
    }

    // Sample velocity on a uniform time base even when contact fell between ticks.
    static constexpr int bins = 96;
    std::array<float, bins + 1> speeds{};
    float speedScale = 1.f;

    void reset() {
        frames.clear();
        first = index = 0;
        phase = 0;
        info = {};
        cursor = start = 0.;
        state = Recording;
    }

    // Before the first simulation step of a batch. Do not spend most of
    // a short take-off replay watching the drone sit on the launch pad.
    void seed(const Flight &f, const Sticks &input, F2 head) {
        if (f.grounded && !f.started && input.gas > .075)
            reset();
        if (frames.empty())
            append(f, input, head);
    }

    // Always retain the contact tick, even between two normal samples.
    void record(const Flight &f, const Sticks &input, F2 head, const V &before, double delay) {
        const bool failed = f.crashed || f.drillMiss;
        phase = (phase + 1) % stride;
        if (!phase || failed)
            append(f, input, head);
        if (!failed || frames.size() < 2 || f.t <= at(0).time)
            return;
        start = std::max(at(0).time, f.t - window);
        info = Incident(f, &before);
        shown = f;
        shown.crashed = shown.drillMiss = shown.done = false;
        shown.waterRpm = shown.impactRpm = -1.;
        shown.impactNormal = shown.impactVelocity = V(0);
        shown.cause.clear();
        size_t j = 0;
        speedScale = 1.f;
        for (int k = 0; k <= bins; ++k) {
            const double t = std::lerp(start, at(frames.size() - 1).time, double(k) / bins);
            while (j + 2 < frames.size() && at(j + 1).time < t)
                ++j;
            const auto &a = at(j), &b = at(j + 1);
            const double u = b.time > a.time ? sat((t - a.time) / (b.time - a.time)) : 0.;
            speeds[k] = float(glm::length(glm::mix(a.pose.v, b.pose.v, u)) * 3.6);
            speedScale = std::max(speedScale, speeds[k]);
        }
        state = Pending;
        cursor = -delay;
    }

    void toggle() {
        if (state == Ready)
            play();
        else if (available())
            state = Ready;
    }

    void advance(double dt) {
        if (pending()) {
            cursor += dt;
            if (cursor >= 0.)
                play();
        } else if (playing() && !stopped) {
            cursor += dt;
            // Keep the exact contact frame readable at low frame rates too.
            if (cursor >= duration() + .35)
                state = Ready;
            else
                seek();
        }
    }

  private:
    struct Frame {
        Pose pose;
        V w, wind;
        Sticks input;
        F2 head;
        TrialClock rush;
        std::array<double, 4> rpm;
        double time, flying, offset;
        int passed, weather, light;
        Mode mode;
        bool grounded;
    };
    enum { Recording, Pending, Playing, Ready } state = Recording;
    std::vector<Frame> frames;
    size_t first = 0, index = 0;
    int phase = 0;
    double start = 0., cursor = 0.;
    bool stopped = false;
    const Frame &at(size_t i) const { return frames[(first + i) % capacity]; }

    void append(const Flight &f, const Sticks &input, F2 head) {
        Frame frame{f.a, f.w, f.wind, input, head, f.rush, f.rpm, f.t, f.flying, f.streetOffset,
                    f.passed, f.actorWeather, f.actorLight, f.mode, f.grounded};
        if (frames.size() < capacity) {
            if (frames.empty())
                frames.reserve(capacity);
            frames.push_back(frame);
        } else {
            frames[first] = frame;
            first = (first + 1) % capacity;
        }
    }
    void play() {
        index = 0;
        stopped = false;
        cursor = 0.;
        state = Playing;
        seek();
    }
    void seek() {
        const size_t last = frames.size() - 1;
        const double t = cursor >= duration() ? at(last).time : start + cursor;
        while (index < last && at(index + 1).time <= t)
            ++index;
        const auto &a = at(index), &b = at(std::min(last, index + 1));
        const double s = b.time > a.time ? sat((t - a.time) / (b.time - a.time)) : 0.;
        shown.a = {glm::mix(a.pose.p, b.pose.p, s), glm::mix(a.pose.v, b.pose.v, s),
                   glm::slerp(a.pose.q, b.pose.q, s), std::lerp(a.pose.rpm, b.pose.rpm, s)};
        shown.t = t;
        shown.flying = std::lerp(a.flying, b.flying, s);
        shown.streetOffset = std::lerp(a.offset, b.offset, s);
        shown.w = glm::mix(a.w, b.w, s);
        shown.wind = a.wind;
        shown.rpm = a.rpm;
        shown.mode = a.mode;
        shown.rush = a.rush;
        shown.passed = a.passed;
        shown.actorWeather = a.weather;
        shown.actorLight = a.light;
        shown.grounded = a.grounded;
        controls = a.input;
        look = glm::mix(a.head, b.head, float(s));
    }
};
} // namespace ik::gpu
