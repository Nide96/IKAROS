#pragma once
#include "blue_route.hpp"
#include "train_route.hpp"
#include "street_route.hpp"
#include <png.h>
#include <fstream>
#include <iomanip>

namespace ik::gpu {
// Isolate the HUD and scoring cost. Both passes keep the same physics,
// camera and clock, with the result card outside the measured interval.
template <bool trainRun, bool streetRun = false, class Game>
void missionBenchmark(Game &game, const std::string &stamp, const char *version) {
    auto &d = game.d;
    auto &p = game.pilot;
    auto &draw = game.draw;
    const auto id = (streetRun  ? "runs/ma-rue-"
                     : trainRun ? "runs/saint-lazare-"
                                : "runs/heure-bleue-") +
                    stamp;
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
    struct Sample {
        double seconds;
        V pos;
        Q q;
        double ms;
    };
    constexpr int frames = streetRun ? street_route::frames : trainRun ? train::frames : 2160;
    std::vector<Sample> samples;
    // ABBA: both modes are measured early and late. The two middle runs
    // are separate restarts with the same warmup as the first and fourth.
    constexpr int passes = streetRun ? 4 : 2;
    auto withOverlay = [](int pass) { return streetRun ? (pass == 0 || pass == 3) : pass != 0; };
    samples.reserve(passes * frames);
    for (int pass = 0; pass < passes; ++pass) {
        LaunchSettings settings;
        settings.engine = LaunchSettings::vulkan;
        settings.activity = trainRun ? LaunchSettings::trainFollow : LaunchSettings::blueHour;
        settings.vkQuality = LaunchSettings::Extreme110;
        settings.christmas = 0;
        if constexpr (streetRun) {
            p.configure(street_route::settings());
            check(p.streetPlan && p.navigation.customHome && !p.f.grounded &&
                      p.f.a.p == *p.navigation.customHome && p.f.mode == GPS && !p.weather &&
                      p.lighting == 1 && p.camera == 1 && p.hud && !p.paused && p.f.liveTraffic &&
                      p.navigation.available(p.f, p.demo),
                  "Départ rue Montorgueil incorrect");
            p.navigation.enabled = withOverlay(pass);
        } else if constexpr (trainRun) {
            p.configure(settings);
            p.follow.reference = !pass;
            check(!p.f.grounded && p.follow.waiting && p.f.mode == SPORT && p.lighting == 1 && !p.weather &&
                      p.hud && !p.paused && p.f.liveTraffic && p.fov == 60.f,
                  "Départ de Saint-Lazare incorrect");
            SDL_Event start{};
            start.type = SDL_EVENT_KEY_DOWN;
            start.key.key = SDLK_RETURN;
            p.event(start);
            check(!p.follow.waiting, "Départ non déclenché");
        } else {
            p.startFree(1, GPS);
            p.configure(settings);
            if (!pass) {
                p.photo.start(false);
                p.photo.referenceLens = true;
            }
            check(p.f.grounded && p.f.departure == 1 && p.f.mode == GPS && p.lighting == 2 && !p.weather &&
                      p.hud && !p.paused && p.f.liveTraffic && p.fov == 46.f,
                  "Départ du Trocadéro incorrect");
        }
        for (int i = 0; i < 72; ++i)
            check(active() && game.frame(true, {}, true), "Préchauffage interrompu");
        requireGPU(SDL_WaitForGPUIdle(d.dev), "Préchauffage");
        if (!pass)
            d.verify(true);
        auto last = SDL_GetTicksNS();
        for (int i = 0; i < frames; ++i) {
            check(active(), "Garder la fenêtre au premier plan");
            p.advanceSticks(streetRun  ? street_route::input(i)
                            : trainRun ? train::input(p.f)
                                       : blue::input(p.f),
                            8);
            check(!p.f.crashed && !p.f.grounded && p.f.mode == (trainRun ? SPORT : GPS) &&
                      (streetRun || p.fov == (trainRun ? 60.f : 46.f)) && game.frame(true, {}, true, last),
                  "Vol de référence interrompu");
            auto now = SDL_GetTicksNS();
            check(draw.renderPercent() == 110 && draw.reflectionPercent() == 110 && !game.limiterNs &&
                      draw.activeShadowSide() == 3072 &&
                      draw.activeExtents() == std::array<unsigned, 4>{2112, 1320, 2112, 1320},
                  "Résolution de la scène incorrecte");
            if constexpr (streetRun)
                check(p.navigation.enabled == withOverlay(pass), "État de la mini-carte incorrect");
            if (pass)
                check(samples[i].pos == p.f.a.p && samples[i].q == p.f.a.q, "Pose de référence différente");
            samples.push_back({p.f.flying, p.f.a.p, p.f.a.q, double(now - last) * 1.e-6});
            last = now;
        }
    }
    if constexpr (streetRun) {
        auto key = [&](SDL_Keycode k) {
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.key = k;
            p.event(e);
        };
        const V origin = *p.navigation.customHome;
        check(horiz(samples[719].pos - origin) > 15. && horiz(p.f.a.p - origin) < 2. &&
                  p.f.a.p.y > origin.y + 1. && p.navigation.stamp > 19.,
              "Trajet en rue incomplet");
        key(SDLK_M);
        key(SDLK_HOME);
        check(p.paused && p.navigation.expanded && p.navigation.returning &&
                  p.navigation.homePosition(p.f) == origin && game.frame(true, {}, true),
              "Cible de retour incorrecte");
        key(SDLK_M);
        key(SDLK_R);
        check(p.f.a.p == origin && !p.paused && !p.f.grounded && p.f.mode == GPS && p.f.flying == 0.,
              "Reprise rue Montorgueil incorrecte");
        // Review the actual launch view and the return map outside the timed pass.
        for (int i = 0; i < 12; ++i)
            check(game.frame(true, {}, true), "Reprise interrompue");
        check(game.frame(true, "runs/controle-1.png", true), "Vue de la rue absente");
        key(SDLK_M);
        key(SDLK_HOME);
        check(game.frame(true, "runs/controle-2.png", true), "Carte de retour absente");
        const auto until = SDL_GetTicks() + 4500;
        while (SDL_GetTicks() < until) {
            check(active(), "Présentation interrompue");
            SDL_Delay(32);
        }
        check(std::filesystem::remove("runs/controle-1.png") &&
                  std::filesystem::remove("runs/controle-2.png"),
              "Nettoyage impossible");
    } else if constexpr (trainRun) {
        const auto &m = p.follow.mission;
        check(m.done && p.paused && m.tracked >= 24.9 && m.score.total() >= 90,
              "Poursuite de référence incomplète");
        // Review the actual presentation after timing. The relay discards its private
        // working directory. Never touch the player's album or its filenames.
        LaunchSettings settings;
        settings.engine = LaunchSettings::vulkan;
        settings.activity = LaunchSettings::trainFollow;
        settings.vkQuality = LaunchSettings::Extreme110;
        settings.christmas = 0;
        p.configure(settings);
        SDL_Event start{};
        start.type = SDL_EVENT_KEY_DOWN;
        start.key.key = SDLK_RETURN;
        p.event(start);
        constexpr int markers[]{30, 690, 1050, 1051, 1052, 1450, frames};
        int frame = 0;
        for (int marker : markers) {
            // Advance the same fixed-step control sequence, including the sightline.
            while (frame < marker) {
                if (frame % 60 == 0)
                    check(active(), "Relecture interrompue");
                p.advanceSticks(train::input(p.f), 8);
                ++frame;
                if (frame + 8 < marker)
                    p.followFrame(1.6f);
                else
                    check(game.frame(true,
                                     frame == marker ? "runs/controle-" + std::to_string(frame) + ".png" : "",
                                     true),
                          "Vue de contrôle absente");
            }
        }
        check(p.follow.mission.done && p.follow.mission.score.total() >= 90, "Relecture différente");
        const auto until = SDL_GetTicks() + 5000;
        while (SDL_GetTicks() < until) {
            check(active(), "Relecture interrompue");
            SDL_Delay(32);
        }
        for (int marker : markers)
            check(std::filesystem::remove("runs/controle-" + std::to_string(marker) + ".png"),
                  "Nettoyage impossible");
    } else {
        check(p.photo.mission.ready(), "Temps de pose non atteint");
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = SDLK_F12;
        p.event(e);
        check(p.photo.request && game.frame(true, {}, true) && p.photo.result && game.photoWritten,
              "Photo non enregistrée");
        png_image img{};
        img.version = PNG_IMAGE_VERSION;
        check(png_image_begin_read_from_file(&img, game.photoFile.c_str()) && img.width == 1920 &&
                  img.height == 1200,
              "Dimensions de la photo incorrectes");
        img.format = PNG_FORMAT_RGB;
        std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(img));
        check(png_image_finish_read(&img, nullptr, pixels.data(), 0, nullptr), "PNG illisible");
        png_image_free(&img);
        auto [lo, hi] = std::minmax_element(pixels.begin(), pixels.end());
        check(*hi - *lo > 40, "Image vide");
        // Let the pilot inspect the actual clean shot on screen before the scorecard.
        const auto reviewUntil = SDL_GetTicks() + 5500;
        while (SDL_GetTicks() < reviewUntil) {
            check(active(), "Présentation interrompue");
            SDL_Delay(32);
        }
        check(std::filesystem::remove(game.photoFile), "Suppression de la photo impossible");
        check(game.frame(true, {}, true), "Bilan photo absent");
    }
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin de la mission");
    d.verify(true);
    std::ofstream csv(id + ".csv"), out(id + ".txt");
    csv << "phase,frame,seconds,x,y,z,ms\n" << std::fixed << std::setprecision(9);
    for (int i = 0; i < passes * frames; ++i) {
        auto &v = samples[i];
        csv << (withOverlay(i / frames) ? "mission" : "base") << ',' << i % frames << ',' << v.seconds << ',' << v.pos.x
            << ',' << v.pos.y << ',' << v.pos.z << ',' << v.ms << '\n';
    }
    out << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video
        << (streetRun  ? "\nProtocol = ma-rue-v2\nMode = GPS\nCamera = fpv"
            : trainRun ? "\nProtocol = saint-lazare-v1\nMode = Sport\nCamera = follow"
                       : "\nProtocol = heure-bleue-v1\nMode = GPS\nCamera = photo")
        << "\nResolution = 1920 x 1200\nPresent = immediate"
           "\nFullscreen = yes\nProfile = extreme110\nFrame cap = 0\nInternal = 2112 x 1320"
           "\nReflection = 2112 x 1320\nShadow = 3072\nMSAA = 4\nTemporal AA = on"
           "\nDynamic city = on\nHUD = on\nWeather = clear\nLighting = "
        << (trainRun || streetRun ? "day" : "blue")
        << "\nWarmup = 72\nRanked = no\nSnapshots = no\nFrames = " << frames;
    if constexpr (streetRun)
        out << "\nStart = Rue Montorgueil\nHeight = 5\nHome = verified\nMap = on-off-off-on\n";
    else if constexpr (trainRun)
        out << "\nService = 6\nTracked ms = " << std::lround(1000 * p.follow.mission.tracked)
            << "\nScore = " << p.follow.mission.score.total() << '\n';
    else
        out << "\nPhoto = clean\nHold = 3\nScore = " << p.photo.mission.score.total() << '\n';
    check(bool(csv.flush()) && bool(out.flush()), "Rapport incomplet");
    std::cout << "Rapport • " << id << ".txt" << std::endl;
    SDL_Delay(1800);
}
} // namespace ik::gpu
