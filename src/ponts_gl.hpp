#pragma once
namespace ik {
inline void bridgeOpenGL() {
    ponts::isolated();
    Window win;
    win.init(true, true);
    win.requireBenchmarkGpu();
    const auto *gpu = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    const auto *driver = reinterpret_cast<const char *>(glGetString(GL_VENDOR));
    check(SDL_SyncWindow(win.window), "Plein écran OpenGL indisponible");
    SDL_GL_SetSwapInterval(0);
    int swap = 0;
    check(SDL_GL_GetSwapInterval(&swap) && swap == 0, "Limiteur OpenGL actif");
    Session g;
    g.init();
    g.r.profile(2, 100);
    g.r.cityLight = 1;
    g.r.economyMirror = false;
    g.reset(true, false, -1, true, true);
    g.pacing.riverAuto = false;
    g.testing = true;
    g.f.mode = GPS;
    g.f.streetOffset = 0;
    g.f.actorWeather = 0;
    g.f.actorLight = 1;
    g.f.grounded = false;
    g.f.started = true;
    g.f.env.breeze = false;
    g.r.weather = 0;
    const auto draw = [&](const ponts::View &v, [[maybe_unused]] bool gps, const std::string &name, Uint64) {
        g.f.a = v.pose;
        g.f.flying = v.seconds;
        g.f.rpm.fill(v.pose.rpm);
        g.r.render(1920, 1200, g.f, float(v.seconds), 0, 1, F2(0), {}, {}, gps);
        if (std::getenv("IKAROS_PARIS_VISUEL"))
            check(g.r.scene.w == 1920 && g.r.scene.h == 1200 && g.r.quality == 2 && g.r.temporal.enabled,
                  "Étendue ou qualité OpenGL invalide");
        if (!name.empty()) capture(1920, 1200, "captures/" + name + ".png");
        check(glGetError() == GL_NO_ERROR && SDL_GL_SwapWindow(win.window), "Présentation OpenGL impossible");
        return ponts::Output{g.r.cam.dir, int(std::lround(g.r.scene.w / 19.2)),
                             int(std::lround(g.r.refl.w / 19.2))};
    };
    unsigned attempts = 0;
    ponts::run(win.window, draw, [] { glFinish(); }, [&] {
        // The compositor may choose another display after mapping this
        // window. Request an existing 16:10 desktop, as in settleScreen().
        // The shared driver still checks the real drawable on every frame.
        int width = 0, height = 0;
        check(SDL_GetWindowSizeInPixels(win.window, &width, &height), "Taille OpenGL indisponible");
        if ((width != 1920 || height != 1200) && (++attempts == 1 || attempts == 11)) {
            int count = 0;
            auto *ids = SDL_GetDisplays(&count);
            for (int j = 0; ids && j < count; ++j) {
                const auto *mode = SDL_GetCurrentDisplayMode(ids[j]);
                if (mode && std::lround(mode->w * mode->pixel_density) == 1920 &&
                    std::lround(mode->h * mode->pixel_density) == 1200) {
                    const int center = SDL_WINDOWPOS_CENTERED_DISPLAY(ids[j]);
                    SDL_SetWindowPosition(win.window, center, center);
                    break;
                }
            }
            SDL_free(ids);
        }
        check(SDL_SetWindowFullscreen(win.window, true) && SDL_SyncWindow(win.window),
              "Plein écran OpenGL indisponible après le chargement");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        check(SDL_GL_SwapWindow(win.window), "Ouverture de la surface OpenGL");
    });
    win.requireBenchmarkGpu();
    check(g.r.quality == 2 && g.r.cityLight == 1 && g.r.temporal.enabled && g.r.temporal.accumulated > 0,
          "Qualité ou anticrénelage OpenGL incorrect");
    std::cout << "IKAROS = 0.70.0-rc.1\nVideo = " << SDL_GetCurrentVideoDriver()
              << "\nAPI = OpenGL\nRenderer = " << gpu << "\nDriver = " << driver
              << "\nProfile = High 100 TAA\n" << std::flush;
}
} // namespace ik
