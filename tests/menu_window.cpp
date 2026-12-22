#include "menu/application.hpp"
using namespace ik::menu;

static void check(bool valid, const char *label) {
    if (!valid)
        throw std::runtime_error(label);
}

static void snapshot(Artwork &art, const fs::path &dir, int tab) {
    Settings s;
    if (tab == Audio) {
        s.language = 1;
        s.mode = 4;
        s.track = 5;
        s.map = 1;
    }
    Model m(s, true);
    m.switchTab(tab);
    Canvas c{art, 1280, 800};
    View view{m, c};
    view.draw();
    c.save(dir / (tab == Audio ? "audio.png" : "vol.png"));
}

static void fpvSnapshots(Artwork &art, const fs::path &dir) {
    auto draw = [&](const char *name, int profile, int page, int lang, int width, int height) {
        Settings s;
        s.fpvProfile = profile;
        s.fpvPage = page;
        s.language = lang;
        s.map = page == Settings::Air ? 2 : lang;
        if (profile != Settings::Original)
            s.mode = ik::ACRO;
        Model m(s, true);
        m.switchTab(Physics);
        Canvas c{art, width, height};
        View view{m, c};
        view.draw();
        c.save(dir / name);
    };
    draw("physique.png", Settings::Original, Settings::Motors, 0, 1280, 800);
    draw("moteurs.png", Settings::Expert, Settings::Motors, 0, 1280, 800);
    draw("pid.png", Settings::Expert, Settings::Gains, 0, 1280, 800);
    draw("aero.png", Settings::Expert, Settings::Air, 0, 1280, 800);
    draw("aero-en.png", Settings::Expert, Settings::Air, 1, 960, 540);
    draw("racing.png", Settings::Racing, Settings::Motors, 1, 1280, 800);
}

