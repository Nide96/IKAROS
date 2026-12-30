#pragma once
#include "gpu/flight_memory.hpp"
#include "gpu/frame_trace.hpp"
#include "gpu/pilot.hpp"
#include <iomanip>
#include <sstream>

#ifdef IKAROS_SEINE_FILM
namespace ik::gpu::seine_film {
template<class Game> void record(Game &, const std::string &);
}
#endif

namespace ik::gpu::seine_pass {
using Memory = facade_benchmark::FlightMemory;
constexpr int sweepFrames = 96, lapFrames = 3608, samples = 4;
struct Shot {
    const char *key;
    const char *name;
    V eye, target, step;
    double fov;
};
inline const V arch = ienaPier + 15.58 * acrossIena;
// A 60 Hz simulation path for the detail views. Night and day use the same poses.
inline const Shot shots[] = {
    {"chenal", "Iéna · vers l'arche à 1 m", arch - 24. * upstream + up, arch + 5. * upstream + 3.2 * up,
     .13 * upstream, 79.},
    {"voute", "Iéna · retour à 3 m", arch + 6. * upstream + 3. * up,
     arch - 9. * upstream - 8. * acrossIena + 4.2 * up, -.11 * upstream, 84.},
    {"pile", "Iéna · taille de pierre", ienaPier + 8. * acrossIena - 7. * upstream + 1.6 * up,
     ienaPier + 3. * upstream + 2.65 * up, .044 * upstream, 72.},
    {"quai",
     "Port de Suffren · Les Hirondelles",
     {252.181, 9.82, -402.396},
     {255.552, 3.42, -377.006},
     {.044, 0., .013},
     76.},
    {"coque",
     "Les Hirondelles · ligne de flottaison",
     {251.64, 1.35, -394.604},
     {249.836, 1.5, -379.713},
     {.036, 0., .008},
     72.},
    {"ponton", "Le Ponton", {125.83, 2.4, -261.415}, {141.702, 1.65, -262.941}, {.036, 0., -.015}, 72.},
    {"neuf",
     "Pont Neuf · sous la voûte",
     {3765.203, 3.618, 47.555},
     {3742.302, 3.09, 25.583},
     {-.044, 0., -.033},
     79.},
    {"fresques", "Tuileries · les fresques", tuileries::point(66., 0., 1.5), tuileries::point(89., 0., 1.3),
     (tuileries::point(71.) - tuileries::point(61.)) * .012, 84.},
    {"galerie", "Tuileries · la galerie", tuileries::point(548., 0., 1.52), tuileries::point(566., 0., 1.28),
     (tuileries::point(553.) - tuileries::point(543.)) * .012, 82.},
    {"portails",
     "Notre-Dame · les portails",
     {4311.81, 13.4, 419.33},
     {4340.31, 16., 433.89},
     {-.022, 0., .044},
     72.},
};
inline constexpr int views = int(std::size(shots)) * 2;
inline void checkPoses() {
    const auto &map = perthMap(true);
    int issues = 0;
    for (const auto &s : shots) {
        double nearest = 1.e6;
        for (int i = -sweepFrames / 2 - 24; i < sweepFrames / 2; ++i) {
            V eye = s.eye + double(i) * s.step;
            nearest = std::min(nearest, parisBoundary(eye).gap);
            if (map.intersects(eye - s.step, eye, V(.26)) || nearest < .25) {
                if (i == -sweepFrames / 2 - 24 || !map.intersects(eye - 2. * s.step, eye - s.step, V(.26)))
                    std::cerr << s.key << " • obstacle " << i << "\n";
                ++issues;
            }
        }
        std::cout << s.key << " " << s.eye.x << " " << s.eye.y << " " << s.eye.z << " • " << nearest
                  << " m\n";
    }
    if (issues)
        throw std::runtime_error(std::to_string(issues) + " poses à corriger");
}
} // namespace ik::gpu::seine_pass

#include "trial_reference.hpp"

