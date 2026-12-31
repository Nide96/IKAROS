#include "first_flight_study.hpp"
#include "screens.hpp"
#include "rcn3/bridge.hpp"
#include "ponts_test.hpp"
#include "hardware.hpp"
#include "launch_gl.hpp"
#include "frame_limit.hpp"
#include "flight_stats.hpp"
namespace ik {
struct Window {
    SDL_Window *window = nullptr;
    SDL_GLContext context = nullptr;
    void init(bool silent, bool fullscreen = false, bool hidden = false) {
        SDL_SetAppMetadata("IKAROS", nullptr, "io.github.Nide96.IKAROS");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_ENHANCED_REPORTS, "auto");
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
            throw std::runtime_error(SDL_GetError());
        if (!silent) {
            if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
                std::cerr << "Manette : " << SDL_GetError() << "\n";
            if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
                std::cerr << "Son : " << SDL_GetError() << "\n";
        }
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_Rect area{0, 0, 1620, 1010};
        SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
        int w = silent ? 960 : clamp(int(min(area.w * .83, area.h * 1.38)), 800, 1600);
        window =
            SDL_CreateWindow("IKAROS  /  The First Flight", w, w * 5 / 8,
                             SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                 (fullscreen ? SDL_WINDOW_FULLSCREEN : 0) | (hidden ? SDL_WINDOW_HIDDEN : 0));
        if (!window)
            throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window, 800, 500);
        context = SDL_GL_CreateContext(window);
        if (!context)
            throw std::runtime_error(SDL_GetError());
    }
    void requireBenchmarkGpu() const {
        if (!context || SDL_GL_GetCurrentContext() != context || SDL_GL_GetCurrentWindow() != window)
            throw std::runtime_error("Benchmark refusé • contexte OpenGL inactif");
        const auto *gpu = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
        const auto *vendor = reinterpret_cast<const char *>(glGetString(GL_VENDOR));
        if (!gpu || !*gpu || !vendor || !*vendor)
            throw std::runtime_error("Benchmark refusé • moteur OpenGL inconnu");
        std::cout << "Contrôle OpenGL • " << SDL_GetCurrentVideoDriver() << " • " << vendor << " • " << gpu
                  << std::endl;
        constexpr auto path = "local/benchmark-gpu.txt";
        std::string expected;
        if (std::filesystem::exists(path)) {
            std::ifstream input(path);
            if (!std::getline(input, expected) || expected.empty())
                throw std::runtime_error("Benchmark refusé • local/benchmark-gpu.txt invalide");
        }
        if (!benchmarkRendererAllowed(gpu, expected)) {
            if (softwareRenderer(gpu))
                throw std::runtime_error("Benchmark refusé • rendu logiciel");
            throw std::runtime_error("Benchmark refusé • ce test exige " + expected);
        }
    }
    ~Window() {
        if (context)
            SDL_GL_DestroyContext(context);
        if (window)
            SDL_DestroyWindow(window);
        SDL_Quit();
    }
};
void check(bool ok, const char *msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
// Real renderer sampled at 30 images per simulated second, independent of host speed.
void film() {
    constexpr int width = 1280, height = 800;
    Offscreen off;
    off.init(width, height);
    Session g;
    g.init();
    g.r.profile(2);
    std::vector<unsigned char> data(3 * width * height);
    float pcm[3200];
    std::ofstream audio(".work/flight.f32", std::ios::binary);
    std::FILE *pipe =
        popen("ffmpeg -v error -y -threads 3 -f rawvideo -pix_fmt rgb24 -s 1280x800 -framerate 30 -i pipe:0 "
              "-vf vflip -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p -threads 4 .work/video.mp4",
              "w");
    check(pipe && audio, "Export vidéo");
    for (int k = 0; k < 1020; k++) {
        if (k == 90)
            g.reset(false, true);
        int frame = k - 90;
        if (frame == 127 || frame == 414)
            g.camera = 1;
        if (frame == 280)
            g.camera = 2;
        if (frame == 542)
            g.camera = 0;
        if (frame == 691)
            g.camera = 2;
        if (frame == 763)
            g.camera = 0;
        if (frame == 280)
            g.hud = false;
        if (frame == 414)
            g.hud = true;
        g.tick(1. / 30, false);
        g.draw(width, height);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, data.data());
        check(std::fwrite(data.data(), 1, data.size(), pipe) == data.size(), "Flux ffmpeg");
        g.sound.synth(pcm, 1600, g.f, g.page == Page::Fly, g.camera == 1, .75 * min(1., (1019 - k) / 16.),
                      g.camera == 2 ? .4f * sinf(.29f * g.timer) : 0);
        audio.write(reinterpret_cast<char *>(pcm), sizeof(pcm));
        if (k % 120 == 0)
            std::cerr << k << "/1020\n";
    }
    check(pclose(pipe) == 0 && audio.flush() && g.f.done, "Encodage ou atterrissage");
}
void gallery(int w, int h) {
    Offscreen off;
    off.init(w, h);
    Session g;
    g.init();
    g.timer = 2.1;
    g.r.profile(2);
    auto shot = [&](const std::string &path) {
        g.draw(w, h);
        check(glGetError() == GL_NO_ERROR, "Erreur GL");
        capture(w, h, "captures/" + path + ".png");
        std::cout << "Capture " << path << " | terrain " << g.r.terrainTriangles[0] << " + miroir "
                  << g.r.terrainTriangles[1] << " triangles\n";
    };
    shot("01-menu");
    g.chosen = 4;
    g.select();
    g.subject = 4;
    shot("13-ecole");
    g.select();
    g.u.gas = .6;
    for (int k = 0; k < 110; k++)
        g.tick(1. / 60., false);
    shot("14-huit");
    g.home();
    g.open(Page::Help);
    shot("02-guide");
    g.escape();
    g.open(Page::Config);
    shot("03-reglages");
    g.escape();
    g.select();
    shot("04-depart");
    g.u.gas = .6;
    for (int i = 0; i < 60; i++)
        g.tick(1. / 60, false);
    check(!g.f.grounded && g.f.a.p.y > 4.5, "Décollage manuel");
    g.escape();
    shot("05-pause");
    g.key(SDLK_B);
    g.chosen = 2;
    g.select();
    bool one = false, two = false, three = false, land = false;
    for (int i = 0; i < 2500 && g.page == Page::Fly; i++) {
        g.tick(1. / 60, false);
        if (i == 203) {
            g.camera = 0;
            shot("06-poursuite");
            g.key(SDLK_F2);
            shot("15-telemetrie");
            g.key(SDLK_F2);
            one = true;
        }
        if (i == 432) {
            g.camera = 1;
            shot("07-fpv");
            two = true;
        }
        if (i == 700) {
            g.camera = 2;
            shot("08-cinema");
            three = true;
        }
        if (i == 1470) {
            g.autoFly = false;
            shot("16-atterrissage");
            g.autoFly = true;
        }
        if (i == 1320) {
            g.camera = 0;
            shot("09-approche");
            land = true;
        }
    }
    check(one && two && three && land && g.f.done && g.saved && g.page == Page::Result,
          "Échec du vol témoin");
    shot("10-bilan");
    g.key(SDLK_P);
    g.tick(9., false);
    shot("11-relecture");
    g.escape();
    g.key(SDLK_J);
    check(g.page == Page::Archive && g.archive.frames.size() > 2, "Blackbox");
    shot("17-blackbox");
    g.key(SDLK_P);
    g.tick(.2, false);
    shot("18-trajectoire");
    g.escape();
    g.escape();
    g.key(SDLK_B);
    g.key(SDLK_TAB);
    shot("19-atelier");
    g.escape();
    g.f.c = g.tuning;
    g.reset(false, true);
    g.showFps = true;
    g.pacing.detail = true;
    for (int k = 0; k < 480; k++)
        g.tick(1. / 60., false);
    g.solarTime = 4300;
    g.showFps = false;
    shot("20-jour");
    g.solarTime = 0;
    g.showFps = false;
    g.home();
    g.select();
    g.f.a.p = gate[0] + right * hoop + V(0., 0., .38);
    g.f.a.v = {1., 0., -15.};
    g.f.grounded = false;
    g.f.started = true;
    g.tick(.01, false);
    check(g.f.crashed && g.page == Page::Impact && g.collision(), "Collision");
    g.tick(.08, false);
    shot("32-impact");
    g.tick(g.log.sequenceLength(), false);
    check(g.page == Page::Result, "Bilan après collision");
    shot("12-collision");
    g.key(SDLK_R);
    check(!g.f.crashed && g.f.grounded, "Reset");
    g.reset(true);
    g.f.a.p = {17., 3.2, -79.};
    g.f.grounded = false;
    g.f.a.rpm = 9900;
    g.key(SDLK_F8);
    auto &camera = g.r.cam.photo;
    camera.angle = -.245f;
    camera.elevation = .115f;
    g.key(SDLK_V);
    shot("21-photo");
    g.key(SDLK_RETURN);
    check(g.captureRequested, "Déclencheur photo");
    shot("22-chalet");
    g.captureRequested = false;
    g.key(SDLK_V);
    camera.angle = -.61f;
    camera.elevation = .06f;
    g.key(SDLK_H);
    shot("23-rive");
    g.key(SDLK_O);
    g.reset(false, true);
    for (int k = 0; k < 203; k++)
        g.tick(1. / 60., false);
    g.r.profile(1);
    shot("24-equilibre");
    g.r.profile(0);
    shot("25-eco");
    g.r.profile(2);
    g.key(SDLK_O);
    g.key(SDLK_C);
    g.key(SDLK_V);
    g.key(SDLK_H);
    g.r.cam.photo.distance = .54f;
    g.r.cam.photo.angle = -.49f;
    shot("26-portrait");
    g.key(SDLK_V);
    g.r.cam.photo.angle = .008f;
    g.r.cam.photo.elevation = -.020f;
    shot("27-valdor");
    g.key(SDLK_O);
    g.reset(true);
    g.camera = 0;
    g.f.grounded = false;
    g.f.started = true;
    g.f.a.p = {-1.6, 4.7, -32.};
    g.f.a.v = {6, -2, -8.};
    g.f.a.q = glm::angleAxis(-.13, right) * glm::angleAxis(.16, ahead);
    g.f.select(ACRO);
    g.u.gas = -1;
    for (int k = 0; k < 180 && g.page == Page::Fly; k++)
        g.tick(1. / 60., false);
    check(g.page == Page::Splash && g.f.inWater(), "Contact avec le lac");
    shot("28-contact");
    g.key(SDLK_C);
    g.tick(g.log.water.lens + .01, false);
    shot("29-lentille");
    g.tick(.17, false);
    shot("30-immersion");
    g.key(SDLK_C);
    g.key(SDLK_C);
    g.r.profile(1);
    shot("31-gerbe");
    g.tick(.46, false);
    g.r.profile(0);
    shot("32-ondes");
    g.key(SDLK_C);
    g.tick(.72, false);
    shot("33-signal");
    g.tick(1., false);
    check(g.page == Page::Result && g.f.inWater(), "Bilan après immersion");
    shot("34-bilan-lac");
    g.key(SDLK_J);
    g.key(SDLK_P);
    g.tick(2 * (g.playback().duration() + .26), false);
    check(g.page == Page::Replay && g.immersion(), "Relecture après immersion");
    g.r.profile(2);
    shot("35-relecture-lac");
    std::cout << "Galerie et tests de parcours OK\n";
}
void event(Session &g, Window &win, const SDL_Event &e, bool quiet) {
    switch (e.type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        g.run = false;
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WINDOW_MINIMIZED:
        g.audioFocused = false;
        g.navigation.closeMap();
        if (g.sound.stream)
            g.sound.silence();
        // Wayland peut rendre le focus pendant la bascule plein écran.
        if (g.testing)
            g.benchBlur = true;
        else if (!quiet && g.page == Page::Fly)
            g.page = Page::Pause;
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        g.audioFocused = true;
        if (g.testing)
            g.benchBlur = false;
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (g.navigation.editing && e.text.text)
            g.navigation.input(e.text.text);
        break;
    case SDL_EVENT_KEY_DOWN:
        if (g.navigation.expanded) {
            if (!e.key.repeat || e.key.key == SDLK_BACKSPACE || e.key.key == SDLK_UP || e.key.key == SDLK_DOWN)
                g.key(e.key.key);
            break;
        }
        if (e.key.repeat)
            break;
        if (e.key.key == SDLK_M && (e.key.mod & SDL_KMOD_SHIFT)) {
            g.changeMusic();
            break;
        }
        if (e.key.key == SDLK_N && (e.key.mod & SDL_KMOD_SHIFT)) {
            g.nextTrack();
            break;
        }
        if (e.key.scancode == SDL_SCANCODE_F8) {
            g.key(SDLK_F8);
            break;
        }
        if (g.page != Page::Photo && (e.key.mod & SDL_KMOD_SHIFT) &&
            (e.key.scancode == SDL_SCANCODE_F9 || e.key.key == SDLK_F9 || e.key.key == SDLK_I)) {
            g.pacing.detail = !(g.showFps && g.pacing.detail);
            g.showFps = true;
            break;
        }
        if (e.key.scancode == SDL_SCANCODE_F10) {
            g.key(SDLK_F10);
            break;
        }
        // A physical function key can arrive without a matching layout keycode.
        if (e.key.scancode == SDL_SCANCODE_F9 || e.key.scancode == SDL_SCANCODE_F3)
            g.key(SDLK_F9);
        else
            g.key(e.key.key);
        break;
    case SDL_EVENT_JOYSTICK_ADDED:
    case SDL_EVENT_JOYSTICK_REMOVED:
    case SDL_EVENT_GAMEPAD_ADDED:
    case SDL_EVENT_GAMEPAD_REMOVED:
    case SDL_EVENT_GAMEPAD_REMAPPED:
        if (!quiet && g.radio.deviceEvent(e, g.adaptiveRequested))
            g.radioDisconnected();
        break;
    case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
    case SDL_EVENT_JOYSTICK_BUTTON_UP:
        if (!quiet)
            g.radio.switchButton(e.jbutton);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        if (g.radio.accepts(e.gbutton))
            g.padKey(SDL_GamepadButton(e.gbutton.button));
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (g.page == Page::Photo)
            g.r.cam.photo.orbit(
                0, 0, .15f * e.wheel.y * (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.f : 1.f));
        if (g.page == Page::Archive && e.wheel.y != 0)
            g.key(e.wheel.y > 0 ? SDLK_UP : SDLK_DOWN);
        break;
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        bool click = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (g.page == Page::Photo) {
            if (!click && (e.motion.state & SDL_BUTTON_LMASK))
                g.r.cam.photo.orbit(-e.motion.xrel * .006f, e.motion.yrel * .005f);
            break;
        }
        if (click && e.button.button != SDL_BUTTON_LEFT)
            break;
        int w = 1, h = 1;
        SDL_GetWindowSize(win.window, &w, &h);
        g.mouse((click ? e.button.x : e.motion.x) * g.ui.w / max(1, w),
                (click ? e.button.y : e.motion.y) * g.ui.h / max(1, h), click);
        break;
    }
    }
}
void checkFpsInputs(Session &g, Window &win) {
    auto press = [&](SDL_Keycode key, SDL_Scancode code, bool repeat = false) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = key;
        e.key.scancode = code;
        e.key.repeat = repeat;
        event(g, win, e, true);
    };
    check(!g.showFps, "Compteur masqué au lancement");
    press(SDLK_UNKNOWN, SDL_SCANCODE_F9);
    check(g.showFps, "F9 sans code logique");
    press(SDLK_F9, SDL_SCANCODE_F9, true);
    check(g.showFps, "F9 maintenue");
    press(SDLK_F9, SDL_SCANCODE_F9);
    check(!g.showFps, "F9 doit basculer une seule fois");
    press(SDLK_I, SDL_SCANCODE_I);
    check(g.showFps, "Lettre I");
    g.padKey(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    check(!g.showFps, "Clic R3");
    g.mouse(g.ui.w * .074f + 498, g.ui.h - 42, true);
    check(g.showFps, "Bouton FPS du menu");
    press(SDLK_UNKNOWN, SDL_SCANCODE_F3);
    check(!g.showFps, "F3 sans code logique");
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.scancode = SDL_SCANCODE_F9;
    e.key.mod = SDL_KMOD_SHIFT;
    event(g, win, e, true);
    check(g.showFps && g.pacing.detail, "Graphique Maj F9");
    press(SDLK_F9, SDL_SCANCODE_F9);
    press(SDLK_UNKNOWN, SDL_SCANCODE_F10);
    check(g.wantBench, "Lancement benchmark");
    g.wantBench = false;
    g.testing = true;
    g.page = Page::Fly;
    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    event(g, win, e, false);
    check(g.benchBlur && g.page == Page::Fly, "Le plein écran ne doit pas annuler le benchmark");
    e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    event(g, win, e, false);
    check(!g.benchBlur && g.page == Page::Fly, "Reprise de la mesure");
    g.testing = false;
    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    event(g, win, e, false);
    check(g.page == Page::Pause, "Pause du vol manuel par perte de focus");
    g.page = Page::Title;
    g.chosen = 2;
    g.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    check(g.autoFly && g.page == Page::Fly, "Croix lance la démonstration");
    g.checkButton(false);
    g.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    check(!g.autoFly && g.manual && g.log.assisted, "Croix reprend le pilotage");
    g.reset(false, true);
    g.checkButton(true);
    check(g.manual && !g.autoFly, "Croix détectée par état SDL");
    g.testing = true;
    g.reset(false, true);
    g.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    check(g.manual && g.benchTaken && !g.testing && !g.autoFly, "Prise en main sans fausse mesure");
    g.benchTaken = false;
    press(SDLK_UNKNOWN, SDL_SCANCODE_F8);
    check(g.page == Page::Photo, "Photo par F8 physique");
    float origin = g.r.cam.photo.angle;
    SDL_Event drag{};
    drag.type = SDL_EVENT_MOUSE_MOTION;
    drag.motion.state = SDL_BUTTON_LMASK;
    drag.motion.xrel = 47;
    event(g, win, drag, true);
    SDL_Event zoom{};
    zoom.type = SDL_EVENT_MOUSE_WHEEL;
    zoom.wheel.y = 1;
    event(g, win, zoom, true);
    check(g.r.cam.photo.distance < .78f && g.r.cam.photo.angle != origin, "Rotation et zoom de la photo");
    g.padKey(SDL_GAMEPAD_BUTTON_EAST);
    check(g.page == Page::Fly && g.manual, "Retour après cadrage");
    g.home();
}
void metrics(const std::vector<double> &frameTimes, int w, int h, const Session &g,
             const std::vector<double> &drawTimes = {}, bool metro = false, bool rivoli = false,
             const std::vector<Renderer::StreamStats> &stream = {}) {
    if (frameTimes.empty())
        return;
    auto sorted = frameTimes;
    std::sort(sorted.begin(), sorted.end());
    auto pct = [&](double v) { return sorted[(sorted.size() - 1) * v]; };
    std::ostringstream s;
    s << std::fixed << std::setprecision(3) << "Renderer = " << glGetString(GL_RENDERER)
      << "\nOpenGL = " << glGetString(GL_VERSION) << "\nIKAROS = 0.70.0-rc.1"
      << "\nVideo driver = " << SDL_GetCurrentVideoDriver() << "\nWindow = " << w << " x " << h
      << "\nInternal = " << g.r.scene.w << " x " << g.r.scene.h << "\nProfile = " << g.r.quality
      << "\nRestarts = " << g.benchRestarts << "\nFrames = " << sorted.size()
      << "\nMean FPS = " << 1000. * sorted.size() / std::accumulate(sorted.begin(), sorted.end(), 0.)
      << "\n1% low FPS = " << lowOne(sorted) << "\np50 ms = " << pct(.5) << "\np95 ms = " << pct(.95)
      << "\np99 ms = " << pct(.99) << "\nWorst ms = " << sorted.back() << "\nFrames >16.67 ms (%) = "
      << 100. * std::count_if(sorted.begin(), sorted.end(), [](double x) { return x > 1000. / 60; }) /
             sorted.size()
      << "\n";
    s << "Frames >33.33 ms = "
      << std::count_if(sorted.begin(), sorted.end(), [](double ms) { return ms > 1000. / 30; }) << "\n";
    if (!stream.empty()) {
        check(stream.size() == frameTimes.size(), "Mesures de chargement incomplètes");
        auto worst = std::max_element(frameTimes.begin(), frameTimes.end()) - frameTimes.begin();
        const auto &detail = stream[worst];
        s << "Worst frame index = " << worst
          << "\nStream + shadow submission at worst frame (wall ms) = " << detail.ms
          << "\nBlocks uploaded = " << detail.blocks << "\nTiles prefetched / synchronous = " << detail.ready
          << " / " << detail.decoded << "\nBlocks warmed / reused = " << detail.warmed << " / "
          << detail.reused << "\nLamp field refreshed = " << (detail.lamps ? "YES" : "NO")
          << "\nTiles copied on GPU = " << detail.tileCopies
          << "\nGeometry / tiles / shadows (wall ms) = " << detail.geometryMs << " / " << detail.tilesMs
          << " / " << detail.shadowsMs << "\n";
    }
    if (g.f.perth) {
        size_t late = std::count_if(sorted.begin(), sorted.end(), [](double ms) { return ms > 40.; });
        const auto &city = g.f.paris ? g.r.parisCity : g.r.city;
        s << "Materials = "
          << (g.r.quality && city.surfaces.enabled
                  ? (g.f.paris ? "Paris 0.11.1 (IKR1 + IKJ1 + IKF1)" : "Perth 0.5.0 (IKR1)")
                  : "Basic")
          << "\n";
        s << "Lighting = " << g.r.lighting(true) << "\n";
        s << "MSAA = " << (g.r.quality == 2 && g.r.scale >= .80f ? city.aa.samples : 0)
          << "\nTemporal AA = " << (g.r.temporal.active ? "on" : "off")
          << "\nTemporal history frames = " << g.r.temporal.accumulated
          << "\nReflection = " << g.r.refl.w << " x " << g.r.refl.h << "\n";
        int interval = -1;
        if (SDL_GL_GetSwapInterval(&interval))
            s << "Swap interval = " << interval << "\n";
        if (!drawTimes.empty()) {
            check(drawTimes.size() == frameTimes.size(), "Chronométrage GL incomplet");
            s << "Mean GL ms = " << std::accumulate(drawTimes.begin(), drawTimes.end(), 0.) / drawTimes.size()
              << "\nWorst GL ms = " << *std::max_element(drawTimes.begin(), drawTimes.end()) << "\n";
        }
        s << (rivoli ? "Map = Paris / Rivoli (IKF1)\nPath = 30 s westbound at 26 m/s, scripted rendering, "
                       "fixed scale\n"
              : g.f.paris ? "Map = Paris / Seine (IKP2)\nPath = 20 s Iena + 10 s Eiffel, scripted rendering, "
                            "fixed scale\n"
              : metro ? "Map = Perth / Metro (IKS1)\nPath = 30 s eastbound, 900 m to 5400 m, fixed scale\n"
                      : "Map = Perth / Elizabeth Quay (IKP1)\nPath = 22 s river + 8 s skyline, scripted "
                        "rendering, fixed scale\n")
          << "Frames >40 ms = " << late << " (" << 100. * late / sorted.size() << " %)\n"
          << "Minimum instantaneous FPS = " << 1000. / sorted.back() << "\n"
          << "All measured frames <=40 ms = " << (late ? "NO" : "YES") << "\n";
    }
    std::cout << s.str();
    auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::system_clock::now().time_since_epoch())
                     .count();
    std::string base = (rivoli      ? "runs/benchmark-rivoli-"
                        : g.f.paris ? "runs/benchmark-paris-"
                        : g.f.perth ? "runs/benchmark-perth-"
                                    : "runs/benchmark-") +
                       std::to_string(stamp);
    std::ofstream out(base + ".txt");
    out << s.str();
    std::ofstream csv(base + ".csv");
    csv << (drawTimes.empty() ? "frame,ms" : "frame,ms,gl_ms");
    if (!stream.empty())
        csv << ",stream_wall_ms,blocks_uploaded,tiles_prefetched,tiles_synchronous,blocks_warmed,"
               "blocks_reused,lamp_refresh,tiles_gpu,geometry_wall_ms,tiles_wall_ms,shadows_wall_ms";
    csv << "\n";
    for (size_t i = 0; i < frameTimes.size(); ++i) {
        csv << i << "," << frameTimes[i];
        if (!drawTimes.empty())
            csv << "," << drawTimes[i];
        if (!stream.empty())
            csv << "," << stream[i].ms << "," << stream[i].blocks << "," << stream[i].ready << ","
                << stream[i].decoded << "," << stream[i].warmed << "," << stream[i].reused << ","
                << stream[i].lamps << "," << stream[i].tileCopies << "," << stream[i].geometryMs << ","
                << stream[i].tilesMs << "," << stream[i].shadowsMs;
        csv << "\n";
    }
    check(out.flush().good() && csv.flush().good(), "Écriture du benchmark");
    std::cout << "Rapport • " << base << ".txt et .csv\n";
}
} // namespace ik
#include "paris_run.hpp"
#include "perth_run.hpp"
#include "ponts_gl.hpp"
namespace ik {
DisplayPlan devicePlan(bool deck, int quality, int percent) {
    const auto *screen = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    const auto *name = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    auto plan = displayPlan(name ? name : "", screen ? screen->w : 1280, screen ? screen->h : 800,
                            deck || onSteamDeck(), quality, percent);
    std::cout << "IKAROS 0.70.0-rc.1 • OpenGL • " << SDL_GetCurrentVideoDriver() << " • " << (name ? name : "?")
              << " • " << plan.reason << (plan.deck ? " / 16:10" : "") << " • profil " << plan.quality
              << " à " << plan.percent << " %";
    if (plan.highCityPercent)
        std::cout << " • villes 2 à " << plan.highCityPercent << " %";
    std::cout << std::endl;
    return plan;
}

// Check the installed executable through its actual resource and save paths.
void checkMaps(bool deck) {
    constexpr int width = 1280, height = 800;
    Offscreen off;
    off.init(width, height);
    Session g;
    g.init();
    g.radio.deckHost = deck;
    g.r.profile(1, 100);
    auto frame = [&](const char *name) {
        g.draw(width, height);
        check(glGetError() == GL_NO_ERROR, name);
        capture(width, height, std::string("captures/controle-") + name + ".png");
        std::cout << name << " • 1280 x 800 OK\n";
    };
    frame("menu");
    g.reset(true, false);
    frame("val");
    g.reset(true, false, -1, true, false);
    frame("perth");
    g.home();
    g.reset(true, false, -1, true, true);
    g.f.launchParis(16);
    frame("paris");
}

void interactive(bool smoke, bool bench, int quality, int percent, bool perth, bool paris, unsigned site,
                 bool deck, bool diagnostic, bool rivoli, const LaunchSettings *launch = nullptr) {
    Window win;
    bool loading = launch && startup::active();
    if (loading)
        startup::signal(startup::Stage::Device);
    win.init(smoke || diagnostic, launch && launch->fullscreen, loading);
    if (bench || (launch && std::filesystem::exists("local/benchmark-gpu.txt")))
        win.requireBenchmarkGpu();
    if (launch)
        study::note("opengl");
    const auto plan = devicePlan(deck, quality, percent);
    if (diagnostic)
        return;
    if (!smoke && !bench && (paris || (launch && launch->map == 0 && !launch->activity)))
        parisTraffic(SDL_GetPerformanceCounter() / 1009);
    if (loading)
        startup::signal(startup::Stage::Map);
    Session g;
    g.init();
    g.autoReviewEnabled = !smoke && !bench;
    g.radio.deckHost = plan.deck;
    g.fullscreen = plan.deck && !smoke;
    if (plan.deck && quality < 0 && !std::filesystem::exists("local/atelier.cfg"))
        g.pacing.automatic = true;
    g.preferHighPerth = plan.highCityPercent > 0;
    const auto *gpu = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    g.pacing.city60 = g.preferHighPerth || (!plan.deck && quality == 2 && gpu && !softwareRenderer(gpu));
    if (g.preferHighPerth)
        g.cityPercent = plan.highCityPercent;
    g.r.profile(plan.quality, plan.percent);
    g.pacing.ceiling = g.r.scale;
    bool waiting = false;
    bool fromMenu = false, prevFull = false, prevAuto = false;
    World previousWeather;
    float prevScale = g.r.scale;
    if (!smoke) {
        g.clock.start();
        if (SDL_WasInit(SDL_INIT_AUDIO))
            g.sound.init();
        g.radio.scan();
    }
    if (loading)
        startup::signal(startup::Stage::Terrain);
    if (launch)
        launchOpenGL(g, *launch);
    else if (rivoli)
        g.startRivoli();
    else if (perth || paris)
        g.reset(true, false, -1, true, paris);
    if (paris && site)
        g.f.launchParis(site);
    // ParisMoment in the GL renderer uses the standard animation set.
    std::cout << "OpenGL • " << (g.f.paris ? "Paris" : g.f.perth ? "Perth" : "Val d’Or")
              << tr(" • Trafic dynamique ", " • Dynamic traffic ")
              << (ParisMoment{}.dynamic ? tr("actif", "on") : tr("inactif", "off"));
    if (g.f.rush.active)
        std::cout << " • " << g.f.rush.route().key;
    std::cout << std::endl;
    if (loading) {
        startup::signal(startup::Stage::Frame);
        check(SDL_ShowWindow(win.window), SDL_GetError());
    }
    bool full = (SDL_GetWindowFlags(win.window) & SDL_WINDOW_FULLSCREEN) != 0;
    const int syncInterval = launch ? launch->vsync : 1;
    const int maxFps = launch ? launch->maxFps : 0;
    if (maxFps)
        std::cout << "IKAROS • OpenGL" << tr(" • FPS max ", " • Max FPS ") << maxFps << std::endl;
    SDL_GL_SetSwapInterval(bench || smoke ? 0 : syncInterval);
    if (bench) {
        g.testing = true;
        g.fullscreen = true;
        g.f.c = Params{};
        g.reset(false, true);
    }
    std::vector<double> ft;
    double elapsed = 0, monitor = 0;
    int samples = 0;
    Uint64 now = SDL_GetTicksNS();
    int i = 0, w = 0, h = 0;
    flight_stats::Recorder journal;
    rcn3::Bridge dji(!smoke && !bench && rcn3::Bridge::requested());
    while (g.run) {
        dji.tick();
        Uint64 n = SDL_GetTicksNS();
        double raw = (n - now) * 1e-9;
        now = n;
        double dt = smoke ? 1. / 60. : min(.2, raw);
        elapsed += raw;
        monitor += raw;
        if (i > 0)
            samples++;
        if (monitor >= .65) {
            g.fps = samples / monitor;
            samples = 0;
            monitor = 0;
        }
        // OpenGL consumes the physics thread here. Replays use a separate pose
        // and must never add their trajectory to the passport.
        const bool manual = !smoke && !bench && !g.testing && !g.autoFly && g.page == Page::Fly;
        const flight_stats::Recorder::Counters before(g.f);
        g.sync();
        if (manual)
            journal.observe(before, g.f);
        if (i > 0)
            g.pacing.sample(raw * 1000., g.page == Page::Fly && !bench, g.r.scale, g.f.perth,
                            g.r.quality == 2 && (g.r.cityLight || g.r.scale > 1.001f));

        if (smoke) {
            constexpr SDL_Keycode seq[] = {0,           SDLK_RETURN, SDLK_C,      SDLK_F,  SDLK_ESCAPE,
                                           SDLK_K,      SDLK_RIGHT,  SDLK_ESCAPE, SDLK_B,  SDLK_F1,
                                           SDLK_ESCAPE, SDLK_DOWN,   SDLK_RETURN, SDLK_F9, SDLK_F9,
                                           SDLK_F3,     SDLK_F9,     SDLK_X,      SDLK_B,  SDLK_ESCAPE};
            if (i >= int(std::size(seq)))
                break;
            if (seq[i]) {
                SDL_Event e{};
                e.type = SDL_EVENT_KEY_DOWN;
                e.key.key = seq[i];
                SDL_PushEvent(&e);
            }
        }
        SDL_Event e;
        while (!g.returningToLauncher() && SDL_PollEvent(&e)) {
            const bool editing = g.navigation.editing;
            event(g, win, e, smoke);
            if (editing != g.navigation.editing)
                nav::mapTextInput(win.window, g.navigation.editing);
        }
        if (!g.run || g.returningToLauncher())
            break;
        if (bench && g.benchTaken) {
            g.benchTaken = false;
            bench = waiting = false;
            if (fromMenu) {
                g.pacing.automatic = prevAuto;
                g.r.scale = prevScale;
            }
            fromMenu = false;
            ft.clear();
            g.pacing.reset();
            SDL_GL_SetSwapInterval(syncInterval);
            std::cout << "Benchmark arrêté à la demande du pilote. Vol manuel, hors classement." << std::endl;
        }
        if (g.wantBench && !bench) {
            g.wantBench = false;
            try {
                win.requireBenchmarkGpu();
            } catch (const std::runtime_error &e) {
                std::cerr << e.what() << '\n';
                g.flash(e.what());
                continue;
            }
            prevAuto = g.pacing.automatic;
            prevFull = full;
            prevScale = g.r.scale;
            g.pacing.automatic = false;
            g.fullscreen = true;
            SDL_GL_SetSwapInterval(0);
            fromMenu = bench = g.testing = true;
            g.benchRestarts = 0;
            g.benchBlur = waiting = false;
            elapsed = 0;
            ft.clear();
            previousWeather = g.f.env;
            g.f.env = World{};
            g.reset(false, true);
        }
        if (g.fullscreen != full) {
            full = g.fullscreen;
            if (!SDL_SetWindowFullscreen(win.window, full)) {
                g.fullscreen = full = !full;
                g.flash("Plein écran indisponible");
            }
        }
        SDL_GetWindowSizeInPixels(win.window, &w, &h);
        if (w < 32 || h < 32) {
            SDL_Delay(33);
            continue;
        }
        if (bench && g.page == Page::Fly) {
            if (g.benchBlur && SDL_GetKeyboardFocus() == win.window &&
                !(SDL_GetWindowFlags(win.window) & SDL_WINDOW_MINIMIZED))
                g.benchBlur = false;
            if (g.benchBlur) {
                if (!waiting)
                    std::cerr
                        << "Benchmark en attente du premier plan. Revenir sur IKAROS pour recommencer.\n";
                waiting = true;
                elapsed = 0;
            } else if (waiting) {
                win.requireBenchmarkGpu();
                waiting = false;
                ++g.benchRestarts;
                elapsed = 0;
                ft.clear();
                g.reset(false, true);
                std::cerr << "Focus rétabli. Nouveau départ de la mesure.\n";
            } else if (elapsed > 2 && i > 1)
                ft.push_back(raw * 1000.);
        }
        g.tick(dt, !smoke);
        if (manual && (g.page != Page::Fly || g.autoFly || bench))
            journal.flush();
        g.draw(w, h);
        if (g.captureRequested) {
            g.captureRequested = false;
            capture(w, h, "captures/vol-" + std::to_string(n) + ".png");
            g.flash("Capture enregistrée");
        }
        check(SDL_GL_SwapWindow(win.window), SDL_GetError());
        if (loading) {
            startup::signal(startup::Stage::Ready);
            loading = false;
        }
        if (smoke) {
            check(glGetError() == GL_NO_ERROR, "Erreur OpenGL");
            if (i == 0)
                checkFpsInputs(g, win);
            if (i == 2)
                check(g.camera == 1, "FPV");
            if (i == 5)
                check(g.page == Page::Config, "Réglages");
            if (i == 12)
                check(g.f.freeFly, "Vol libre");
            if (i >= 12 && i <= 16)
                check(g.showFps == (i == 13 || i == 15), "Affichage FPS via F9 et F3");
        }
        if (bench && waiting)
            SDL_Delay(30);
        if (bench && !g.benchTaken && (elapsed > 75 || g.page != Page::Fly)) {
            bool valid = g.f.done && !ft.empty() && g.page == Page::Result;
            if (valid)
                metrics(ft, w, h, g);
            if (!valid) {
                std::string cause = g.page == Page::Pause ? "annulation par touche ou manette"
                                    : g.f.crashed         ? g.f.cause
                                    : elapsed > 75        ? "délai dépassé"
                                                          : "aucune trame mesurable";
                std::cerr << "Benchmark • " << cause << " • " << g.f.flying << " s, " << g.f.passed
                          << "/3 anneaux, " << ft.size() << " images\n";
            }
            if (!fromMenu) {
                if (!valid)
                    throw std::runtime_error("Aucune mesure validée");
                break;
            }
            g.home();
            waiting = g.benchBlur = false;
            g.f.env = previousWeather;
            g.fullscreen = prevFull;
            g.r.scale = prevScale;
            g.pacing.automatic = prevAuto;
            g.pacing.reset();
            bench = fromMenu = g.testing = false;
            SDL_GL_SetSwapInterval(syncInterval);
            g.flash(valid ? fmt("%.1f FPS   /   1 %% bas %.1f",
                                1000. * ft.size() / std::accumulate(ft.begin(), ft.end(), 0.), lowOne(ft))
                          : "Mesure interrompue");
        }
        if (!bench && !smoke && g.page != Page::Fly && g.page != Page::Replay && !inSequence(g.page)) {
            auto used = (SDL_GetTicksNS() - n) * 1e-9;
            if (used < .029)
                SDL_Delay(Uint32((.029 - used) * 1000.));
        } else if (!bench && !smoke)
            limitFrame(maxFps, n);
        i++;
    }
    if (smoke) {
        check(i == 19, "Séquence SDL");
        std::cout << "SDL window, event handling, free flight and FPS toggle (F9/F3/I/R3/menu) OK\n";
    } else if (!bench) {
        g.clock.send(g.f, g.school, g.u, g.autoFly, false);
        const flight_stats::Recorder::Counters before(g.f);
        g.sync();
        if (!g.testing && !g.autoFly && g.page == Page::Fly)
            journal.observe(before, g.f);
        g.record();
    }
    journal.flush();
    g.radio.close();
    g.sound.close();
}
} // namespace ik
int main(int argc, char **argv) {
    try {
        const bool deck = argc > 1 && std::string_view(argv[1]) == "--deck";
        if (deck) {
            ++argv;
            --argc;
        }
        std::string cmd = argc > 1 ? argv[1] : "";
        if (cmd == "--ponts-test" && !deck && argc == 2) {
            ik::bridgeOpenGL();
            return 0;
        }
        if (cmd == "--configured" || cmd == "--fallback-gl") {
            auto s = ik::LaunchSettings::load();
            ik::english = s.language == 1;
            // Tools are a one-off visit. Keep the saved flight and renderer intact.
            if (cmd == "--configured" && argc == 3 && argv[2][0] >= '5' && argv[2][0] <= '9' &&
                argv[2][1] == '\0') {
                s.renderer = s.engine = ik::LaunchSettings::gl;
                s.activity = argv[2][0] - '0';
                s.normalize();
            } else {
                if (argc == 3) {
                    // The launcher resolves this one-off renderer independently
                    // of a saved plan which may require Vulkan or OpenGL.
                    s.engine = cmd == "--fallback-gl" ? ik::LaunchSettings::vulkan : ik::LaunchSettings::gl;
                    s = s.firstFlight(ik::LaunchSettings::parseIntro(argv[2]));
                }
                if ((argc != 2 && argc != 3) ||
                    (cmd == "--fallback-gl" ? !s.canFallbackGL() : s.engine != ik::LaunchSettings::gl))
                    throw std::runtime_error(
                        ik::tr("Configuration OpenGL invalide", "Invalid OpenGL configuration"));
            }
            // TemporalAA reads its switch while creating the shaders. Set it
            // before starting SDL or any worker threads in this process.
            if (SDL_setenv_unsafe("IKAROS_TAA", s.taa ? "1" : "0", 1) != 0)
                throw std::runtime_error(SDL_GetError());
            ik::interactive(false, false, s.glQuality == 3 ? -1 : s.glQuality, s.scale, false, false, 0,
                            deck, false, false, &s);
        } else if (cmd == "--check-maps")
            ik::checkMaps(deck);
        else if (cmd == "--film") {
            std::filesystem::create_directories(".work");
            ik::film();
        } else if (cmd == "--benchmark-rivoli" || cmd == "--benchmark-paris" || cmd == "--benchmark-perth" ||
                   cmd == "--benchmark-metro") {
            ik::benchmarkPerth(
                argc > 2 ? std::clamp(std::atoi(argv[2]), 0, 2) : 2,
                argc > 3 ? std::clamp(std::atoi(argv[3]), 50, 125) : 0, cmd == "--benchmark-metro",
                argc > 4 ? std::clamp(std::atoi(argv[4]), 0, 2) : 1,
                cmd == "--benchmark-paris" || cmd == "--benchmark-rivoli", cmd == "--benchmark-rivoli");
        } else if (cmd == "--paris-gallery" || cmd == "--facades-gallery") {
            ik::parisGallery(argc > 2 ? std::clamp(std::atoi(argv[2]), 800, 2560) : 1280,
                             cmd == "--facades-gallery");
        } else if (cmd == "--perth-gallery" || cmd == "--light-gallery") {
            ik::perthGallery(argc > 2 ? std::clamp(std::atoi(argv[2]), 800, 2560) : 1280,
                             cmd == "--light-gallery");
        } else if (cmd == "--gallery") {
            int w = argc > 2 ? std::clamp(std::atoi(argv[2]), 800, 2560) : 1280;
            ik::gallery(w, w * 5 / 8);
        } else if (cmd == "--help")
            std::cout
                << "ikaros [--deck] [--configured | --fallback-gl | --diagnostic | --check-maps | "
                   "--rivoli [0-2] [50-125] | "
                   "--paris [0-2] [50-125] [site 1-"
                << ik::parisSites.size()
                << "] | --paris-gallery [largeur] | "
                   "--facades-gallery [largeur] | --benchmark-rivoli [0-2] [50-125] [0-2] | "
                   "--benchmark-paris [0-2] "
                   "[50-125] [0-2] | --perth [0-2] [50-125] | --benchmark-perth [0-2] [50-125] [0-2] | "
                   "--benchmark-metro [0-2] [50-125] [0-2] | --light-gallery [largeur] | --perth-gallery "
                   "[largeur] | --smoke | --film | --gallery [largeur] | --benchmark [0-2] [50-125] | "
                   "--profile [0-2] [50-125]]\n";
        else
            ik::interactive(cmd == "--smoke", cmd == "--benchmark",
                            argc > 2 ? std::clamp(std::atoi(argv[2]), 0, 2)
                                     : (cmd.empty() || cmd == "--perth" || cmd == "--paris" ||
                                                cmd == "--rivoli" || cmd == "--diagnostic"
                                            ? -1
                                            : 1),
                            argc > 3 ? std::clamp(std::atoi(argv[3]), 50, 125) : 0, cmd == "--perth",
                            cmd == "--paris",
                            cmd == "--paris" && argc > 4
                                ? std::clamp(std::atoi(argv[4]), 1, int(ik::parisSites.size())) - 1
                                : 0,
                            deck, cmd == "--diagnostic", cmd == "--rivoli");
    } catch (const std::exception &e) {
        std::cerr << "IKAROS: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
