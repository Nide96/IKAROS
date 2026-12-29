#pragma once
#include "gpu/startup_memory.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace ik::gpu::facade_benchmark {
// Enabled only for a requested full-screen benchmark. Collect counters in
// memory on a separate thread. Never sum RSS, VRAM and GTT on shared memory.
class FlightMemory {
  public:
    enum Phase : unsigned { loading, overview, detail, capture, preparing, flight, complete, lap };
    using Clock = std::chrono::steady_clock;

  private:
    struct Row {
        long long ms;
        unsigned stage;
        std::array<long long, 5> kib;
    };
    static constexpr unsigned stride = 8;
    static constexpr const char *names[] = {"chargement", "ensemble", "detail", "capture", "preparation", "vol", "fin", "chrono"};
    Clock::time_point startTime;
    std::atomic<unsigned> stage{loading};
    std::vector<Row> rows;
    // Destroy the worker before any of the data it references.
    std::jthread worker;

    void sample() {
        const auto key = stage.load();
        const auto begin = Clock::now();
        const auto counters = startup_test::memoryNow();
        if (key != stage.load())
            return; // A sample crossing a view change belongs to neither view.
        const auto get = [&](const char *name, const char *legacy = nullptr) -> long long {
            auto pos = counters.find(name);
            if (pos == counters.end() && legacy)
                pos = counters.find(legacy); // Same resident value, not another pool.
            return pos == counters.end() ? -1 : pos->second;
        };
        rows.push_back({std::chrono::duration_cast<std::chrono::milliseconds>(begin - startTime).count(), key,
                        {get("VmRSS"), get("VmHWM"), get("RssAnon"), get("resident-vram", "memory-vram"),
                         get("resident-gtt", "memory-gtt")}});
    }

  public:
    void start(size_t capacity = 1200) {
        rows.reserve(capacity);
        startTime = Clock::now();
        worker = std::jthread([this](std::stop_token stop) {
            while (!stop.stop_requested()) {
                const auto next = Clock::now() + std::chrono::milliseconds(100);
                sample();
                std::this_thread::sleep_until(next);
            }
        });
    }
    void mark(unsigned wall, Phase phase) { stage.store(wall * stride + phase); }
    void finish(const std::string &path, unsigned last = 12) {
        worker.request_stop();
        worker.join();
        mark(last, complete);
        sample();
        std::ofstream out(path);
        out << "ms,wall,phase,rss_kib,hwm_kib,anon_kib,vram_kib,gtt_kib\n";
        for (const auto &row : rows) {
            out << row.ms << ',' << row.stage / stride << ',' << names[row.stage % stride];
            for (auto number : row.kib) {
                out << ',';
                if (number >= 0)
                    out << number;
            }
            out << '\n';
        }
        if (!out.flush())
            throw std::runtime_error("Écriture des mesures mémoire impossible");
    }
};
} // namespace ik::gpu::facade_benchmark
