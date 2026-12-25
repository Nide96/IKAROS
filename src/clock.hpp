#pragma once
#include "school.hpp"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
namespace ik {
// Le fil de simulation possède sa copie du vol. Le rendu récupère les
// relevés intermédiaires même lorsque le pilote graphique le bloque.
struct Checkpoint {
    Flight f;
    Training lesson;
    Sticks u;
};
struct PhysicsClock {
    using Clock = std::chrono::steady_clock;
    std::mutex guard;
    std::condition_variable cv;
    bool enabled = false, active = false, loaded = false, quit = false, changed = false;
    uint64_t epoch = 0;
    int divider = 0;
    Checkpoint state;
    bool demo = false;
    std::deque<Checkpoint> updates;
    std::thread worker;
    ~PhysicsClock() {
        {
            std::lock_guard lock(guard);
            quit = true;
        }
        cv.notify_one();
        if (worker.joinable())
            worker.join();
    }
    void start() {
        if (enabled)
            return;
        worker = std::thread([this] { loop(); });
        enabled = true;
    }
    void stop() {
        std::lock_guard lock(guard);
        active = loaded = changed = false;
        ++epoch;
        updates.clear();
        cv.notify_one();
    }
    void send(const Flight &f, const Training &course, Sticks u, bool tutor, bool play) {
        std::lock_guard lock(guard);
        if (!play) {
            if (active) {
                active = false;
                ++epoch;
                cv.notify_one();
            }
            return;
        }
        if (!loaded) {
            state = {f, course, u};
            loaded = true;
            divider = 0;
        }
        if (state.f.done || state.f.crashed || state.f.drillMiss)
            return;
        if (f.mode != state.f.mode)
            state.f.select(f.mode);
        state.f.env = f.env;
        state.f.acro = f.acro;
        state.f.actorWeather = f.actorWeather;
        state.f.actorLight = f.actorLight;
        state.u = u;
        demo = tutor;
        if (!active) {
            active = true;
            ++epoch;
            cv.notify_one();
        }
    }
    bool take(Flight &f, Training &lesson, Sticks &u, std::deque<Checkpoint> &out) {
        std::lock_guard lock(guard);
        if (!changed)
            return false;
        changed = false;
        f = state.f;
        lesson = state.lesson;
        u = state.u;
        out.swap(updates);
        return true;
    }
    void loop() {
        std::unique_lock lock(guard);
        while (true) {
            cv.wait(lock, [&] { return active || quit; });
            if (quit)
                return;
            auto origin = Clock::now();
            uint64_t current = epoch, index = 0;
            while (active && current == epoch && !quit) {
                auto deadline = origin + std::chrono::nanoseconds((++index) * 1000000000ull / 480);
                if (cv.wait_until(lock, deadline, [&] { return !active || current != epoch || quit; }))
                    break;
                auto now = Clock::now();
                if (now - deadline > std::chrono::milliseconds(200)) {
                    origin = now;
                    index = 0;
                }
                auto &f = state.f;
                if (demo)
                    state.u = f.tutor();
                bool wasGrounded = f.grounded;
                f.tick(state.u);
                state.lesson.update(f, state.u);
                changed = true;
                if (f.started && !(wasGrounded && f.grounded) &&
                    ((divider++ % 16) == 0 || f.grounded || f.done || f.crashed || f.drillMiss ||
                     f.gateSample())) {
                    updates.push_back(state);
                    if (updates.size() > 36000)
                        updates.pop_front();
                }
                if (f.done || f.crashed || f.drillMiss)
                    active = false;
            }
        }
    }
};
} // namespace ik
