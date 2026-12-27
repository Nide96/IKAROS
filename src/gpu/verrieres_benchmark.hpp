#pragma once
#include "trial_reference.hpp"
#include "gpu/navigation_check.hpp"
#include "gpu/budget.hpp"
#include "gpu/flight_recording.hpp"
#include <fstream>
#include <iomanip>
#include <optional>
#include <memory>

// One real Sport lap, including the launcher HUD, the physical gates and the
// arrival screen. The optional movie pass includes readbacks and cannot be
// used to benchmark the GPU. Its cadence follows the physics clock.
namespace ik::gpu {
template<class Game>
void flyVerrieres(Game &game, const std::string &stamp, const char *version, bool film, bool halles, bool sentier,
                  bool navigation, bool padCheck) {
    auto &d = game.d;
    auto &p = game.pilot;
    auto &draw = game.draw;
    const std::string route = sentier ? "sentier-sport" : halles ? "ventre-sport" : "verrieres-sport";
    const auto it = std::find_if(cityTrials.begin(), cityTrials.end(), [&](const auto &t) {
        return std::string_view(t.key) == route + "-v1";
    });
    if (it == cityTrials.end() || !it->circuit() || it->markCount() != 8 || d.offscreen ||
        !p.traffic || p.demo || !p.f.paris || !draw.medium || !draw.taa ||
        draw.samples != SDL_GPU_SAMPLECOUNT_4 || draw.budget.profile != Budget::Extreme110)
        throw std::runtime_error("Configuration incorrecte pour le circuit Sport");
    const int course = int(it - cityTrials.begin());
    p.lighting = 1;
    p.weather = 0;
    // Use a separate offline pilot as the pose source. In the rendered scene
    // there are no gates, race overlays, race timers or records in free flight.
    std::unique_ptr<Pilot> source;
    if (navigation) {
        if (film || !sentier)
            throw std::invalid_argument("Profil de navigation incorrect");
        source = std::make_unique<Pilot>(true, it->site, false, false, true, false, true);
        source->lighting = p.lighting;
        source->weather = p.weather;
    }
    auto &driver = navigation ? *source : p;
    driver.startTrial(course, 0, false);
    const auto &f = p.f;
    const auto &clock = driver.f.rush;
    if (navigation) {
        const auto hits = nav::search("Rue Montorgueil");
        if (hits.empty() || nav::places()[hits.front()].name != "Rue Montorgueil")
            throw std::runtime_error("Destination introuvable");
        p.startFree(it->site, SPORT);
        p.navigation.configure(true, hits.front());
        p.observePose(driver.f.a, driver.f.flying);
    }
    auto active = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("le circuit Sport • essai annulé");
        const auto flags = SDL_GetWindowFlags(d.window);
        return (flags & SDL_WINDOW_FULLSCREEN) && SDL_GetKeyboardFocus() == d.window &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED));
    };
    const auto name = (navigation ? "navigation-paris" : route) + "-" + stamp;
    const auto id = "runs/" + name;
    const auto shot = "captures/" + name;
    for (const auto &path : {id + ".txt", id + ".csv", shot + "-depart.png", shot + "-arrivee.png"})
        if (std::filesystem::exists(path))
            throw std::runtime_error("Fichier de vol déjà présent");
    if (!active()) {
        SDL_RaiseWindow(d.window);
        game.frame(true, {}, true);
        const auto deadline = SDL_GetTicks() + 60000;
        while (!active()) {
            if (SDL_GetTicks() >= deadline)
                throw std::runtime_error("Attente de la fenêtre de vol interrompue");
            SDL_Delay(50);
        }
    }
    SDL_HideCursor();
    struct Row {
        double seconds;
        V pos;
        Q q;
        int marks;
        std::array<double, 3> split;
        double ms, physics, record, wait, acquire;
        float fov;
    };
    std::vector<Row> rows;
    rows.reserve(14400);
    for (int i = 0; i < 72; ++i)
        if (!active() || !game.frame(true, {}, true))
            throw std::runtime_error("Préchauffage du circuit interrompu");
    if (film && !game.frame(true, shot + "-depart.png", true))
        throw std::runtime_error("Départ invisible");
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Préchauffage du circuit Sport");
    d.verify(true);
    std::optional<FlightMovie> movie;
    std::optional<FlightCapture> capture;
    auto hold = [&](int frames) {
        for (int i = 0; i < frames; ++i)
            if (!active() || !game.frame(true, {}, true, SDL_GetTicksNS(), nullptr, &*capture))
                throw std::runtime_error("Enregistrement Sport interrompu");
    };
    if (film) {
        if (d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM &&
            d.color != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)
            throw std::runtime_error("Format de capture Sport non pris en charge");
        movie.emplace(name);
        capture.emplace(d.dev, d.color, *movie);
        movie->start(d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);
        hold(60);
    }
    Uint64 previous = SDL_GetTicksNS();
    for (unsigned i = 0; i < 14400 && !driver.trialFinished(); ++i) {
        if (!active())
            throw std::runtime_error("Essai interrompu, garder IKAROS au premier plan");
        const auto begin = SDL_GetTicksNS();
        const int before = clock.nextMark();
        driver.advanceTrial(referenceCircuit(driver.f, .74), 8);
        if (navigation)
            p.observePose(driver.f.a, driver.f.flying);
        const auto moved = SDL_GetTicksNS();
        if (f.mode != SPORT || !f.liveTraffic || !clock.active || clock.course != course ||
            clock.first != 0 || p.viewId() != 1 || !p.hud || p.paused || p.external() ||
            clock.nextMark() < before || clock.nextMark() > before + 1 || f.crashed || f.drillMiss)
            throw std::runtime_error("Vol Sport interrompu • " + f.cause);
        if (!game.frame(true, {}, true, previous, nullptr, capture ? &*capture : nullptr))
            throw std::runtime_error("Surface de présentation perdue");
        const auto now = SDL_GetTicksNS();
        if (navigation && (p.f.rush.active || !p.navigation.available(f, p.demo) || p.navigation.expanded ||
                           p.navigation.returning || p.navigation.stamp < 0 ||
                           f.flying - p.navigation.stamp > .201 || p.navigation.roads.empty()))
            throw std::runtime_error("Mini-carte absente ou figée");
        if (draw.budget.profile != Budget::Extreme110 || draw.budget.level != 2 ||
            draw.activeShadowSide() != 3072 || draw.renderPercent() != 110 ||
            draw.reflectionPercent() != 110 || game.limiterNs || game.maxFps ||
            draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320})
            throw std::runtime_error("Profil Extrême 110 % incorrect");
        const auto &cost = game.lastCosts;
        rows.push_back({f.flying, f.a.p, f.a.q, clock.nextMark(), clock.split,
                        double(now - previous) * 1.e-6, double(moved - begin) * 1.e-6, cost.record,
                        cost.wait, cost.acquire, float(p.fov)});
        previous = now;
    }
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du circuit Sport");
    if (!active() || rows.empty() || !driver.f.done || !clock.complete() || clock.nextMark() != 8 ||
        !std::all_of(clock.split.begin(), clock.split.end(), [](double t) { return t > 0.; }) ||
        !driver.race.assisted || driver.race.userFlight() || driver.race.saved || driver.race.record ||
        driver.race.exported || p.race.saved || p.race.record || p.race.exported)
        throw std::runtime_error("Circuit incomplet ou protection du profil invalide");
    if (film) {
        hold(180);
        movie->close();
    }
    d.verify(true);
    if (film && !game.frame(true, shot + "-arrivee.png", true))
        throw std::runtime_error("Arrivée invisible");
    std::ofstream csv(id + ".csv");
    csv << "frame,seconds,x,y,z,qw,qx,qy,qz,marks,split1,split2,split3,ms,physics_ms,record_ms,wait_ms,acquire_ms,fov\n"
        << std::fixed << std::setprecision(9);
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        csv << i << ',' << r.seconds << ',' << r.pos.x << ',' << r.pos.y << ',' << r.pos.z
            << ',' << r.q.w << ',' << r.q.x << ',' << r.q.y << ',' << r.q.z << ',' << r.marks;
        for (const auto split : r.split)
            csv << ',' << split;
        csv << ',' << r.ms << ',' << r.physics << ',' << r.record << ',' << r.wait << ',' << r.acquire
            << ',' << r.fov << '\n';
    }
    std::ofstream report(id + ".txt");
    report << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer
           << "\nDriver = " << d.driver << "\nVideo driver = " << d.video << "\nProtocol = " << (navigation ? "navigation-paris-v1" : it->key)
           << "\nMode = Sport\nCamera = fpv\nResolution = 1920 x 1200\nPresent = immediate"
              "\nFullscreen = yes\nProfile = extreme110\nFrame cap = 0\nInternal = 2112 x 1320"
              "\nReflection = 2112 x 1320\nShadow = 3072\nMSAA = 4\nTemporal AA = on"
              "\nDynamic city = on\nHUD = on\nWeather = clear\nLighting = day\nWarmup = 72"
              "\nTicks per frame = 8\nRanked = no\nMarks = " << clock.nextMark()
           << "\nFrames = " << rows.size() << "\nRace seconds = " << std::fixed << std::setprecision(9)
           << clock.elapsed(f.flying) << '\n';
    if (film)
        report << "Movie fps = 60\nMovie frames = " << 60 + rows.size() + 180 << '\n';
    if (!film)
        report << "Snapshots = no\n";
    if (navigation) {
        p.paused = true;
        p.navigation.openMap();
        if (!game.frame(true, {}, true) || !p.navigation.large || p.navigation.roads.empty())
            throw std::runtime_error("Carte de navigation indisponible");
        report << "Navigation = " << nav::places().at(p.navigation.destination).name << "\nFlight = free\n";
        if (padCheck)
            checkNavigationPad(game, id, report);
        requireGPU(SDL_WaitForGPUIdle(d.dev), "Carte de navigation");
        d.verify(true);
    }
    if (!csv.flush() || !report.flush())
        throw std::runtime_error("Rapport Sport incomplet");
    std::cout << "Rapport • " << id << ".txt" << std::endl;
    // Keep the result readable after the last timed frame.
    const auto end = SDL_GetTicks() + (film ? 0 : 1800);
    while (SDL_GetTicks() < end && active())
        SDL_Delay(30);
}
} // namespace ik::gpu
