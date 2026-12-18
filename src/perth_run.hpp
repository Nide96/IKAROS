#pragma once
namespace ik {
// Repeatable optical path. The low pass follows the same beacons as free flight.
inline void quayView(Session &g, double seconds) {
    auto &f = g.f;
    g.timer = seconds;
    g.camera = 1;
    f.grounded = false;
    f.started = true;
    f.flying = seconds;
    f.a.rpm = 10800;
    V front;
    if (seconds < 22.) {
        double angle = 1.5 * pi + seconds * pi / 11.;
        f.a.p = eight(angle);
        f.a.v = (eight(angle + .001) - eight(angle - .001)) * (pi / 11. / .002);
        front = glm::normalize(f.a.v);
        f.beacon = std::min(36, int(seconds / 22. * 36) + 1);
    } else {
        double t = seconds - 22.;
        f.a.p = V(220 - 39 * t, 98 + 7 * t, 130 - 19 * t);
        front = glm::normalize(V(57, 49, -390) - f.a.p);
        f.a.v = V(-39, 7, -19);
        f.beacon = Flight::totalBeacons;
    }
    f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
}
inline void perthGallery(int w, bool lightingOnly = false) {
    int h = w * 5 / 8;
    Offscreen off;
    off.init(w, h);
    Session g;
    g.init();
    auto shot = [&](std::string name) {
        g.draw(w, h);
        check(glGetError() == GL_NO_ERROR, "Rendu de Perth");
        capture(w, h, "captures/perth-" + name + ".png");
        std::cout << name << " • " << g.r.terrainTriangles[0] << " + " << g.r.terrainTriangles[1]
                  << " triangles\n";
    };
    if (lightingOnly) {
        g.r.profile(2);
        g.reset(true, false, -1, true);
        g.hud = g.guide = false;
        auto compare = [&](std::string name) {
            for (auto suffix : {"-soleil", "-bleu", "-classique"}) {
                g.noteUntil = 0;
                shot(name + suffix);
                g.key(SDLK_L);
            }
        };
        quayView(g, 0);
        compare("pont");
        quayView(g, 24);
        compare("ville");
        g.f.a.p = {862, 8, -456.7};
        g.f.a.q = glm::angleAxis(1.20, up) * glm::angleAxis(-.26 - .113, right);
        compare("rue");
        g.f.a.p = {74, 2.7, -32};
        g.f.a.q = glm::angleAxis(-.157, right);
        compare("arche");
        g.home();
        return;
    }
    g.r.profile(1);
    g.preferHighPerth = true;
    g.key(SDLK_DOWN);
    g.key(SDLK_DOWN);
    check(g.chosen == 7, "Sélection de Perth");
    shot("menu");
    check(g.r.quality == 1, "Le survol du menu ne change pas les réglages");
    g.select();
    check(g.f.perth && g.f.freeFly, "Entrée à Perth");
    check(g.r.quality == 2 && g.r.scale == 1.f, "Perth haute qualité à l’ouverture");
    shot("depart");
    for (unsigned i = 1; i < perthSites.size(); ++i) {
        g.key(SDLK_N);
        check(g.f.departure == i && g.f.grounded && !g.f.started, "Choix du site");
        shot("site-" + std::to_string(i));
    }
    g.key(SDLK_N);
    check(g.f.departure == 0 && g.f.a.p == pontoon + foot * up, "Cycle des sites");
    g.key(SDLK_C);
    shot("fpv");
    g.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    check(g.autoFly && g.f.perth, "Démo de Perth par Croix");
    for (int i = 0; i < 8 * 480; i++)
        g.f.tick(g.f.tutor());
    g.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    check(g.f.started && !g.autoFly && g.manual && g.f.perth, "Reprise de Perth par Croix");
    g.key(SDLK_F7);
    check(!g.pacing.riverAuto, "Échelle fixe à Perth");
    g.key(SDLK_F7);
    g.hud = false;
    g.noteUntil = 0;
    g.r.profile(2);
    quayView(g, 0);
    shot("pont");
    quayView(g, 24);
    shot("ville");
    check(g.r.refl.w == w && g.r.refl.h == h && g.r.scene.format == GL_RGBA16F && g.r.city.lamps,
          "Reflets pleine résolution et éclairage du quai");
    g.key(SDLK_L);
    g.noteUntil = 0;
    shot("ville-bleue");
    check(g.r.cityLight == 2, "Heure bleue");
    g.key(SDLK_L);
    g.noteUntil = 0;
    shot("ville-classique");
    check(g.r.refl.w == w * 3 / 4 && g.r.refl.h == h * 3 / 4 && g.r.scene.format == GL_RGBA8,
          "Retour au miroir classique");
    g.key(SDLK_L);
    check(g.r.cityLight == 1, "Retour au soleil");
    g.key(SDLK_U);
    check(g.pacing.ceiling == 1.25f && g.r.scale == 1.25f, "Suréchantillonnage");
    g.noteUntil = 0;
    shot("ville-125");
    check(g.r.refl.w == w * 5 / 4 && g.r.refl.h == h * 5 / 4 && g.r.city.central != 0, "Miroir et sol HD");
    quayView(g, 0);
    shot("pont-125");
    g.key(SDLK_L);
    g.noteUntil = 0;
    shot("pont-bleu-125");
    g.key(SDLK_L);
    g.key(SDLK_L);
    g.key(SDLK_U);
    check(g.pacing.ceiling == 1.f && g.r.scale == 1.f, "Rétablissement du rendu natif");
    g.noteUntil = 0;
    quayView(g, 24);
    g.r.profile(0);
    shot("eco");
    check(g.r.scene.format == GL_RGBA8 && !g.r.lighting(true), "Rendu Éco");
    g.key(SDLK_Y);
    check(g.r.city.surfaces.enabled, "Le profil Éco conserve la préférence de textures");
    g.noteUntil = 0;
    quayView(g, 15.6);
    shot("swan");
    g.key(SDLK_R);
    check(g.f.perth && g.f.grounded && g.f.beacon == 0, "Retour ponton");
    // Fly the last two metres with the actual controller for all three sites.
    g.hud = true;
    g.guide = false;
    g.camera = 0;
    g.r.profile(2);
    auto stop = [&](const char *name, V overhead, Site expected, double yaw) {
        g.key(SDLK_R);
        auto &f = g.f;
        auto surface = perthMap().below(overhead, 500.);
        check(surface.kind == expected, "Mauvaise surface de posé");
        f.a.p = surface.point + 2. * up;
        f.grounded = false;
        f.started = true;
        f.resting = Site::None;
        f.a.q = glm::angleAxis(yaw, up);
        f.select(GPS);
        f.env.breeze = false;
        f.rpm.fill(f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4 * f.c.maxN)));
        g.noteUntil = 0;
        for (int i = 0; i < 480 * 6 && !f.grounded && !f.crashed; i++) {
            f.tick({-.21});
            if (i == 625 && expected == Site::Roof) {
                shot("approche");
                g.key(SDLK_V);
                shot("verticale");
                check(g.camera == 4 && g.r.cam.dir.y < -.99f, "Vue verticale");
                g.padKey(SDL_GAMEPAD_BUTTON_NORTH);
                check(g.camera == 0, "Retour de la vue verticale par Triangle");
            }
        }
        check(f.grounded && !f.crashed && !f.done && f.resting == expected, "Posé urbain");
        shot(name);
        check(glm::length(g.r.cam.eye - F(f.a.p)) > 1.f, "La caméra touche le sol");
        for (int i = 0; i < 240; ++i)
            f.tick({.5});
        check(!f.grounded && !f.crashed && f.a.p.y > surface.point.y + .25, "Redécollage urbain");
    };
    stop("toit", {24.862, 400, -153.873}, Site::Roof, .18);
    stop("parc", {120.335, 400, -62.7344}, Site::Terrain, .95);
    stop("quai", {91.5702, 400, -200.034}, Site::Deck, 3.10);
    g.hud = false;
    g.guide = false;
    g.camera = 1;
    g.f.a.p = {5310, 175, -326};
    g.f.a.q = glm::angleAxis(pi * .5, up) * glm::angleAxis(-.50, right);
    shot("est");
    g.f.a.p = {-1280, 1490, -4693};
    g.f.a.q = glm::angleAxis(-2.87, up) * glm::angleAxis(-.88, right);
    shot("plafond");
    g.f.a.p = {872, 22, -455};
    g.f.a.q = glm::angleAxis(-1.94, up) * glm::angleAxis(-1.47, right);
    g.f.flying = 0;
    shot("trafic");
    g.key(SDLK_L);
    g.r.scale = .85f;
    g.noteUntil = 0;
    shot("trafic-bleu");
    check(g.r.refl.w == int(g.r.scene.w * .75f), "Coût du miroir réduit à 85 %");
    g.key(SDLK_L);
    g.key(SDLK_L);
    g.r.scale = 1.f;
    g.noteUntil = 0;
    g.f.flying = 0.6;
    shot("trafic-suite");
    // Toggle in place to check identical FPV poses and the material fallback.
    auto compare = [&](std::string name, V p, double yaw, double pitch) {
        g.f.a.p = p;
        g.f.a.q = glm::angleAxis(yaw, up) * glm::angleAxis(pitch - .113, right);
        g.key(SDLK_Y);
        g.noteUntil = 0;
        check(!g.r.city.surfaces.enabled, "Anciennes textures");
        shot(name + "-simple");
        g.key(SDLK_Y);
        g.noteUntil = 0;
        check(g.r.city.surfaces.enabled, "Textures détaillées");
        shot(name);
    };
    compare("rue", {862, 8, -456.7}, 1.20, -.26);
    compare("feuillage", {21, 11, -102}, .49, -.09);
    compare("quartier", {5246, 53, -303}, 1.56, -.44);
    g.r.profile(1);
    shot("quartier-equilibre");
    // Approach Elizabeth Quay from the river at the actual Sport cruise speed.
    g.reset(true, false, -1, true);
    g.r.profile(2);
    g.hud = true;
    g.guide = false;
    g.camera = 1;
    g.f.env.breeze = false;
    g.f.c = Params{};
    g.f.health.fill(1.);
    g.f.a.p = {74, 2.7, 99};
    g.f.grounded = false;
    g.f.started = true;
    g.f.resting = Site::None;
    g.f.rpm.fill(g.f.c.maxRPM * sqrt(g.f.c.totalMass() * gravity / (4 * g.f.c.maxN)));
    g.key(SDLK_B);
    for (int i = 0; i < 7 * 480 + 144; ++i)
        g.f.tick({0, 0, 0, 1});
    check(g.f.mode == SPORT && !g.f.crashed && horiz(g.f.a.v) > 20., "Accélération Sport sur la Swan");
    g.noteUntil = 0;
    shot("sport-fpv");
    check(g.r.cam.dir.y > -.38f && g.r.cam.fov > 87, "Horizon FPV visible en Sport");
    g.camera = 0;
    shot("sport");
    g.key(SDLK_L);
    g.noteUntil = 0;
    shot("sport-bleu");
    g.key(SDLK_O);
    shot("photo-bleue");
    g.key(SDLK_O);
    check(g.r.cityLight == 2 && g.f.mode == SPORT && g.page == Page::Fly, "Retour de photo en Sport");
    g.home();
    check(!g.f.perth && g.r.quality == 1 && g.r.scale == .85f, "Retour Alpes");
    g.draw(w, h);
    check(glGetError() == GL_NO_ERROR, "Transition Perth vers Alpes");
}
// No state is saved, no gamepad commands are sent. The test only measures
// the rendered view and the swap, never the download, scene build or shader warmup.
inline void benchmarkPerth(int quality, int percent, bool metro = false, int lighting = 1, bool paris = false,
                           bool rivoli = false) {
    Window win;
    win.init(false);
    bool offscreen = std::string(SDL_GetCurrentVideoDriver()) == "offscreen";
    if (!offscreen) {
        check(SDL_SetWindowFullscreen(win.window, true), "Plein écran indisponible");
        SDL_SyncWindow(win.window);
    }
    SDL_GL_SetSwapInterval(0);
    Session g;
    g.init();
    g.r.profile(quality, percent);
    g.r.cityLight = lighting;
    g.reset(true, false, -1, true, paris);
    g.pacing.riverAuto = false;
    g.testing = true;
    g.guide = !rivoli;
    g.showFps = true;
    std::vector<double> ft, drawTimes;
    // The timer surrounds only GL rendering. The frame budget still includes swap and synchronization.
    GLint bits = 0;
    GLuint timer = 0;
    glGetQueryiv(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &bits);
    if (bits > 0)
        glGenQueries(1, &timer);
    auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::system_clock::now().time_since_epoch())
                     .count();
    std::string preview = (rivoli  ? "captures/rivoli-test-"
                           : paris ? "captures/paris-test-"
                                   : "captures/perth-test-") +
                          std::to_string(stamp) + ".png";
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(win.window, &w, &h);
    auto render = [&](double t, bool measure = false, bool screenshot = false) {
        if (rivoli)
            rivoliView(g, t);
        else if (paris)
            parisView(g, t);
        else if (metro) {
            // Deliberately accelerated camera, with no simulation or pilot input.
            g.timer = g.f.flying = t;
            g.camera = 1;
            g.f.started = true;
            g.f.grounded = false;
            g.f.a.p = quay + V(900. + 150. * t, 170. + 35. * sin(t * .31), -350.);
            g.f.a.v = V(150., 10.85 * cos(t * .31), 0.);
            g.f.a.q = glm::angleAxis(-pi * .5, up) * glm::angleAxis(-.58, right);
        } else
            quayView(g, t);
        if (measure && timer)
            glBeginQuery(GL_TIME_ELAPSED, timer);
        g.draw(w, h);
        if (measure && timer)
            glEndQuery(GL_TIME_ELAPSED);
        // Read the game framebuffer once during warm-up, outside all timed frames.
        if (screenshot) {
            capture(w, h, preview);
            std::cout << "Vue témoin • " << preview << std::endl;
        }
        check(glGetError() == GL_NO_ERROR, "Erreur OpenGL pendant la mesure");
        check(SDL_GL_SwapWindow(win.window), "Échec de présentation");
        glFinish();
        GLuint64 ns = 0;
        if (measure && timer)
            glGetQueryObjectui64v(timer, GL_QUERY_RESULT, &ns);
        return double(ns) * 1e-6;
    };
    auto warmUp = [&] {
        for (double t : {0., 7., 16., 24., 0.})
            render(t, false, t == 24.);
    };
    warmUp();
    std::cout << (paris ? "Paris" : "Perth") << " • 30 s de rendu à échelle fixe, cible 40 ms. Échap pour annuler." << std::endl;
    double elapsed = 0;
    bool paused = false;
    Uint64 previous = SDL_GetTicksNS();
    while (elapsed < 30.) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Test annulé, aucun rapport incomplet enregistré");
        }
        int width = 0, height = 0;
        SDL_GetWindowSizeInPixels(win.window, &width, &height);
        if (!offscreen &&
            (SDL_GetKeyboardFocus() != win.window ||
             (SDL_GetWindowFlags(win.window) & SDL_WINDOW_MINIMIZED) || width < 64 || height < 64)) {
            if (!paused)
                std::cerr << "Test suspendu. Reviens dans la fenêtre pour recommencer.\n";
            paused = true;
            SDL_Delay(50);
            continue;
        }
        if (paused || width != w || height != h) {
            w = width;
            h = height;
            elapsed = g.fps = 0;
            ft.clear();
            drawTimes.clear();
            ++g.benchRestarts;
            // The compositor can apply fullscreen after the first buffer swap.
            // Keep the preview and all warm-up views at the final measured size.
            warmUp();
            previous = SDL_GetTicksNS();
            paused = false;
            continue;
        }
        double gpuMs = render(elapsed, true);
        auto now = SDL_GetTicksNS();
        double ms = double(now - previous) * 1e-6;
        previous = now;
        if (ms <= 0.)
            continue;
        elapsed += ms * .001;
        ft.push_back(ms);
        if (timer)
            drawTimes.push_back(gpuMs);
        g.fps = ft.size() / elapsed;
    }
    check(!ft.empty(), "Mesure vide");
    if (timer)
        glDeleteQueries(1, &timer);
    metrics(ft, w, h, g, drawTimes, metro, rivoli);
}
} // namespace ik
