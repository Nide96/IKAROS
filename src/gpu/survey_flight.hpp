#pragma once
#include "survey_tour.hpp"

namespace ik::gpu {
// Visible flight only. Variable simulation steps per frame, pauses and a
// secondary screen are all legitimate here. None of this is a benchmark.
template <class Game> void flySurvey(Game &game, const std::string &stamp, const char *version) {
    auto &d = game.d;
    auto &draw = game.draw;
    auto &pilot = game.pilot;
    if (d.offscreen || !draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !pilot.traffic ||
        pilot.demo || !pilot.f.paris || pilot.f.departure != survey::Route::site)
        throw std::runtime_error("Configuration incorrecte pour la visite de Paris");
    const auto id = std::string("runs/paris-63-visite-") + stamp;
    if (std::filesystem::exists(id + ".csv") || std::filesystem::exists(id + ".txt"))
        throw std::runtime_error("Ce rapport existe déjà");
    survey::Tour tour;
    pilot.f = tour.launch();
    pilot.hud = false;
    pilot.lighting = pilot.weather = 0;
    pilot.selectCamera(1);
    bool names = true;
    auto visible = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                throw std::runtime_error("Visite annulée");
            if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat)
                continue;
            if (e.key.key == SDLK_ESCAPE)
                throw std::runtime_error("Visite annulée");
            if (e.key.key == SDLK_SPACE)
                pilot.paused = !pilot.paused;
            if (e.key.key == SDLK_H)
                names = !names;
        }
        const auto flags = SDL_GetWindowFlags(d.window);
        return (flags & SDL_WINDOW_FULLSCREEN) &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED));
    };
    SDL_HideCursor();
    d.verify(true);
    int frames = 0;
    size_t visited = 0;
    std::ostringstream track;
    track << "stop,id,frame,simulation_s,x,y,z,direction_x,direction_y,direction_z\n"
          << std::fixed << std::setprecision(6);
    auto previous = SDL_GetTicksNS();
    while (!tour.done()) {
        if (!visible()) {
            const auto deadline = SDL_GetTicks() + 60000;
            do {
                if (SDL_GetTicks() >= deadline)
                    throw std::runtime_error("La fenêtre de visite est restée masquée");
                SDL_Delay(100);
            } while (!visible());
            previous = SDL_GetTicksNS();
        }
        if (!pilot.paused)
            tour.advance(pilot.f);
        pilot.lookDown(false);
        if (pilot.viewId() != 1 || pilot.external() || pilot.fov != 78.f ||
            glm::distance(V(pilot.dir), freestyle::lens(pilot.f)) > 1.e-5)
            throw std::runtime_error("Caméra de la visite désynchronisée");
        const auto &stop = survey::stops[tour.index()];
        draw.tourTitle(names && tour.caption() ? stop.name : nullptr, int(tour.index()) + 1, int(tour.count),
                       pilot.paused);
        if (!game.frame(true, {}, false, previous))
            throw std::runtime_error("Image de la visite perdue");
        previous = SDL_GetTicksNS();
        if (pilot.paused)
            continue;
        ++frames;
        if (visited < tour.count && tour.seconds() >= survey::stops[visited].crossing) {
            const auto &place = survey::stops[visited++];
            const auto &p = pilot.f.a.p;
            const auto &v = pilot.dir;
            track << visited << ',' << place.id << ',' << frames << ',' << tour.seconds() << ',' << p.x << ','
                  << p.y << ',' << p.z << ',' << v.x << ',' << v.y << ',' << v.z << '\n';
            std::cout << visited << "/" << tour.count << " • " << place.name << std::endl;
        }
    }
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin de la visite");
    d.verify(true);
    if (visited != tour.count)
        throw std::runtime_error("Visite incomplète");
    std::ofstream csv(id + ".csv");
    if (!(csv << track.str()).flush())
        throw std::runtime_error("Journal de la visite incomplet");
    std::ofstream report(id + ".txt");
    report << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer
           << "\nDriver = " << d.driver << "\nVideo driver = " << d.video << "\nProtocol = paris-63-visite-v1"
           << "\nMap = Paris\nMode = Acro\nCamera = fpv\nMount = 8\nFOV = 78\nResolution = 1920 x 1200"
           << "\nFullscreen = yes\nProfile = medium\nFrame cap = 60\nMSAA = 4\nTemporal AA = on"
           << "\nDynamic city = on\nTiming = none\nFrames = " << frames
           << "\nSimulation ticks = " << tour.ticks() << "\nSimulation seconds = " << tour.seconds()
           << "\nStops = " << visited << '\n';
    if (!report.flush())
        throw std::runtime_error("Rapport de visite incomplet");
    std::cout << "Visite terminée • " << id << ".txt" << std::endl;
}
} // namespace ik::gpu
