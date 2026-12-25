#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <string_view>
#if defined(__linux__)
#include <sched.h>
#include <sys/resource.h>
#include <time.h>
#endif

namespace ik::gpu {
// Host markers, never GPU timestamps. Each column covers the interval ending
// at its marker. No sampling thread, sensor queries or disk I/O in the loop.
struct FrameTrace {
    enum Step : unsigned {
        Start,
        Events,
        Route,
        Command,
        Acquire,
        Scene,
        Actors,
        Lights,
        Shadows,
        Weather,
        Reflection,
        SendReflection,
        Main,
        Resolve,
        Prefetch,
        Submit,
        Wait,
        Limit,
        Steps
    };
    static constexpr std::array<std::string_view, Steps> labels{
        "start",  "events",  "route",    "command", "acquire",    "scene",
        "actors", "lights",  "shadows",  "weather", "reflection", "submit_reflection",
        "main",   "resolve", "prefetch", "submit",  "wait",       "limit"};
    struct Stamp {
        uint64_t wall = 0, cpu = 0;
    };
    struct Counters {
        int core = -1;
        long voluntary = 0, involuntary = 0, faults = 0;
        static Counters now() {
#if defined(__linux__) && defined(RUSAGE_THREAD)
            rusage u{};
            if (getrusage(RUSAGE_THREAD, &u) == 0)
                return {sched_getcpu(), u.ru_nvcsw, u.ru_nivcsw, u.ru_majflt};
#endif
            return {};
        }
    };
    std::array<Stamp, Steps> points{};
    Counters before{}, after{};
    unsigned rows = 0;
    bool shadow = false;

    void mark(Step step) {
#if defined(__linux__)
        auto read = [](clockid_t clock) -> uint64_t {
            timespec t{};
            return clock_gettime(clock, &t) == 0 ? uint64_t(t.tv_sec) * 1'000'000'000 + t.tv_nsec : 0;
        };
        points[step] = {read(CLOCK_MONOTONIC), read(CLOCK_THREAD_CPUTIME_ID)};
#else
        auto tick = std::chrono::steady_clock::now().time_since_epoch();
        points[step] = {uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(tick).count()), 0};
#endif
    }

    void begin() {
        before = Counters::now();
        mark(Start);
    }
    void end(unsigned mirrorRows, bool nearUpdated) {
        mark(Limit);
        after = Counters::now();
        rows = mirrorRows;
        shadow = nearUpdated;
    }

    static void header(std::ostream &out) {
        out << "view,frame,monotonic_ns,core_start,core_end,voluntary,involuntary,major_faults,"
               "mirror_rows,near_updated";
        for (unsigned i = 1; i < Steps; ++i)
            out << ',' << labels[i] << "_ns," << labels[i] << "_thread_ns";
        out << '\n';
    }
    void write(std::ostream &out, std::string_view view, size_t frame) const {
        out << view << ',' << frame << ',' << points[0].wall << ',' << before.core << ',' << after.core << ','
            << (after.voluntary - before.voluntary) << ',' << (after.involuntary - before.involuntary) << ','
            << (after.faults - before.faults) << ',' << rows << ',' << int(shadow);
        for (unsigned i = 1; i < Steps; ++i) {
            const auto &a = points[i - 1], &b = points[i];
            if (!a.wall || b.wall < a.wall || b.cpu < a.cpu)
                throw std::runtime_error("Chronologie de trame incomplète");
            out << ',' << b.wall - a.wall << ',' << b.cpu - a.cpu;
        }
        out << '\n';
    }
};

inline void markFrame(FrameTrace *trace, FrameTrace::Step step) {
    if (trace)
        trace->mark(step);
}
} // namespace ik::gpu
