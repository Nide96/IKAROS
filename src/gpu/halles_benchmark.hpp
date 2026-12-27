#pragma once
#include "gpu/budget.hpp"
#include "halles_course.hpp"
#include "pompidou_course.hpp"
#include "coeur_course.hpp"
#include "canal_course.hpp"
#include "galeries_course.hpp"
#include "boulevards_course.hpp"
#include "vivienne_course.hpp"
#include "gares_course.hpp"
#include "chatelet_course.hpp"
#include "marais_course.hpp"
#include "rivedroite_course.hpp"
#include "cite_course.hpp"
#include "rives_course.hpp"
#include "monuments_course.hpp"

namespace ik::gpu {
// A site-specific run, separate from the historical Rivoli / Seine protocol.
// The controller and eight physics ticks per image are inside the timing.
// Recording, CSV formatting and file I/O are deliberately excluded.
template <class Course, class Game>
void flyDistrict(Game &game, const std::string &stamp, const char *version, bool tour,
                 bool balanced = false) {
    auto &d = game.d;
    auto &draw = game.draw;
    auto &p = game.pilot;
    constexpr bool stations = std::is_same_v<Course, gares_course::Course>;
    if (stations && (d.offscreen || tour))
        throw std::runtime_error("Cinq gares • chronométrage plein écran requis");
    constexpr bool paired = stations || std::is_same_v<Course, boulevards_course::Course>;
    if (balanced && (!paired || tour || d.offscreen))
        throw std::runtime_error("Équilibré • chronométrage plein écran requis pour les gares ou les passages");
    constexpr bool film = paired || std::is_same_v<Course, canal_course::Course> ||
                          std::is_same_v<Course, galeries_course::Course> ||
                          std::is_same_v<Course, vivienne_course::Course>;
    const auto quality = balanced ? Budget::Balanced : film ? Budget::Extreme110 : Budget::LegacyMedium;
    if (!draw.medium || draw.budget.profile != quality || !draw.taa ||
        draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic || p.demo || !p.f.paris ||
        p.currentSite() != Course::site)
        throw std::runtime_error("Configuration du vol incorrecte");
    if (tour && d.offscreen)
        throw std::runtime_error("La visite nécessite une fenêtre visible");
    const auto id = std::string("runs/") + Course::code + "-" +
                    (balanced      ? "equilibre-"
                     : tour        ? "visite-"
                     : d.offscreen ? "texture-"
                                   : "ecran-") +
                    stamp;
    struct Row {
        freestyle::Sample sample;
        double ms, physics, record, wait, acquire, work;
        unsigned level, scene, mirror, walkers, cars;
    };
    std::vector<Row> rows;
    rows.reserve(Course::frames);
    auto active = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Vol annulé");
        if (d.offscreen)
            return true;
        auto flags = SDL_GetWindowFlags(d.window);
        // The keyboard may be on another monitor during a tour. Only
        // a focused benchmark is permitted to export any timings.
        return (flags & SDL_WINDOW_FULLSCREEN) &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED)) &&
               (tour || SDL_GetKeyboardFocus() == d.window);
    };
    Course course;
    p.f = course.launch();
    p.weather = p.lighting = 0;
    p.hud = false;
    p.selectCamera(1);
    if constexpr (stations)
        draw.tourTitle(course.titles[0], 1, 5, false);
    int warmup = 0;
    if (!active()) {
        // A Wayland compositor may move the fullscreen surface to another
        // output without transferring keyboard focus. Request activation once.
        // Present the take-off view instead of leaving a blank window, without
        // advancing the physics, the route or the measurement clock.
        if (!tour)
            SDL_RaiseWindow(d.window);
        if (!(SDL_GetWindowFlags(d.window) & SDL_WINDOW_MINIMIZED) && game.frame(true))
            ++warmup;
        const auto deadline = SDL_GetTicks() + 60000;
        while (!active()) {
            if (SDL_GetTicks() >= deadline)
                throw std::runtime_error("Décollage annulé après 60 s d’attente de la fenêtre");
            SDL_Delay(80);
        }
    }
    if (!d.offscreen)
        SDL_HideCursor();
    for (int i = warmup; i < 72; ++i)
        if (!game.frame(true))
            throw std::runtime_error("Échec du préchauffage du quartier");
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Préchauffage du quartier");
    // Clear the history without changing the route's scale or frame cap.
    draw.budget = Budget::preset(quality);
    d.verify(true);
    int focused = 0;
    std::array<unsigned, 5> trainFrames{};
    Uint64 begin = SDL_GetTicksNS(), previous = begin;
    for (int i = 0; i < Course::frames; ++i) {
        if (!active())
            throw std::runtime_error(tour ? "Fenêtre de visite masquée"
                                          : "Le jeu a quitté le premier plan, mesure interrompue");
        if (tour && SDL_GetKeyboardFocus() == d.window)
            ++focused;
        if constexpr (stations) {
            // Each camera cut loads a different part of Paris. Keep all
            // streaming and warmup frames out of the five timed intervals.
            if (i && i % course.leg == 0) {
                p.f = course.launch();
                p.selectCamera(1);
                draw.tourTitle(course.titles[course.index()], course.index() + 1, 5, false);
                for (int j = 0; j < 72; ++j)
                    if (!active() || !game.frame(true))
                        throw std::runtime_error("Préchauffage de gare interrompu");
                requireGPU(SDL_WaitForGPUIdle(d.dev), "Préchauffage de gare");
                draw.budget = Budget::preset(quality);
                const auto ready = SDL_GetTicksNS();
                begin += ready - previous;
                previous = ready;
            }
            if (i % course.leg == 120)
                draw.tourTitle(nullptr, 0, 0, false);
        }
        const auto *zone = course.zone();
        const auto start = SDL_GetTicksNS();
        auto u = course.advance(p.f);
        const auto moved = SDL_GetTicksNS();
        p.lookDown(false);
        if (p.viewId() != 1 || p.external() || p.fov != 78.f ||
            glm::distance(V(p.dir), freestyle::lens(p.f)) > 1.e-5)
            throw std::runtime_error("Caméra FPV désynchronisée");
        const auto level = draw.budget.level;
        if (!game.frame(true, {}, false, previous))
            throw std::runtime_error("Surface de mesure perdue");
        const auto now = SDL_GetTicksNS();
        if (balanced) {
            // Use this frame's actual textures, not next frame's pressure counters.
            const int scene = draw.renderPercent(), mirror = draw.reflectionPercent();
            using Size = Budget::Resolution;
            const std::array<unsigned, 4> expected{Size::extent(1920, scene), Size::extent(1200, scene),
                                                    Size::extent(1920, mirror), Size::extent(1200, mirror)};
            if (draw.budget.profile != quality || draw.activeShadowSide() != nearSide ||
                draw.activeExtents() != expected || game.limiterNs || game.maxFps)
                throw std::runtime_error(std::string(Course::name) + " • profil Équilibré incorrect");
        } else if constexpr (film) {
            if (draw.budget.profile != quality || level != 2 || draw.renderPercent() != 110 ||
                draw.reflectionPercent() != 110 || draw.activeShadowSide() != 3072 ||
                draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
                game.limiterNs || game.maxFps)
                throw std::runtime_error(std::string(Course::name) + " • profil Extrême 110 % ou dimensions de rendu incorrects");
        }
        const auto &cost = game.lastCosts;
        const auto &activity = draw.activity();
        if constexpr (stations)
            trainFrames[i / course.leg] += activity.trains > 0;
        rows.push_back({{p.f, u, zone},
                        double(now - previous) * 1.e-6,
                        double(moved - start) * 1.e-6,
                        cost.record,
                        cost.wait,
                        cost.acquire,
                        draw.budget.lastMs,
                        unsigned(level),
                        unsigned(draw.renderPercent()),
                        unsigned(draw.reflectionPercent()),
                        unsigned(activity.walkers),
                        unsigned(activity.cars)});
        previous = now;
    }
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du vol du quartier");
    const auto end = SDL_GetTicksNS();
    rows.back().ms += double(end - previous) * 1.e-6;
    if (!active())
        throw std::runtime_error("Mesure du quartier interrompue");
    d.verify(true);
    if (std::filesystem::exists(id + ".csv") || std::filesystem::exists(id + ".txt"))
        throw std::runtime_error("Ce rapport existe déjà");
    std::ofstream csv(id + ".csv");
    csv << freestyle::Sample::fields;
    if (!tour)
        csv << ",ms,physics_ms,record_ms,wait_ms,acquire_ms,work_ms,quality,"
               "scale_pct,reflection_pct,walkers,cars";
    csv << '\n' << std::fixed << std::setprecision(7);
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        r.sample.write(csv, i);
        if (tour) {
            csv << '\n';
            continue;
        }
        csv << ',' << r.ms << ',' << r.physics << ',' << r.record << ',' << r.wait << ',' << r.acquire << ','
            << r.work << ',' << r.level << ',' << r.scene << ',' << r.mirror << ',' << r.walkers << ','
            << r.cars << '\n';
    }
    if (!csv.flush())
        throw std::runtime_error("Trace du quartier incomplète");
    std::ofstream report(id + ".txt");
    report
        << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video << "\nProtocol = " << Course::code
        << (balanced ? "-balanced-v1" : tour ? "-visite-v1" : "-v1")
        << "\nMap = Paris / " << Course::name << "\nSite = " << (Course::site + 1)
        << "\nMode = Acro\nCamera = fpv\nMount = 8\nFOV = 78\nResolution = 1920 x 1200\nPresent = "
        << (d.offscreen ? "offscreen" : "immediate") << "\nFullscreen = " << (d.offscreen ? "no" : "yes")
        << (balanced ? "\nProfile = balanced\nFrame cap = 0\nInternal = adaptive\nReflection = adaptive"
                       "\nShadow = 1536"
             : film ? "\nProfile = extreme110\nFrame cap = 0\nInternal = 2112 x 1320"
                    "\nReflection = 2112 x 1320\nShadow = 3072"
                  : "\nProfile = medium\nFrame cap = 60")
        << "\nMSAA = 4\nTemporal AA = on\nWeather = clear\nLighting = day"
           "\nDynamic city = on\nWarmup = 72\nTicks per frame = "
        << freestyle::ticks << "\nFrames = " << rows.size();
    if (balanced) {
        const auto minScene = std::min_element(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
            return a.scene < b.scene;
        });
        const auto minMirror = std::min_element(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
            return a.mirror < b.mirror;
        });
        report << "\nRender scale min = " << minScene->scene << "\nReflection scale min = " << minMirror->mirror;
    }
    if (tour)
        report << "\nTiming = none\nFocused frames = " << focused << '\n';
    else
        report << "\nTiming = host intervals including simulation and final GPU wait\nMean FPS = "
               << std::fixed << std::setprecision(6) << rows.size() * 1.e9 / double(end - begin) << '\n';
    if constexpr (stations) {
        report << "Station warmups = 5 x 72\n";
        for (int k = 0; k < 5; ++k)
            report << "Train frames " << course.zones[k] << " = " << trainFrames[k] << '\n';
    }
    if (!report.flush())
        throw std::runtime_error("Rapport du quartier incomplet");
    std::cout << "Rapport • " << id << ".txt" << std::endl;
}
} // namespace ik::gpu