namespace ik::gpu::seine_pass {
struct Interval {
    int index, frame, gate;
    Uint64 duration;
    V pos;
    double elapsed;
};
template <class Game>
void run(Game &g, const std::string &stamp, bool after, Memory &memory, std::string_view version) {
    auto &d = g.d;
    auto &draw = g.draw;
    auto &p = g.pilot;
    const bool offscreen = d.offscreen != nullptr;
    if (offscreen == (d.window != nullptr) ||
        (offscreen && (!after || d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM)) || !draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 ||
        draw.budget.profile != Budget::Extreme110 || !p.traffic || p.demo || !p.f.paris ||
        d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos ||
        std::string_view(cityTrials.at(20).key) != "cathedrale-sport-v1")
        throw std::runtime_error("Configuration de la Seine sur 780M invalide");
    const int laps = after ? 3 : 1;
    const std::string variant = after ? "apres" : "avant";
    const std::string stem = "seine-" + variant + "-" + stamp;
    const auto out = "runs/" + stem, pics = "captures/" + stem + "-";
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    if (!offscreen)
        SDL_HideCursor();
    auto events = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Essai annulé");
        }
        if (offscreen) {
            if (d.window || !d.offscreen)
                throw std::runtime_error("Cible hors écran perdue");
            return;
        }
        auto flags = SDL_GetWindowFlags(d.window);
        if (!(flags & SDL_WINDOW_FULLSCREEN) ||
            flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED))
            throw std::runtime_error("Fenêtre masquée ou réduite");
    };
    unsigned tunnelFrames = 0;
    auto render = [&](Uint64 start = 0, bool hud = false, FrameTrace *trace = nullptr,
                      const std::string &file = {}) {
        unsigned beforeDraw = 0;
        if constexpr (requires { draw.galleryDraws(); })
            beforeDraw = draw.galleryDraws();
        if (!g.frame(true, file, hud, start, nullptr, nullptr, nullptr, trace) || g.limiterNs || g.maxFps ||
            draw.renderPercent() != 110 || draw.reflectionPercent() != 110 ||
            draw.activeShadowSide() != 3072 || draw.budget.profile != Budget::Extreme110 ||
            draw.budget.level != 2 || draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320})
            throw std::runtime_error("Image manquante ou profil modifié");
        // Account for display submissions, independently of the CPU mesh test.
        // The reference renderer streamed the walls and has no static buffer.
        const auto interior = tuileries::locate(V(p.eye));
        if (interior) {
            ++tunnelFrames;
            if constexpr (requires { draw.galleryDraws(); draw.galleryUploads(); })
                if (draw.galleryUploads() != 1 || draw.galleryDraws() != beforeDraw + 1)
                    throw std::runtime_error("Fresques absentes ou rechargées dans le tunnel");
        }
    };
    auto fence = [&] { requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du survol"); };
    std::vector<Interval> visits;
    visits.reserve(views * sweepFrames);
    std::ostringstream poses;
    poses << "scene,light,shot,x,y,z,tx,ty,tz,fov,time\n" << std::fixed << std::setprecision(7);
    int index = 0, captures = 0;
    p.startFree(0, GPS);
    p.f.streetOffset = 0.;
    p.f.actorWeather = p.weather = 0;
    p.f.env.breeze = p.christmas = false;
    p.selectCamera(1);
    p.hud = false;
    for (int light : {1, 2}) {
        p.f.actorLight = p.lighting = light;
        for (const auto &s : shots) {
            ++index;
            auto at = [&](int i, bool keep = false) {
                const auto eye = s.eye + double(i) * s.step, target = s.target + double(i) * s.step;
                const V dir = glm::normalize(target - eye);
                Pose a{};
                a.p = eye;
                a.v = 60. * s.step;
                a.rpm = 10800.;
                a.q = glm::angleAxis(std::atan2(-dir.x, -dir.z), up);
                const double t = 10. + i / 60.;
                p.observePose(a, t);
                p.eye = F(eye);
                p.dir = F(dir);
                p.vertical = F(up);
                p.fov = float(s.fov);
                if (keep)
                    poses << s.key << ',' << light << ',' << i << ',' << eye.x << ',' << eye.y << ',' << eye.z
                          << ',' << target.x << ',' << target.y << ',' << target.z << ',' << s.fov << ',' << t
                          << '\n';
            };
            const std::string id = std::string(s.key) + (light == 1 ? "-jour" : "-bleu");
            const auto title = std::string(after ? "APRÈS  /  " : "AVANT  /  ") + s.name +
                               (light == 1 ? "  /  Jour" : "  /  Heure bleue");
            memory.mark(index, Memory::preparing);
            draw.tourTitle(title.c_str(), index, views, false);
            for (int j = -sweepFrames / 2 - 24; j < -sweepFrames / 2; ++j) {
                events();
                at(j);
                render();
            }
            fence();
            memory.mark(index, Memory::flight);
            Uint64 prev = SDL_GetTicksNS();
            for (int j = 0; j < sweepFrames; ++j) {
                events();
                at(j - sweepFrames / 2);
                render(prev);
                auto end = SDL_GetTicksNS();
                visits.push_back({index, j, 0, end - prev, p.f.a.p, p.f.flying});
                prev = end;
            }
            memory.mark(index, Memory::capture);
            draw.tourTitle(nullptr, 0, 0, false);
            // Replay the approach for readback. The TAA history follows a moving
            // camera. No pixels are copied or encoded during the timed flight.
            for (int j = -24; j < samples; ++j) {
                events();
                at(j, j >= 0);
                if (j < 0)
                    render();
                else {
                    render(0, false, nullptr, pics + id + "-" + std::to_string(j) + ".png");
                    ++captures;
                }
            }
        }
    }
    memory.mark(0, Memory::preparing);
    p.lighting = 1;
    auto step = [&] {
        for (int k = 0; k < 2 && !p.trialFinished(); ++k)
            p.advanceTrial(referenceCircuit(p.f, .94), 8);
    };
    // Two exact course windows with the real gates, independently of timing.
    p.startTrial(20, 0, false);
    for (int frame = 0; frame < 3594; ++frame) {
        if (frame % 16 == 0)
            events();
        step();
        const int base = frame < 3000 ? 2940 : 3590;
        const auto key = frame < 3000 ? "michel" : "arrivee";
        if (frame < base - 40 || frame >= base + samples)
            continue;
        if (frame < base) {
            render(0, true);
            continue;
        }
        memory.mark(0, Memory::capture);
        render(0, true, nullptr, pics + key + "-course-" + std::to_string(frame - base) + ".png");
        auto a = V(p.eye), b = a + V(p.dir);
        poses << key << ",1," << frame - base << ',' << a.x << ',' << a.y << ',' << a.z << ',' << b.x << ','
              << b.y << ',' << b.z << ',' << p.fov << ',' << p.f.flying << '\n';
        ++captures;
    }
    std::vector<FrameTrace> traces(lapFrames * laps);
    std::vector<Interval> runs;
    runs.reserve(traces.size());
    for (int lap = 1; lap <= laps; ++lap) {
        memory.mark(lap, Memory::preparing);
        p.startTrial(20, 0, false);
        for (int j = 0; j < 48; ++j) {
            events();
            render(0, true);
        }
        fence();
        memory.mark(lap, Memory::lap);
        Uint64 prev = SDL_GetTicksNS();
        for (int j = 0; j < lapFrames; ++j) {
            if (p.trialFinished())
                throw std::runtime_error("Arrêt avant la dernière porte");
            auto &trace = traces[runs.size()];
            trace.begin();
            events();
            trace.mark(FrameTrace::Events);
            step();
            trace.mark(FrameTrace::Route);
            render(prev, true, &trace);
            trace.end(draw.mirrorRows, draw.tiles.nearUpdated);
            const auto end = SDL_GetTicksNS();
            runs.push_back(
                {lap, j, int(p.f.rush.nextMark()), end - prev, p.f.a.p, p.f.rush.elapsed(p.f.flying)});
            prev = end;
        }
        if (!p.trialFinished() || !p.f.done || !p.f.rush.complete() || p.f.crashed || p.f.drillMiss ||
            p.race.saved || p.race.record || !p.race.assisted || p.race.userFlight())
            throw std::runtime_error("Parcours incomplet ou non assisté");
    }
    memory.mark(0, Memory::preparing);
    d.verify(true);
    memory.finish(out + "-memoire.csv", laps);
    std::ofstream viewsFile(out + "-poses.csv"), stages(out + "-stages.csv");
    viewsFile << poses.str();
    FrameTrace::header(stages);
    for (size_t i = 0; i < traces.size(); ++i)
        traces[i].write(stages, "cathedrale" + std::to_string(runs[i].index), runs[i].frame);
    if (!viewsFile.flush() || !stages.flush())
        throw std::runtime_error("Écriture incomplète des vues");
    auto write = [&](const std::string &path, const std::vector<Interval> &rows) {
        std::ofstream file(out + path);
        file << "pass,frame,gate,ns,x,y,z,elapsed\n" << std::fixed << std::setprecision(9);
        for (const auto &r : rows)
            file << r.index << ',' << r.frame << ',' << r.gate << ',' << r.duration << ',' << r.pos.x << ','
                 << r.pos.y << ',' << r.pos.z << ',' << r.elapsed << '\n';
        if (!file.flush())
            throw std::runtime_error("Écriture incomplète des temps");
    };
    write("-vol.csv", visits);
    write("-chrono.csv", runs);
    std::ofstream report(out + ".txt");
    report << "IKAROS = seine-1\nVersion = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer
           << "\nDriver = " << d.driver << "\nVideo driver = " << d.video
           << (offscreen ? "\nPresent = offscreen\nFullscreen = 0" : "\nPresent = immediate\nFullscreen = 1")
           << "\nInternal = 2112x1320\nViewport = 1920x1200"
              "\nTAA = 1\nMSAA = 4\nTraffic = 1\nVariant = "
           << variant << "\nGates = " << p.f.rush.nextMark() << "\nLaps = " << laps
           << "\nFrames = " << runs.size() << "\nFlightFrames = " << visits.size()
           << "\nFlightHz = 0\nCaptures = " << captures << "\nElapsed = " << std::setprecision(10)
           << runs.back().elapsed << '\n';
    report << "TunnelFrames = " << tunnelFrames << '\n';
    if constexpr (requires { draw.galleryDraws(); draw.galleryUploads(); })
        report << "GalleryUploads = " << draw.galleryUploads() << "\nGalleryDraws = " << draw.galleryDraws()
               << '\n';
    if (!report.flush())
        throw std::runtime_error("Rapport Seine incomplet");
    // Review adjacent 60 Hz film frames only after the timed sweeps and
    // memory sampling have ended. Frame numbers include the one-second slate.
    if (offscreen) {
        constexpr int centres[] = {1168, 2212, 2672, 2800, 3180, 3920, 4730, 6010};
        constexpr int half = 6;
        std::ofstream review(out + "-revue.csv");
        review << "centre,frame,gate,x,y,z,dx,dy,dz,time\n" << std::setprecision(12);
        p.startTrial(20, 0, false);
        int centre = 0;
        for (int frame = 60; centre < int(std::size(centres)); ++frame) {
            if (frame % 16 == 0)
                events();
            p.advanceTrial(referenceCircuit(p.f, .94), 8);
            if (p.trialFinished() || p.race.userFlight() || p.race.saved || p.race.record || !p.race.assisted)
                throw std::runtime_error("Trajet de revue interrompu");
            const int delta = frame - centres[centre];
            if (delta < -half - 48)
                continue;
            if (delta < -half) {
                render(0, true);
                continue;
            }
            render(0, true, nullptr, pics + "revue-" + std::to_string(frame) + ".png");
            review << centres[centre] << ',' << frame << ',' << p.f.rush.nextMark() << ','
                   << p.eye.x << ',' << p.eye.y << ',' << p.eye.z << ',' << p.dir.x << ',' << p.dir.y
                   << ',' << p.dir.z << ',' << p.f.flying << '\n';
            if (delta == half - 1)
                ++centre;
        }
        if (!review.flush())
            throw std::runtime_error("Écriture incomplète de la revue");
#ifdef IKAROS_SEINE_FILM
        seine_film::record(g, stamp);
#endif
        d.verify(true);
    }
    std::cout << "Rapport • " << out << ".txt" << std::endl;
}
} // namespace ik::gpu::seine_pass
