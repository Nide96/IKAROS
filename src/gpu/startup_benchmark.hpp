#pragma once
#include "gpu/device.hpp"
#include "gpu/endurance_flight.hpp"
#include "gpu/startup_memory.hpp"
#include <chrono>

namespace ik::gpu::startup_test {
using Clock = std::chrono::steady_clock;
using Moment = Clock::time_point;
inline auto ns(Moment a, Moment b) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(b - a).count();
}

// A new process for each observation. The parent isolates the Mesa directory
// and checks hits and misses at exit. Neither process warms up before frame 0.
template <class Game>
void measure(Game &g, const endurance::Route &route, bool warm, Moment start, Moment deviceReady,
             const std::string &stamp, StartupMemory &memory) {
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    if (!d.offscreen || d.window || d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || !draw.medium ||
        !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic || p.demo ||
        draw.budget.profile != Budget::Extreme110 || g.scenePrepared || g.maxFps)
        throw std::runtime_error("Paramètres de démarrage incorrects");
    long_flight::Runner replay(p, route);
    replay.advance(p, 0);
    constexpr int frames = 64;
    std::array<int64_t, frames> durations{};
    const auto scene = Clock::now();
    Moment ready{}, first{};
    unsigned atFirst = 0;
    for (int i = 0; i < frames; ++i) {
        const auto begin = i ? Clock::now() : scene;
        replay.advance(p, i * 8);
        if (!i) {
            g.prepareScene();
            ready = Clock::now();
        }
        // An offscreen frame waits for its own GPU fence, including the first.
        if (!g.frame(true, {}, true, SDL_GetTicksNS()))
            throw std::runtime_error("Première séquence interrompue");
        const auto end = Clock::now();
        durations[i] = ns(begin, end);
        if (!i) {
            first = end;
            atFirst = pipelineStats.calls;
            memory.firstFrame();
        }
        if (draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
            draw.activeShadowSide() != 3072 || draw.renderPercent() != 110 ||
            draw.reflectionPercent() != 110 || g.limiterNs || p.f.mode != ACRO || p.viewId() != 1 ||
            p.lighting != route.light || p.weather != route.weather || !p.traffic)
            throw std::runtime_error("Conditions du démarrage modifiées");
    }
    pipelineStats.enabled = false;
    memory.finish();
    const auto id = std::string("demarrage-") + route.name + (warm ? "-chaud-" : "-froid-") + stamp;
    const auto path = "runs/" + id;
    // The three comparison views are outside the timed interval. Avoid
    // seeding the cold cache with any special screenshot work.
    if (warm)
        for (int tick : {0, 480, 38 * 480}) {
            long_flight::Runner other(p, route);
            other.advance(p, tick);
            for (int i = 0; i < 9; ++i)
                if (!g.frame(true, {}, true))
                    throw std::runtime_error("Préparation du témoin interrompue");
            if (!g.frame(true, "captures/" + id + "-" + std::to_string(tick) + ".png", false))
                throw std::runtime_error("Capture du témoin interrompue");
        }
    d.verify(true);
    std::ofstream csv(path + ".csv"), report(path + ".txt");
    csv << "frame,tick,ns\n";
    for (int i = 0; i < frames; ++i)
        csv << i << ',' << i * 8 << ',' << durations[i] << '\n';
    report << "IKAROS = demarrage-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video
           << "\nPresent = offscreen\nFullscreen = 0\nViewport = 1920x1200"
              "\nInternal = 2112x1320\nMirror = 2112x1320\nShadow = 3072\nTAA = 1\nMSAA = 4\nTraffic = 1"
              "\nMode = ACRO\nPhysics Hz = 480\nRoute = "
           << route.name << "\nFrames = " << frames << "\nCache = " << (warm ? "chaud" : "froid")
           << "\nLight = " << route.light << "\nWeather = " << route.weather
           << "\nLocal light zones = " << draw.localZones() << "\nLocal light bytes = " << draw.localBytes()
           << "\nLimiter ns = " << g.limiterNs << "\nDevice ns = " << ns(start, deviceReady)
           << "\nScene ns = " << ns(deviceReady, scene) << "\nArea ns = " << ns(scene, ready)
           << "\nRender ns = " << ns(ready, first) << "\nFirst ns = " << ns(start, first)
           << "\nPipelines = " << pipelineStats.calls << "\nPipelines at first = " << atFirst
           << "\nPipelines ns = " << pipelineStats.ns << '\n';
    memory.write(report);
    csv.close();
    report.close();
    if (!csv || !report)
        throw std::runtime_error("Rapport de démarrage incomplet");
    std::cout << "Rapport • " << path << ".txt" << std::endl;
}
} // namespace ik::gpu::startup_test
