#pragma once
#include "gpu/flight_recording.hpp"
#include "gpu/pilot.hpp"
#include "trial_reference.hpp"
#include <fstream>
#include <iomanip>

// Capture the same physical flight as the Seine timing pass at every stick
// sample (8 x 480 Hz ticks). No captures, encoder or audio in the timed pass.
namespace ik::gpu {
template <class Game> void filmCathedrale(Game &g, const std::string &stamp, std::string_view version) {
    auto &d = g.d;
    auto &draw = g.draw;
    auto &p = g.pilot;
    if (d.offscreen || !d.window || !p.f.paris || !p.traffic || p.demo || !draw.medium || !draw.taa ||
        draw.samples != SDL_GPU_SAMPLECOUNT_4 || draw.budget.profile != Budget::Extreme110 ||
        d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos ||
        (d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM && d.color != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM))
        throw std::runtime_error("Le film nécessite la Radeon 780M en plein écran Extrême 110 %");
    d.verify(true);
    const auto it = std::find_if(cityTrials.begin(), cityTrials.end(), [](const auto &t) {
        return std::string_view(t.key) == "cathedrale-sport-v1";
    });
    if (it == cityTrials.end() || it->markCount() != 12)
        throw std::runtime_error("Parcours de Notre-Dame introuvable");
    const auto name = "cathedrale-sport-" + stamp, base = "runs/" + name;
    for (const auto &ext : {".txt", "-vol.csv", ".f32"})
        if (std::filesystem::exists(base + ext))
            throw std::runtime_error("Nom du film déjà utilisé");
    SDL_HideCursor();
    p.weather = 0;
    p.lighting = 1;
    p.startTrial(int(it - cityTrials.begin()), 0, false);
    int interior = 0;
    auto show = [&](FlightCapture *capture) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Tournage interrompu");
        const auto flags = SDL_GetWindowFlags(d.window);
        const auto before = draw.galleryDraws();
        if (!(flags & SDL_WINDOW_FULLSCREEN) ||
            flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED) ||
            // A nonzero start requests the per-frame GPU fence and readback
            // used by all full-screen movie paths, including held frames.
            !g.frame(true, {}, true, capture ? SDL_GetTicksNS() : 0, nullptr, capture) ||
            draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
            draw.activeShadowSide() != 3072 || draw.renderPercent() != 110 || draw.reflectionPercent() != 110)
            throw std::runtime_error("Présentation ou profil du film interrompu");
        if (capture && tuileries::locate(V(p.eye))) {
            if (draw.galleryUploads() != 1 || draw.galleryDraws() != before + 1)
                throw std::runtime_error("Fresques absentes du film");
            ++interior;
        }
    };
    for (int i = 0; i < 48; ++i)
        show(nullptr);
    FlightMovie movie(name);
    FlightCapture capture(d.dev, d.color, movie);
    movie.start(d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);
    Sound mixer;
    mixer.track.music = Music::Off;
    mixer.track.compare = true;
    mixer.track.scene = Listening::Pilot;
    mixer.track.airborne = true;
    mixer.track.lastMode = SPORT;
    std::ofstream pcm(base + ".f32", std::ios::binary), trace(base + "-vol.csv");
    trace << "frame,x,y,z,gate,tunnel,reverb,elapsed\n" << std::fixed << std::setprecision(9);
    constexpr int hz = 60, head = hz, tail = 3 * hz;
    int frames = 0;
    auto take = [&](bool flying, double gain) {
        show(&capture);
        if (capture.submitted != unsigned(frames + 1))
            throw std::runtime_error("Image manquante dans le flux vidéo");
        mixer.track.prepare(p.f, Listening::Pilot, F2(0), 0, 0, true);
        std::array<float, 2 * 48000 / hz> samples;
        mixer.synth(samples.data(), 48000 / hz, p.f, flying, true, gain, 0.f);
        pcm.write(reinterpret_cast<const char *>(samples.data()), sizeof samples);
        const auto &a = p.f.a;
        trace << frames++ << ',' << a.p.x << ',' << a.p.y << ',' << a.p.z << ',' << p.f.rush.nextMark() << ','
              << mixer.track.field.echo.tunnel << ',' << mixer.track.field.echo.target << ','
              << p.f.rush.elapsed(p.f.flying) << '\n';
        if (!trace || !pcm)
            throw std::runtime_error("Écriture du vol interrompue");
    };
    for (int i = 0; i < head; ++i)
        take(false, .73 * double(i) / head);
    while (frames < 210 * hz && !p.trialFinished()) {
        const auto gate = p.f.rush.nextMark();
        p.advanceTrial(referenceCircuit(p.f, .94), 8);
        if (!p.hud || p.viewId() != 1 || p.f.mode != SPORT || p.f.crashed || p.f.drillMiss ||
            p.f.rush.nextMark() < gate || p.f.rush.nextMark() > gate + 1)
            throw std::runtime_error("Interruption du circuit FPV");
        take(true, .73);
    }
    if (!p.f.done || !p.f.rush.complete() || p.f.rush.nextMark() != 12 || !p.race.assisted || p.race.saved ||
        p.race.record || p.race.userFlight() || p.race.exported || !interior)
        throw std::runtime_error("Vol de démonstration incomplet");
    for (int i = 0; i < tail; ++i)
        take(false, .73 * std::min(1., (tail - i - 1.) / hz));
    movie.close();
    trace.close();
    pcm.close();
    d.verify(true);
    if (!trace || !pcm)
        throw std::runtime_error("Piste de vol incomplète");
    std::ofstream report(base + ".txt");
    report << "IKAROS = cathedrale-sport-1\nVersion = " << version
           << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video
           << "\nPresent = immediate\nFullscreen = 1\nInternal = 2112x1320\nViewport = 1920x1200"
              "\nTAA = 1\nMSAA = 4\nTraffic = 1\nGates = 12\nAssisted = 1\nMusic = 0\nMovie fps = 60"
           << "\nFrames = " << frames << "\nFlight frames = " << frames - head - tail
           << "\nTunnelFrames = " << interior << "\nGalleryUploads = " << draw.galleryUploads()
           << "\nElapsed = " << std::setprecision(10) << p.f.rush.elapsed(p.f.flying) << '\n';
    if (!report.flush())
        throw std::runtime_error("Rapport du film incomplet");
}
} // namespace ik::gpu
