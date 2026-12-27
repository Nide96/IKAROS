#include "gpu/budget.hpp"
#include "gpu/profile_counters.hpp"
#include "gpu/startup_memory.hpp"
#include "gpu/frame_trace.hpp"
#include <sstream>
#include <stdexcept>
#include <limits>
using namespace ik::gpu;
int main() {
    auto check = [](bool ok) {
        if (!ok)
            throw std::runtime_error("Invalid adaptive rendering tier");
    };
    {
        std::istringstream input("drm-driver: amdgpu\ndrm-pdev: 0000:c0:00.0\n"
                                 "drm-client-id: 25\ndrm-engine-gfx: 9120000 ns\n");
        auto entry = profiles::Counter::read(input);
        check(entry && entry->gfx == 9120000);
        profiles::Counters a;
        a.clients["test"] = *entry;
        auto b = a;
        b.clients["test"].gfx += 1200;
        check(b.elapsed(a) == 1200 && !a.elapsed(b) && !a.elapsed(a));
        a.clients["second"] = a.clients["test"];
        b.clients["second"] = b.clients["test"];
        check(!b.elapsed(a));
    }
    {
        startup_test::Clients clients;
        startup_test::Counters totals;
        for (auto id : {"25", "25", "26"}) {
            std::istringstream input(std::string("drm-driver: amdgpu\ndrm-pdev: 0000:c0:00.0\n"
                                                 "drm-client-id: ") +
                                     id + "\ndrm-memory-vram: 200 KiB\ndrm-memory-gtt: 1 MiB\n"
                                          "drm-resident-vram: 80 KiB\ndrm-shared-gtt: 4096 bytes\n");
            startup_test::readClient(input, clients, totals);
        }
        std::istringstream malformed("drm-driver: amdgpu\ndrm-memory-vram: 512 KiB\n");
        startup_test::readClient(malformed, clients, totals);
        check(clients.size() == 2 && totals.size() == 4 && totals.at("memory-vram") == 400 &&
              totals.at("memory-gtt") == 2048 && totals.at("resident-vram") == 160 &&
              totals.at("shared-gtt") == 8);
    }
    // A trace must account for every interval in order, even a zero-length
    // pass. Missing markers must not silently wrap an unsigned difference.
    {
        std::ostringstream header, data;
        FrameTrace::header(header);
        FrameTrace row;
        for (unsigned i = 0; i < FrameTrace::Steps; ++i)
            row.points[i] = {1000 + 500 * i, 50 * i};
        row.write(data, "vol", 7);
        const auto csv = data.str(), names = header.str();
        check(csv.starts_with("vol,7,1000,") && csv.ends_with(",500,50\n"));
        check(std::count(csv.begin(), csv.end(), ',') == std::count(names.begin(), names.end(), ','));
        check(names.find("prefetch_ns,prefetch_thread_ns,submit_ns,submit_thread_ns,wait_ns,wait_thread_ns,"
                         "limit_ns,limit_thread_ns") != std::string::npos);
        row.points[FrameTrace::Acquire] = {};
        bool rejected = false;
        try {
            row.write(data, "fpv", 8);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected);
        row.begin();
        for (unsigned i = 1; i < FrameTrace::Limit; ++i)
            row.mark(FrameTrace::Step(i));
        row.end(768, true);
        row.write(data, "cinema", 0);
        check(row.shadow && row.rows == 768);
    }
    // A restart after warm-up or focus loss must retain the selected preset.
    for (auto mode : {Budget::LegacyMedium, Budget::Balanced, Budget::Extreme110,
                      Budget::Extreme125, Budget::Extreme150}) {
        auto budget = Budget::preset(mode);
        for (int i = 0; i < 80; ++i)
            budget.observe(25.);
        budget.resetHistory();
        check(budget.profile == mode && budget.changes == 0 && budget.cost == 0.f &&
              budget.resolution.stage == 0 && budget.level == (budget.cinematic() ? 2 : 1));
        check(budget.waitNs(0, 10'000'000) == (mode == Budget::LegacyMedium ? 6'666'667u : 0u));
    }
    Budget q;
    q.pitchSweep(true, -240.f);
    check(q.sweep == 0.f);
    q.pitchSweep(true, 390.f);
    check(q.sweep == .5f && q.rapidPitch);
    q.pitchSweep(true, 370.f);
    check(q.rapidPitch);
    q.pitchSweep(true, -720.f);
    check(q.sweep == 1.f);
    for (int i = 0; i < 6; ++i)
        q.pitchSweep(true, 0.f);
    check(q.sweep == 0.f && !q.rapidPitch);
    q.pitchSweep(true, 370.f);
    check(!q.rapidPitch);
    q.pitchSweep(true, 720.f);
    q.pitchSweep(false, 720.f);
    check(q.sweep == 0.f && !q.rapidPitch);
    check(q.level == 1 && q.changes == 0);
    for (int i = 0; i < 120; i++)
        q.observe(16.3);
    check(q.level == 1);
    q.observe(54.);
    for (int i = 0; i < 12; i++)
        q.observe(15.);
    check(q.level == 1);
    for (int i = 0; i < 180; i++)
        q.observe(10.);
    check(q.maximum == 2 && q.level == 2 && q.changes == 1);
    auto film = Budget::preset(Budget::Extreme150), smooth = Budget::preset(Budget::Balanced);
    auto film110 = Budget::preset(Budget::Extreme110), film125 = Budget::preset(Budget::Extreme125);
    check(Budget::Resolution::extent(1920, film110.scale(false)) == 2112 &&
          Budget::Resolution::extent(1200, film110.scale(true)) == 1320);
    check(Budget::Resolution::extent(1920, film125.scale(false)) == 2400 &&
          Budget::Resolution::extent(1200, film125.scale(true)) == 1500);
    for (int i = 0; i < 180; ++i) {
        film110.pitchSweep(true, 820.f);
        film110.observe(58.);
        film125.pitchSweep(true, 820.f);
        film125.observe(58.);
    }
    check(film110.cinematic() && film110.level == 2 && !film110.rapidPitch &&
          film110.scale(true) == 110 && film110.scale(false) == 110 && film110.changes == 0);
    check(film125.cinematic() && film125.level == 2 && !film125.rapidPitch &&
          film125.scale(true) == 125 && film125.scale(false) == 125 && film125.changes == 0);
    for (uint64_t elapsed : {1, 5'000'000, 16'000'000, 22'000'000, 41'000'000}) {
        check(film.waitNs(0, elapsed) == 0 && film125.waitNs(0, elapsed) == 0 &&
              film110.waitNs(0, elapsed) == 0 && smooth.waitNs(0, elapsed) == 0);
        check(Budget::preset(Budget::LegacyMedium).waitNs(0, elapsed) == Budget::delay(0, elapsed));
    }
    check(Budget::Resolution::extent(1920, film.scale(false)) == 2880 &&
          Budget::Resolution::extent(1200, film.scale(true)) == 1800);
    for (int i = 0; i < 80; ++i)
        film.observe(26.);
    check(film.resolution.stage == 0 && film.level == 2 && film.cost == 26.f && film.lastMs == 26.);
    for (int i = 0; i < 180; ++i) {
        film.pitchSweep(true, 820.f);
        film.observe(58.);
    }
    check(film.resolution.stage == 0 && film.level == 2 && !film.rapidPitch &&
          film.cost > 57.9f && film.scale(true) == 150 && film.scale(false) == 150);
    for (int i = 0; i < 240; ++i)
        film.observe(18.);
    check(film.resolution.stage == 0 && film.level == 2);
    for (int i = 0; i < 4; i++)
        q.observe(23.);
    check(q.level == 1);
    for (int i = 0; i < 4; i++)
        q.observe(23.);
    check(q.minimum == 0 && q.level == 0 && q.changes == 3);
    q.observe(std::numeric_limits<double>::quiet_NaN());
    q.observe(290.);
    check(q.cost < 24.f);
    for (int i = 0; i < 90; i++)
        q.observe(9.);
    check(q.level == 0);
    for (int i = 0; i < 90; i++)
        q.observe(9.);
    check(q.level == 1 && q.changes == 4);
    check(!Budget::delay(0, 21'000'000) && !Budget::delay(2, 1) &&
          Budget::delay(500, 500 + 10'000'000) == 6'666'667);

    check(Budget::Resolution::extent(1920) == 1728 && Budget::Resolution::extent(1200) == 1080);
    check(Budget::Resolution::extent(1365) == 1229 && Budget::Resolution::extent(1) == 1);
    check(Budget::Resolution::extent(1920, Budget::Resolution::rotation) == 1344 &&
          Budget::Resolution::extent(1200, Budget::Resolution::rotation) == 840);
    q = {};
    auto scale = [&](int scene, int mirror, int changes) {
        check(q.resolution.scenePercent() == scene && q.resolution.mirrorPercent() == mirror &&
              q.resolution.changes == changes);
    };
    auto frames = [&](int count, double ms) {
        for (int i = 0; i < count; ++i)
            q.observe(ms);
    };
    for (int i = 0; i < 80; ++i) {
        q.observe(74.);
        frames(4, 16.);
    }
    scale(100, 100, 0);
    frames(23, 18.);
    frames(20, std::numeric_limits<double>::quiet_NaN());
    frames(20, 251.);
    scale(100, 100, 0);
    frames(1, 18.);
    scale(100, 90, 1);
    frames(300, 16.3);
    scale(100, 90, 1);
    frames(11, 22.);
    scale(100, 90, 1);
    frames(1, 22.);
    scale(90, 90, 2);
    frames(500, 23.);
    frames(400, 14.);
    frames(149, 10.);
    scale(90, 90, 2);
    frames(10, 10.);
    scale(100, 90, 3);
    frames(160, 10.);
    scale(100, 100, 4);
    frames(300, 9.);
    scale(100, 100, 4);
    frames(30, 25.);
    scale(90, 90, 6);
    q = {};
    scale(100, 100, 0);
}