static void simulate(const fs::path &captures) {
    check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE), "dummy video");
    check(SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE), "dummy audio");
    check(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE), "dummy renderer");
    Window app(Settings{}, true);
    app.paint();
    check(app.renderer && app.texture && SDL_GetRenderer(app.window) == app.renderer, "menu presentation");
    SDL_Event reset{};
    reset.type = SDL_EVENT_RENDER_DEVICE_RESET;
    app.event(reset);
    check(app.dirty && !app.texture, "invalidate texture on reset");
    app.paint();
    check(app.texture, "recreate texture after reset");
    check(std::string_view(SDL_GetCurrentVideoDriver()) == "dummy", "no GPU");
    SDL_Event toggle{};
    toggle.type = SDL_EVENT_KEY_DOWN;
    toggle.key.key = SDLK_F11;
    app.event(toggle);
    check(app.m.s.fullscreen && SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN,
          "fullscreen launcher on F11");
    toggle.key.repeat = true;
    app.event(toggle);
    check(app.m.s.fullscreen, "ignore held F11");
    toggle.key.repeat = false;
    app.event(toggle);
    check(!app.m.s.fullscreen && !(SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN),
          "return to windowed launcher");
    for (auto &picture : app.art.photo)
        check(!picture.rgb.empty(), "missing photo");
    if (!captures.empty()) {
        fs::create_directories(captures);
        snapshot(app.art, captures, FlightPlan);
        snapshot(app.art, captures, Audio);
        for (int city : {0, 1}) {
            Settings plan;
            plan.map = city;
            Controls controls(plan, true);
            controls.key(SDLK_M);
            for (int zoom : {0, 1, 2}) {
                auto &m = controls.m;
                m.s.language = zoom == 2;
                m.rebuild();
                if (zoom)
                    m.popup = city ? 2 : 9;
                m.zoomBy(zoom);
                Canvas canvas(app.art, zoom == 2 ? 960 : 1280, zoom == 2 ? 540 : 800);
                View chart(m, canvas);
                chart.pad = zoom == 2;
                chart.draw();
                canvas.save(captures / ((city ? "perth-" : "paris-") + std::to_string(zoom) + ".png"));
            }
        }
        for (const auto &trial : ik::cityTrials) {
            Settings plan;
            plan.map = trial.map;
            plan.site = trial.site;
            Controls controls(plan, true);
            Canvas canvas(app.art, 1280, 800);
            controls.key(SDLK_M);
            View chart(controls.m, canvas);
            chart.draw();
            canvas.save(captures / (std::string(trial.key) + "-map.png"));
            controls.key(SDLK_X);
            check(controls.m.s.activity == 3 && controls.m.s.departure() == trial.site, "Map to time trial");
            View profile(controls.m, canvas);
            profile.draw();
            canvas.save(captures / (std::string(trial.key) + ".png"));
        }
        fpvSnapshots(app.art, captures);
        Settings lake;
        lake.map = 2;
        lake.activity = 4;
        lake.camera = 0;
        Model course(lake, true);
        Canvas small(app.art, 960, 540);
        View pad(course, small);
        pad.pad = pad.sony = true;
        pad.draw();
        small.save(captures / "lac.png");
        Settings perth;
        perth.map = 1;
        perth.language = 1;
        Model englishPlan(perth, true);
        englishPlan.preset(1);
        Canvas screen(app.art, 1280, 800);
        View sport(englishPlan, screen);
        sport.draw();
        screen.save(captures / "flight.png");
        app.m.rebuild();
    }
    check(SDL_SetWindowSize(app.window, 960, 540), "resize");
    app.paint();
    check(app.texture && app.texture->w == 960 && app.texture->h == 540, "resized menu texture");
    auto hit = [&](Target kind, int index) {
        app.paint();
        for (const auto &h : app.hits)
            if (h.kind == kind && h.index == index) {
                SDL_Event e{};
                e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                e.button.button = SDL_BUTTON_LEFT;
                e.button.x = (h.rect.x + h.rect.w * (kind == RowBody ? .1f : .5f)) / app.ux;
                e.button.y = (h.rect.y + h.rect.h / 2) / app.uy;
                app.event(e);
                return;
            }
        throw std::runtime_error("hit target " + std::to_string(int(kind)) + " item " +
                                 std::to_string(index));
    };
    SDL_Event number{};
    number.type = SDL_EVENT_KEY_DOWN;
    number.key.scancode = SDL_SCANCODE_2;
    number.key.key = 0x00e9;
    app.event(number);
    check(app.m.s.mode == 4 && app.result == Stay, "French number row preset");
    hit(SetPreset, 0);
    hit(SetLang, 1);
    hit(SetEngine, 0);
    hit(RowBody, 4);
    hit(Pick, 11);
    check(app.m.s.language == 1 && app.m.s.engine == 0 && app.m.s.site == 11, "scaled clicks");
    hit(OpenChart, 0);
    check(app.m.chartOpen(), "Scaled map button");
    app.paint();
    auto tower = std::find_if(app.hits.begin(), app.hits.end(),
                              [](auto &h) { return h.kind == Marker && h.index == 2; });
    check(tower != app.hits.end(), "Eiffel pin");
    SDL_Event hover{};
    hover.type = SDL_EVENT_MOUSE_MOTION;
    hover.motion.x = (tower->rect.x + 15) / app.ux;
    hover.motion.y = (tower->rect.y + 15) / app.uy;
    app.event(hover);
    check(app.m.popup == 2 && app.m.s.site == 11 && app.dirty, "Hover previews only");
    SDL_Event mapWheel{};
    mapWheel.type = SDL_EVENT_MOUSE_WHEEL;
    mapWheel.wheel.mouse_x = hover.motion.x;
    mapWheel.wheel.mouse_y = hover.motion.y;
    mapWheel.wheel.y = 1;
    app.event(mapWheel);
    check(app.m.zoom == 1 && app.m.chartAnchor == 2 && app.m.s.site == 11, "Wheel centres the preview pin");
    mapWheel.wheel.direction = SDL_MOUSEWHEEL_FLIPPED;
    app.event(mapWheel);
    check(!app.m.zoom, "Natural scrolling");
    hit(ChartCity, 1);
    check(app.m.chartMap == 1 && !app.m.s.map, "Switch only the preview");
    app.event(hover);
    check(app.m.popup == app.m.s.perthSite, "Do not hover a stale pin from the other city");
    hit(ChartCity, 0);
    hit(Zoom, 1);
    check(app.m.zoom == 1, "Zoom button");
    hit(Zoom, -1);
    hit(Marker, 19);
    check(app.m.popup < 0 && app.m.s.site == 19 && app.result == Stay, "Scaled Paris marker");
    hit(SetMap, 1);
    hit(OpenChart, 0);
    hit(Marker, 3);
    check(!app.m.chartOpen() && app.m.s.site == 3 && app.result == Stay, "Scaled Perth marker");
    hit(SetMap, 0);
    check(app.m.s.site == 19, "Restore Paris departure");
    hit(OpenChart, 0);
    hit(Marker, 11);
    hit(SetTab, Audio);
    hit(Scale, 1);
    check(app.m.s.volume == 50, "slider midpoint");
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.x = 900;
    app.event(e);
    check(app.m.s.volume == 100, "slider clamp");
    e.type = SDL_EVENT_MOUSE_BUTTON_UP;
    app.event(e);
    e = {};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = SDLK_LEFT;
    app.event(e);
    check(app.m.s.volume == 95 && app.mouseX < 0, "keyboard navigation hides hover");
    auto wheel = [&](int row, SDL_MouseWheelDirection direction) {
        app.paint();
        for (const auto &h : app.hits)
            if (h.kind == Scale && h.index == row) {
                SDL_Event scroll{};
                scroll.type = SDL_EVENT_MOUSE_WHEEL;
                scroll.wheel.y = 1;
                scroll.wheel.direction = direction;
                scroll.wheel.mouse_x = (h.rect.x + h.rect.w / 2) / app.ux;
                scroll.wheel.mouse_y = (h.rect.y + h.rect.h / 2) / app.uy;
                app.event(scroll);
                return;
            }
        throw std::runtime_error("missing slider for wheel");
    };
    wheel(3, SDL_MOUSEWHEEL_NORMAL);
    check(app.m.s.musicVolume == 80 && app.m.s.volume == 95, "wheel works without mouse motion");
    wheel(1, SDL_MOUSEWHEEL_FLIPPED);
    check(app.m.s.musicVolume == 80 && app.m.s.volume == 90, "wheel follows event coordinates and direction");
    hit(RowBody, 5);
    check(app.m.playing, "preview");
    SDL_VirtualJoystickDesc pad;
    SDL_INIT_INTERFACE(&pad);
    pad.name = "IKAROS Test Pad";
    pad.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    pad.naxes = 6;
    pad.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&pad);
    check(id != 0, "virtual gamepad");
    auto pump = [&]() {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            app.event(event);
    };
    pump();
    check(app.controller, "gamepad hotplug");
    if (SDL_GetGamepadID(app.controller) == id) {
        check(app.padHints, "new controller selects pad hints");
        check(!app.identity.dualSense && !app.identity.xbox,
              "generic pad uses the same prompts as in flight");
        const auto deck = ik::identifyGamepad(app.controller, true);
        check(deck.deckPad && deck.xbox, "Steam Input on Deck uses Xbox prompts");
        auto *joystick = SDL_GetGamepadJoystick(app.controller);
        check(SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true), "shoulder");
        SDL_UpdateJoysticks();
        pump();
        check(app.m.tab == Input && !app.preview.stream, "shoulder changes tab and stops audio");
        e = {};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = SDLK_DOWN;
        app.event(e);
        check(!app.padHints && app.controller && app.m.row == 0, "keyboard hints with pad connected");
        auto axis = [&](Sint16 value) {
            SDL_Event motion{};
            motion.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
            motion.gaxis.which = id;
            motion.gaxis.axis = SDL_GAMEPAD_AXIS_LEFTY;
            motion.gaxis.value = value;
            app.event(motion);
        };
        axis(4000);
        check(!app.padHints && app.m.row == 0, "stick drift does not steal hints");
        axis(25000);
        const int next = app.m.row;
        axis(27000);
        check(app.padHints && next > 0 && app.m.row == next, "pad hints and one move per tilt");
        axis(-25000);
        check(app.m.row == 0, "fast stick reversal without a neutral sample");
        hit(SetTab, Input);
        check(!app.padHints && app.controller, "mouse restores keyboard hints without disconnecting the pad");
    }
    check(SDL_DetachVirtualJoystick(id), "detach");
    pump();
    check(!app.controller || SDL_GetGamepadID(app.controller) != id, "released gamepad");
    check(app.controller || !app.padHints, "keyboard hints after disconnect");
    auto verifyPad = [&](Uint16 vendor, Uint16 product, bool sony) {
        pad.vendor_id = vendor;
        pad.product_id = product;
        const auto device = SDL_AttachVirtualJoystick(&pad);
        check(device != 0, "virtual controller identity");
        pump();
        if (app.controller && SDL_GetGamepadID(app.controller) == device)
            check(app.padHints && app.identity.dualSense == sony && app.identity.xbox != sony,
                  "controller identity refreshed on reconnect");
        check(SDL_DetachVirtualJoystick(device), "detach test controller");
        pump();
    };
    verifyPad(0x045e, 0x02ea, false);
    verifyPad(0x054c, 0x0ce6, true);
    e = {};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = SDLK_SPACE;
    check(SDL_PushEvent(&e) && app.run() == Launch, "window event loop");
}

