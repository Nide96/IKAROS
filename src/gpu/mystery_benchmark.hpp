#pragma once
#include "mystery.hpp"
#include "gpu/qualification.hpp"
#include <fstream>
#include <filesystem>
#include <png.h>

namespace ik::gpu {
// Reference photography. Exercise actual flight physics and the clean shutter.
// Camera cuts between subjects and PNG encoding are excluded from frame timing.
template <class Game> void mysteryBenchmark(Game &game, const std::string &stamp, const char *version, bool qualify = false) {
    auto &d = game.d;
    auto &p = game.pilot;
    auto &draw = game.draw;
    const auto id = "runs/paris-mystere-" + stamp;
    auto check = [](bool ok, const char *why) {
        if (!ok)
            throw std::runtime_error(why);
    };
    check(!d.offscreen && draw.medium && draw.taa && draw.samples == SDL_GPU_SAMPLECOUNT_4 &&
              draw.budget.profile == Budget::Extreme110 && !game.maxFps && p.traffic && p.f.paris,
          "Profil incorrect");
    auto active = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Vol interrompu");
        const auto flags = SDL_GetWindowFlags(d.window);
        return (flags & SDL_WINDOW_FULLSCREEN) && SDL_GetKeyboardFocus() == d.window &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED));
    };
    if (!active()) {
        SDL_RaiseWindow(d.window);
        game.frame(true, {}, true);
        const auto deadline = SDL_GetTicks() + 60000;
        while (!active()) {
            check(SDL_GetTicks() < deadline, "Attente de la fenêtre interrompue");
            SDL_Delay(50);
        }
    }
    SDL_HideCursor();
    auto tap = [&](SDL_Keycode key) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = key;
        p.event(e);
    };
    std::ofstream csv(id + ".csv");
    csv << "place,level,frame,ms,score\n";
    constexpr int count = int(mystery::places.size());
    static_assert(count == 50, "Update the relay protocol when adding reference shots");
    for (int i = 0; i < count; ++i) {
        const auto &place = mystery::places[i];
        LaunchSettings settings;
        settings.engine = LaunchSettings::vulkan;
        settings.activity = LaunchSettings::parisMystery;
        settings.vkQuality = LaunchSettings::Extreme110;
        settings.mysteryId = i;
        settings.mysteryLevel = i % 3;
        p.configure(settings);
        auto &session = p.mysteryGame;
        auto &f = p.f;
        check(!p.demo && !p.paused && f.grounded && p.hud && session.active() && f.mode == GPS &&
                  f.liveTraffic && p.lighting == 1 && !p.weather && f.departure == unsigned(place.site),
              "Départ Mystère incorrect");
        f.a.p = place.eye;
        const V v = place.target - place.eye;
        f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z), up);
        f.grounded = false;
        f.started = f.unlimited = true;
        f.resting = Site::None;
        f.select(GPS);
        f.a.rpm = f.c.maxRPM * std::sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
        f.rpm.fill(f.a.rpm);
        p.advanceSticks({}, 0);
        for (int j = 0; j < 24; ++j)
            check(active() && game.frame(true, {}, true), "Préchauffage interrompu");
        requireGPU(SDL_WaitForGPUIdle(d.dev), "Préchauffage");
        if (!i)
            d.verify(true);
        auto last = SDL_GetTicksNS();
        for (int j = 0; j < 125; ++j) {
            check(active(), "Garder la fenêtre au premier plan");
            p.advanceSticks({}, 8);
            check(!f.crashed && !f.grounded && f.mode == GPS && p.fov == place.fov &&
                      game.frame(true, {}, true, last),
                  "Stationnaire interrompu");
            auto now = SDL_GetTicksNS();
            check(draw.renderPercent() == 110 && draw.reflectionPercent() == 110 && !game.limiterNs &&
                      draw.activeShadowSide() == 3072 &&
                      draw.activeExtents() == std::array<unsigned, 4>{2112, 1320, 2112, 1320},
                  "Résolution incorrecte");
            csv << i << ',' << settings.mysteryLevel << ',' << j << ',' << (now - last) * 1.e-6 << ','
                << session.mission.score.total() << '\n';
            last = now;
        }
        check(session.mission.ready() && session.mission.score.total() >= 85, "Cadrage insuffisant");
        if (i == 0) {
            check(game.frame(true, id + "-hud.png", true), "Viseur absent");
            tap(SDLK_ESCAPE);
            check(game.frame(true, id + "-pause.png", true), "Pause absente");
            tap(SDLK_ESCAPE);
        }
        if (i == count-1) {
            tap(SDLK_M);
            check(session.browsing() && game.frame(true, id + "-journal.png", true), "Carnet absent");
            tap(SDLK_M);
            check(!session.browsing() && !p.paused, "Reprise du vol impossible");
        }
        tap(SDLK_F12);
        check(session.request && game.frame(true, {}, true) && game.photoWritten && session.result &&
                  p.paused && !session.error,
              "Déclencheur indisponible");
        std::filesystem::rename(game.photoFile, id + "-" + std::to_string(i) + ".png");
        if (!i)
            check(game.frame(true, id + "-result.png", true), "Bilan absent");
        if (i == 14) {
            // Exercise a new shot with no hold and a 20° yaw error, without
            // replacing the calibrated reference or writing to a pilot profile.
            tap(SDLK_RETURN);
            auto shot = [&](double yaw, bool counted) {
                f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z) + glm::radians(yaw), up);
                p.advanceSticks({}, 0);
                tap(SDLK_RETURN);
                check(session.request && game.frame(true, {}, true) && game.photoWritten &&
                          session.result && !session.error && session.credited() == counted &&
                          !session.mission.score.stability && session.mission.score.total() < 100,
                      "Déclenchement libre du Grand-Cerf incorrect");
                check(game.frame(true, {}, true), "Confirmation absente");
                check(std::filesystem::remove(game.photoFile), "Nettoyage du cliché de test");
            };
            shot(20., true);
            tap(SDLK_RETURN);
            shot(180., false);
        }
    }
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin des prises de vue");
    if (qualify)
        qualification::run(game, id, active);
    d.verify(true);
    std::ofstream out(id + ".txt");
    out << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video
        << "\nProtocol = passeport-v1\nMode = GPS\nCamera = photo"
           "\nResolution = 1920 x 1200\nPresent = immediate\nFullscreen = yes\nProfile = extreme110"
           "\nFrame cap = 0\nInternal = 2112 x 1320\nReflection = 2112 x 1320\nShadow = 3072\nMSAA = 4"
           "\nTemporal AA = on\nDynamic city = on\nHUD = on\nWeather = clear\nLighting = day"
           "\nWarmup = 24\nTicks per frame = 8\nRanked = no\nMarks = " << count << '\n';
    check(bool(csv.flush()) && bool(out.flush()), "Rapport incomplet");
    std::cout << "Rapport • " << id << ".txt" << std::endl;
}
} // namespace ik::gpu
