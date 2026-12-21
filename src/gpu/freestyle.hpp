#pragma once
#include "gpu/flight_recording.hpp"
#include <memory>

namespace ik::gpu {
// Both scenes use the same device, swapchain, time base and twilight sun.
// Only the world coordinates change while the lens points straight up.
template <class Game>
void flyFreestyle(Game &paris, Game &perth, const std::vector<freestyle::Sample> &course,
                  const std::string &stamp, const char *version, FlightMovie *movie) {
    auto &display = paris.d;
    if (display.offscreen || !display.window || &display != &perth.d)
        throw std::runtime_error("Le vol Freestyle exige un seul écran actif");
    for (auto *game : {&paris, &perth}) {
        auto &pilot = game->pilot;
        if (!game->draw.medium || !game->draw.taa || game->draw.samples != SDL_GPU_SAMPLECOUNT_4 ||
            !pilot.traffic || pilot.demo)
            throw std::runtime_error("Profil Freestyle incompatible");
        pilot.weather = 0;
        pilot.lighting = 2;
        pilot.hud = false;
        pilot.selectCamera(1);
    }
    SDL_HideCursor();
    auto bind = [&](const freestyle::Sample &sample) -> Game & {
        auto &game = sample.flight.paris ? paris : perth;
        auto &pilot = game.pilot;
        pilot.f = sample.flight;
        pilot.lookDown(false);
        if (pilot.viewId() != 1 || pilot.external() || pilot.fov != 83 ||
            glm::distance(V(pilot.dir), freestyle::lens(pilot.f)) > 1.e-5)
            throw std::runtime_error("Caméra FPV désynchronisée");
        return game;
    };
    auto active = [&] {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Vol Freestyle arrêté");
        auto flags = SDL_GetWindowFlags(display.window);
        return (flags & SDL_WINDOW_FULLSCREEN) && !(flags & SDL_WINDOW_MINIMIZED) &&
               SDL_GetKeyboardFocus() == display.window;
    };
    const auto seam = std::find_if(course.begin(), course.end(), [](auto &s) { return !s.flight.paris; });
    if (seam == course.end() || seam == course.begin() || freestyle::lens(seam->flight).y < .995 ||
        freestyle::lens((seam - 1)->flight).y < .995)
        throw std::runtime_error("Changement de ville hors du ciel");

    // Prepare GPU pipelines, streaming and first TAA samples on a disposable
    // target. No warmup image or file I/O between displayed flight frames.
    {
        SDL_GPUTextureCreateInfo ci{};
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = display.color;
        ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ci.width = display.testWidth;
        ci.height = display.testHeight;
        ci.layer_count_or_depth = ci.num_levels = 1;
        auto release = [&](SDL_GPUTexture *t) { SDL_ReleaseGPUTexture(display.dev, t); };
        std::unique_ptr<SDL_GPUTexture, decltype(release)> target(
            requireGPU(SDL_CreateGPUTexture(display.dev, &ci), "Préparation du vol"), release);
        for (const auto *sample : {&*seam, &course.front()}) {
            auto &game = bind(*sample);
            for (int i = 0; i < 5; i++) {
                active();
                auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(display.dev), "Préparation Vulkan");
                game.draw.draw(cmd, target.get(), ci.width, ci.height, game.pilot, true, false, 0);
                requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Chargement des deux villes");
            }
        }
        requireGPU(SDL_WaitForGPUIdle(display.dev), "Préparation du paysage");
    }
    std::optional<FlightCapture> capture;
    if (movie) {
        capture.emplace(display.dev, display.color, *movie);
        movie->start(display.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);
    }
    struct Interval {
        double ms;
        float dir;
        int scale;
    };
    std::vector<Interval> times;
    times.reserve(course.size());
    unsigned pauses = 0;
    Uint64 previous = 0;
    for (const auto &sample : course) {
        if (!active()) {
            if (previous)
                ++pauses;
            previous = 0;
            const auto deadline = SDL_GetTicks() + 60000;
            do {
                if (SDL_GetTicks() >= deadline)
                    throw std::runtime_error("Fenêtre inactive pendant 60 s");
                SDL_Delay(16);
            } while (!active());
        }
        if (!previous)
            previous = SDL_GetTicksNS();
        auto &game = bind(sample);
        if (!game.frame(true, {}, false, previous, nullptr, capture ? &*capture : nullptr))
            throw std::runtime_error("Surface de présentation perdue");
        const auto now = SDL_GetTicksNS();
        times.push_back({double(now - previous) * 1.e-6, game.pilot.dir.y, game.draw.renderPercent()});
        previous = now;
    }
    requireGPU(SDL_WaitForGPUIdle(display.dev), "Fin du vol");
    display.verify(true);
    if (movie)
        movie->close();
    const auto path = "runs/freestyle-" + stamp;
    std::ofstream csv(path + ".csv"), report(path + ".txt");
    csv << freestyle::Sample::fields << ",ms,view_y,scale_pct\n" << std::fixed << std::setprecision(7);
    for (size_t i = 0; i < times.size(); ++i) {
        course[i].write(csv, i);
        csv << ',' << times[i].ms << ',' << times[i].dir << ',' << times[i].scale << '\n';
    }
    report << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << display.renderer
           << "\nDriver = " << display.driver << "\nVideo driver = " << display.video
           << "\nProtocol = freestyle-v1\nMap = Paris / Perth\nCamera = fpv\nMount = 18\nFOV = 83"
           << "\nWindow = 1920 x 1200\nFullscreen = yes\nPresent = immediate"
           << "\nProfile = medium\nFrame cap = 60\nMSAA = 4\nTemporal AA = on"
           << "\nRecording = " << (movie ? "H264/AAC" : "none") << "\nTicks per frame = " << freestyle::ticks
           << "\nFrames = " << times.size() << "\nFirst Perth frame = " << (seam - course.begin())
           << "\nFocus pauses = " << pauses << "\n";
    if (!csv.flush() || !report.flush())
        throw std::runtime_error("Écriture du rapport Freestyle impossible");
    std::cout << "Rapport • " << path << ".txt" << std::endl;
}
} // namespace ik::gpu