// The subprocess is this test itself under one of the game binary names.
// No graphics backend can start even when testing the renderer dispatch.
static int child(int argc, char **argv) {
    const fs::path binary = argv[0];
    if (!fs::is_symlink(binary) || !fs::equivalent(binary.parent_path(), fs::current_path()))
        return 2;
    std::string args = binary.filename().string();
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]).find(' ') != std::string_view::npos)
            return 2;
        args += " " + std::string(argv[i]);
    }
    std::ofstream("calls", std::ios::app) << args << '\n';
    int vk, gl;
    if (!(std::ifstream("exit-codes") >> vk >> gl))
        return 2;
    if (binary.filename() == "ikaros_gpu") {
        if (!vk) {
            const auto flight = Settings::load();
            if (fs::exists("second-launcher")) {
                auto other = flight;
                other.volume = 16;
                if (!other.save())
                    return 2;
            }
            if (!flight.rememberCamera(Settings::topDown))
                return 2;
        }
        return vk;
    }
    if (args.ends_with("--fallback-gl")) {
        const auto s = Settings::load();
        if (s.renderer != Settings::automatic || s.engine != Settings::vulkan ||
            s.camera != Settings::topDown)
            return 2;
    }
    return gl;
}

int main(int argc, char **argv) try {
    const auto binary = fs::path(argv[0]).filename();
    if (binary == "ikaros" || binary == "ikaros_gpu")
        return child(argc, argv);
    simulate(argc == 2 ? argv[1] : "");
    auto name = (fs::temp_directory_path() / "ikaros launcher-XXXXXX").string();
    check(mkdtemp(name.data()), "temporary directory");
    const fs::path dir(name);
    auto self = fs::canonical("/proc/self/exe");
    for (auto exe : {"ikaros", "ikaros_gpu"})
        fs::create_symlink(self, dir / exe);
    const auto root = fs::current_path();
    fs::current_path(dir);
    Settings config;
    config.activity = 2;
    config.site = 11;
    config.vkQuality = 2;
    config.volume = 43;
    auto expect = [&](bool deck, int action, int vk, int gl, Outcome outcome,
                      std::initializer_list<std::string_view> calls) {
        std::ofstream("exit-codes") << vk << ' ' << gl << '\n';
        fs::remove("calls");
        check(config.save(), "save fixture profile");
        auto expected = config;
        if (action == Launch && config.engine == Settings::vulkan && outcome == Outcome::Normal)
            expected.camera = Settings::topDown;
        check(runGame(dir, config, deck, action) == outcome, "unexpected game launch outcome");
        std::ifstream log("calls");
        std::string line;
        for (auto call : calls)
            check(std::getline(log, line) && line == call, "unexpected binary, arguments or launch order");
        check(!std::getline(log, line), "unexpected extra launch");
        const auto saved = Settings::load();
        for (const auto &field : Settings::fields) {
            check(config.*field.member == expected.*field.member, "in-memory profile changed");
            check(saved.*field.member == expected.*field.member, "saved profile changed");
        }
    };
    constexpr auto gpu = "ikaros_gpu --configured";
    constexpr auto fallback = "ikaros --fallback-gl";
    std::ofstream("second-launcher") << "active";
    std::ofstream("exit-codes") << "0 0";
    check(config.save() && runGame(dir, config, false, Launch) == Outcome::Normal, "concurrent save");
    check(config.volume == 16 && config.camera == Settings::topDown && config.save() &&
              Settings::load().volume == 16,
          "return preserves the camera and settings saved during the flight");
    fs::remove("second-launcher");
    config.camera = 1;
    expect(true, Launch, 0, 0, Outcome::Normal, {gpu});
    for (int code : {75, 126, 127})
        expect(false, Launch, code, 0, Outcome::Recovered, {gpu, fallback});
    expect(true, Launch, 75, 0, Outcome::Recovered, {gpu, "ikaros --deck --fallback-gl"});
    expect(false, Launch, 75, 75, Outcome::BothFailed, {gpu, fallback});
    expect(false, Launch, 1, 0, Outcome::Failed, {gpu});
    expect(true, 8, 0, 0, Outcome::Normal, {"ikaros --deck --configured 8"});
    expect(false, 7, 0, 75, Outcome::Failed, {"ikaros --configured 7"});

    config.renderer = Settings::vulkan;
    expect(false, Launch, 0, 0, Outcome::Normal, {gpu});
    expect(false, Launch, 75, 0, Outcome::Failed, {gpu});
    fs::remove(dir / "ikaros_gpu");
    expect(false, Launch, 0, 0, Outcome::Failed, {});
    config.renderer = Settings::automatic;
    expect(false, Launch, 0, 0, Outcome::Recovered, {fallback});

    // Auto already resolved to OpenGL when no Vulkan build was available.
    config.engine = Settings::gl;
    config.normalize();
    expect(false, Launch, 0, 0, Outcome::Normal, {"ikaros --configured"});
    expect(false, Launch, 0, 75, Outcome::Failed, {"ikaros --configured"});
    config.renderer = Settings::gl;
    config.normalize();
    expect(false, Launch, 0, 0, Outcome::Normal, {"ikaros --configured"});
    fs::current_path(root);
    fs::remove_all(dir);
    // SDL can be started again after returning from the game.
    check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE), "dummy video");
    check(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE), "dummy renderer");
    Settings saved;
    saved.fullscreen = 1;
    Window again(saved, false);
    again.paint();
    check(SDL_GetWindowFlags(again.window) & SDL_WINDOW_FULLSCREEN, "restore fullscreen on return");
    check(!again.m.s.engine && again.m.rows.front().choices.size() == 2, "OpenGL-only build");
    SDL_Event e{};
    e.type = SDL_EVENT_QUIT;
    check(SDL_PushEvent(&e) && again.run() == Leave, "window close");
    std::cout << "SDL texture, events, hotplug, dispatch and return OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << " • " << SDL_GetError() << '\n';
    return 1;
}
