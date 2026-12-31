#include "menu/street_guide.hpp"
using namespace ik::menu;

static void check(bool valid, const char *label) {
    if (!valid)
        throw std::runtime_error(label);
}
// Draw through the real menu event path on the dummy 2D screen. This test
// is independent of the 3D device used to author the footage.
static void movieSnapshots(Window &app, const fs::path &captures) {
    if (!fs::exists(ik::resource("assets/previews")))
        return;
    const Settings saved = app.m.s;
    Uint64 now = 100;
    for (int map = 0; map < 3; ++map) {
        app.m.chooseMap(map);
        if (map < 2)
            app.key(SDLK_M);
        else {
            for (int i = 0; i < int(app.m.rows.size()); ++i)
                if (app.m.rows[i].field == &Settings::site)
                    app.m.row = i;
            app.key(SDLK_RETURN);
        }
        for (int i = 0; i < int(sites(map).size()); ++i) {
            app.m.popup = i;
            app.m.chartAnchor = i;
            app.animate(now);
            check(app.film.key == ik::clip::Key{map, i} && app.film.state == SitePreview::Pending,
                  "Stale image for new site");
            now += 180;
            app.animate(now);
            // The 55 recorded Paris departures require a clip. New sites
            // use the local chart until their video is available.
            if (!map && i >= 55 && !fs::exists(app.film.key.path())) {
                app.paint();
                check(app.film.state == SitePreview::Missing && !app.screen.w && app.m.hasMatch(),
                      "Street pad must replace missing footage with its local chart");
                continue;
            }
            check(app.film.state == SitePreview::Playing && app.film.shown == 1, "Missing launch movie");
            app.paint();
            check(app.video && app.screen.w > 0 && app.screen.h > 0 && !app.upload,
                  "Movie texture unavailable");
            if (!i) {
                app.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
                app.animate(now + 1);
                check(app.film.state == SitePreview::Paused && app.film.delay(now + 50) < 0,
                      "R3 pauses movie");
                app.key(SDLK_P);
                app.animate(now + 2);
                now += 2;
            }
            for (unsigned j = 1; j < ik::clip::frames; ++j) {
                now += 50;
                // Only present a few samples, while decoding all frames.
                app.dirty = true;
                app.animate(now);
                check(app.film.shown == j + 1, "Bad frame in installed movie");
                if (!captures.empty() && j == 29 &&
                    (i == 0 || (map == 0 && (i == 9 || i == 19 || i >= 41)))) {
                    app.paint();
                    auto *raw = SDL_RenderReadPixels(app.renderer, nullptr);
                    check(raw != nullptr, "Menu buffer unavailable");
                    auto *pic = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_ARGB8888);
                    SDL_DestroySurface(raw);
                    check(pic != nullptr, "Menu pixels unavailable");
                    Canvas c{app.art, pic->w, pic->h};
                    for (int y = 0; y < pic->h; ++y)
                        std::memcpy(c.pixels.data() + y * pic->w,
                                    static_cast<Uint8 *>(pic->pixels) + y * pic->pitch, size_t(pic->w) * 4);
                    SDL_DestroySurface(pic);
                    c.save(captures / (app.film.key.file() + ".png"));
                }
            }
            check(app.film.state == SitePreview::Ended && app.film.delay(now) < 0 && app.result == Stay,
                  "Movie loop should become idle");
            app.key(SDLK_P);
            app.animate(now + 1);
            check(app.film.shown == 1, "Restart movie");
            now += 2;
        }
        app.key(SDLK_ESCAPE);
        app.animate(++now);
        check(app.film.state == SitePreview::Idle && app.m.s.site == 0 && app.result == Stay,
              "Video changed the user's plan");
    }
    app.m.s = saved;
    app.m.switchTab(FlightPlan);
    app.paint();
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

static void loadingScreens(Window &app, const fs::path &dir) {
    using ik::startup::Stage;
    const Settings saved = app.m.s;
    StartupView pending{Stage::Pipelines, true, false};
    app.paint(&pending);
    check(app.texture && !app.screen.w && !app.dirty, "Load progress has its own surface");
    pending.stage = Stage::Frame;
    pending.frame(app.art, 960, 540, saved).makeOpaque();
    pending.stage = Stage::Textures;
    auto &next = pending.frame(app.art, 960, 540, saved);
    StartupView reference{Stage::Textures, true, false};
    auto &expected = reference.frame(app.art, 960, 540, saved);
    next.makeOpaque();
    expected.makeOpaque();
    check(next.pixels == expected.pixels,
          "A resized progress view leaves no text or bar from a previous step");
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = SDLK_L;
    check(SDL_PushEvent(&e), "Queue input while loading");
    e.type = SDL_EVENT_WINDOW_EXPOSED;
    check(SDL_PushEvent(&e) && app.loadingEvents() && app.dirty, "Refresh a loading screen on expose");
    for (const auto &field : Settings::fields)
        check(app.m.s.*field.member == saved.*field.member, "Input changed a departing flight");
    app.paint();
    if (dir.empty())
        return;
    auto draw = [&](std::string name, int map, int site, Stage stage, bool retry, bool en) {
        ik::english = en;
        auto s = saved;
        s.map = map;
        s.site = site;
        s.vkQuality = Settings::Extreme110;
        s.activity = 0;
        StartupView view{stage, !retry, retry};
        view.frame(app.art, en ? 960 : 1280, en ? 540 : 800, s).save(dir / name);
    };
    draw("depart-paris.png", 0, 16, Stage::Textures, false, false);
    draw("depart-perth.png", 1, 0, Stage::Map, false, true);
    draw("depart-lac.png", 2, 1, Stage::Frame, false, false);
    draw("depart-gl.png", 0, 41, Stage::Map, true, false);
    ik::english = saved.language;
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
        for (int cap : {0, 60, 120}) {
            Settings plan;
            plan.renderer = cap ? Settings::vulkan : Settings::gl;
            plan.vkQuality = cap == 60 ? Settings::Extreme125 : Settings::Extreme150;
            plan.maxFps = cap;
            plan.language = !cap;
            Controls controls(plan, true);
            auto &m = controls.m;
            m.switchTab(Image);
            m.row = 1;
            check(m.rows.at(m.row).field == &Settings::maxFps, "Frame limit follows quality");
            Canvas canvas(app.art, cap ? 1280 : 960, cap ? 800 : 540);
            View view(m, canvas);
            view.draw();
            canvas.save(captures / ("fps-" + std::to_string(cap) + ".png"));
            if (cap == 120) {
                controls.key(SDLK_RETURN);
                View popup(m, canvas);
                popup.draw();
                canvas.save(captures / "fps.png");
            }
        }
        for (auto quality : {Settings::Extreme110, Settings::Extreme125, Settings::Extreme150}) {
            Settings plan;
            plan.vkQuality = quality;
            Controls controls(plan, true);
            auto &m = controls.m;
            m.switchTab(Image);
            m.row = 0;
            check(m.rows.front().field == &Settings::vkQuality, "Graphics quality");
            Canvas canvas(app.art, 1280, 800);
            View image(m, canvas);
            image.draw();
            canvas.save(captures / ("extreme-" + std::to_string(plan.cinemaScale()) + ".png"));
            if (quality == Settings::Extreme110) {
                controls.key(SDLK_RETURN);
                View popup(m, canvas);
                popup.draw();
                canvas.save(captures / "profils.png");
            }
        }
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
        for (int id = 0; id < int(ik::cityTrials.size()); ++id) {
            const auto &trial = ik::cityTrials[id];
            Settings plan;
            plan.map = trial.map;
            plan.site = trial.site;
            if (trial.circuit()) {
                plan.activity = 3;
                plan.trial = id;
            }
            Controls controls(plan, true);
            Canvas canvas(app.art, 1280, 800);
            controls.key(SDLK_M);
            View chart(controls.m, canvas);
            chart.draw();
            canvas.save(captures / (std::string(trial.key) + "-map.png"));
            controls.key(trial.circuit() ? SDLK_RETURN : SDLK_X);
            check(controls.m.s.activity == 3 && controls.m.s.departure() == trial.site &&
                      controls.m.s.trial == id, "Map to time trial");
            View profile(controls.m, canvas);
            profile.draw();
            canvas.save(captures / (std::string(trial.key) + ".png"));
            if (trial.map == 1 || trial.circuit()) {
                Settings en = controls.m.s;
                en.language = 1;
                en.trialGhost = ik::trial::Imported;
                Model english(en, true);
                Canvas small(app.art, 960, 540);
                View pad(english, small);
                pad.pad = true;
                pad.draw();
                small.save(captures / (std::string(trial.key) + "-en.png"));
            }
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
    loadingScreens(app, captures);
    movieSnapshots(app, captures);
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
    app.showHome();
    hit(MysteryKey, SDLK_I);
    check(app.m.intro == Settings::Iena && app.result == Stay, "Iena briefing");
    hit(MysteryKey, SDLK_ESCAPE);
    hit(MysteryKey, SDLK_U);
    hit(MysteryKey, SDLK_S);
    check(app.m.intro == Settings::Sprint, "Mouse sprint");
    hit(MysteryKey, SDLK_G);
    check(app.m.intro == Settings::Tunnel, "Mouse tunnel");
    hit(MysteryKey, SDLK_ESCAPE);
    check(app.m.home == Model::Tunnel && app.result == Stay, "Mouse return focus");
    hit(MysteryKey, SDLK_M);
    check(app.m.s.activity == Settings::lastTrain && app.m.canLaunch(), "Click the M2 briefing");
    app.key(SDLK_ESCAPE);
    check(app.m.home == Model::LastTrain && app.result == Stay, "Return to M2 with focus");
    hit(MysteryKey, SDLK_K);
    check(app.m.passportPage.has_value(), "Passport button");
    hit(PassportTab, PassportPage::Records);
    hit(MysteryKey, SDLK_PAGEDOWN);
    check(app.m.passportPage->record == 9, "Next page of records");
    hit(PassportItem, 12);
    check(app.m.passportPage->record == 12, "Select a record");
    hit(PassportTab, PassportPage::Map);
    hit(MysteryKey, SDLK_X);
    hit(PassportItem, 24);
    check(app.m.passportPage->selected() == 24, "Select map pin");
    hit(MysteryKey, SDLK_ESCAPE);
    check(!app.m.passportPage && app.m.home == Model::Passport, "Close passport");
    hit(MysteryKey, SDLK_D);
    hit(MysteryKey, SDLK_H);
    check(app.m.home < 0 && app.m.s.activity == Settings::blueHour, "Photo menu to Blue Hour");
    for (int id = 0; id < 50; ++id) {
        hit(MysteryKey, SDLK_D);
        if (id == 25) hit(MysteryKey, SDLK_PAGEDOWN);
        hit(PhotoTile, id);
        check(app.m.mysteryBook() && app.m.s.mysteryId == id, "Each photo opens its own postcard");
    }
    hit(MysteryKey, SDLK_PAGEDOWN);
    check(app.m.s.mysteryId == 0, "Return to first page");
    hit(MysteryKey, SDLK_D);
    hit(PhotoTile, 15);
    check(app.m.s.mysteryId == 15, "First new location");
    for (int first : {30, 45, 0}) {
        hit(MysteryKey, SDLK_PAGEDOWN);
        check(app.m.s.mysteryId == first, "Browse every page of the journal");
    }
    hit(MysteryKey, SDLK_ESCAPE);
    app.key(SDLK_ESCAPE);
    hit(MysteryKey, SDLK_V);
    check(!app.m.s.activity && app.result == Stay, "Return to free flight from home");
    app.m.fromHome = false;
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
    if (app.m.popup / app.m.chartRows() != 11 / app.m.chartRows())
        hit(ChartPage, 1);
    hit(Pick, 11);
    hit(ChartFree, 11);
    check(app.m.s.language == 1 && app.m.s.engine == 0 && app.m.s.site == 11, "scaled clicks");
    hit(OpenDestination, 0);
    app.paint();
    check(app.m.editingDestination && SDL_TextInputActive(app.window) && !app.screen.w,
          "The destination picker takes keyboard focus and hides the launch preview");
    SDL_Event street{};
    street.type = SDL_EVENT_TEXT_INPUT;
    street.text.text = "Rue de Rivoli";
    app.event(street);
    hit(DestinationRow, 0);
    hit(DestinationSet, 0);
    app.paint();
    const auto *selected = app.m.destination(app.m.s.destination);
    check(!SDL_TextInputActive(app.window) && selected && selected->name == "Rue de Rivoli" &&
              app.m.s.site == 11 && !app.m.chartOpen() && app.result == Stay,
          "Scaled street search keeps the current departure and releases text input");
    const int destination = app.m.s.destination;
    hit(SetEngine, Settings::vulkan);
    // Distinguish a map click from a pan on the actual scaled SDL input path.
    hit(OpenChart, 0);
    app.paint();
    {
        const auto box = std::find_if(app.hits.begin(), app.hits.end(),
                                      [](const Hit &h) { return h.kind == ChartArea; });
        check(box != app.hits.end(), "Free-flight map area");
        Chart chart(box->rect, 0, app.m.chartAnchor, app.m.zoom, &app.m);
        const int road = ik::nav::search("Rue de Ménilmontant", 1).at(0);
        const auto &p = ik::nav::places()[road];
        const auto q = chart.project({p.x, 0., p.z});
        SDL_Event tap{};
        tap.button.button = SDL_BUTTON_LEFT;
        tap.button.x = (q.x + 15) / app.ux;
        tap.button.y = (q.y + 15) / app.uy;
        tap.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        app.event(tap);
        check(app.pendingStreet && !app.m.street.open(), "Press must not commit a street");
        SDL_Event move{};
        move.type = SDL_EVENT_MOUSE_MOTION;
        move.motion.x = tap.button.x + 20;
        move.motion.y = tap.button.y;
        app.event(move);
        tap.type = SDL_EVENT_MOUSE_BUTTON_UP;
        app.event(tap);
        check(!app.m.street.open() && app.m.chartOpen(), "Dragging opened the street planner");
        tap.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        app.event(tap);
        tap.type = SDL_EVENT_MOUSE_BUTTON_UP;
        app.event(tap);
        check(app.m.street.id == road && app.m.street.validation.ok && app.m.s.site == 11 &&
                  app.m.s.destination == destination, "Scaled map click changed the saved plan");
        hit(StreetAdjust, SDLK_ESCAPE);
    }
    hit(OpenStreet, 0);
    hit(StreetAdjust, SDLK_N);
    app.paint();
    check(app.m.street.open() && app.m.editingDestination && SDL_TextInputActive(app.window) && !app.screen.w,
          "Street takeoff search accepts text and hides launch footage");
    street.text.text = "Montorgueil";
    app.event(street);
    hit(DestinationSet, 0);
    hit(StreetPoint, 0);
    hit(StreetAdjust, SDLK_PAGEUP);
    app.paint();
    check(!SDL_TextInputActive(app.window) && app.m.street.validation.ok && app.m.street.point.height == 6 &&
              ik::nav::places()[app.m.street.id].name == "Rue Montorgueil",
          "Scaled street map confirms a checked six-metre starting point");
    const auto point = app.m.street.point;
    check(!app.m.street.ortho.image.empty(), "Detailed street map loaded");
    hit(StreetAdjust, SDLK_PLUS);
    app.paint();
    const auto &photo = app.m.street.ortho;
    check(photo.zoom == 2 && !photo.image.empty() && app.m.street.point.x == point.x &&
              app.m.street.point.z == point.z && app.m.street.point.height == point.height,
          "Close-up keeps the actual takeoff point");
    const auto *cached = photo.image.data();
    hit(StreetAdjust, SDLK_E);
    app.paint();
    check(app.m.street.ortho.image.data() == cached, "Turn the drone without reloading the aerial tiles");
    hit(StreetAdjust, SDLK_ESCAPE);
    check(!app.m.street.open() && app.m.s.destination == destination && app.m.s.site == 11,
          "Cancelling the street editor preserves destination and launch site");
    hit(MysteryKey, SDLK_J);
    hit(MysteryPlace, 14);
    hit(MysteryLevel, 2);
    check(app.m.mysteryBook() && app.m.s.mysteryId == 14 && app.m.s.mysteryLevel == 2 &&
              app.m.s.destination == destination && !app.m.canNavigate(), "Scaled journal and difficulty");
    hit(MysteryKey, SDLK_U);
    hit(StreetAdjust, SDLK_ESCAPE);
    check(app.m.mysteryBook() && !app.m.s.streetLaunch(), "Cancel launch edit returns to journal");
    hit(MysteryKey, SDLK_ESCAPE);
    hit(MysteryKey, SDLK_J);
    check(!app.m.s.activity && app.m.s.destination == destination && app.m.s.site == 11,
          "Leaving mystery preserves active flight");
    hit(SetEngine, Settings::gl);
    hit(OpenChart, 0);
    hit(OpenDestination, 0);
    hit(DestinationRemove, 0);
    check(!app.m.chartOpen() && app.m.s.destination == -1 && app.m.s.site == 11,
          "Remove a destination from the map toolbar");
    hit(OpenChart, 0);
    check(app.m.chartOpen(), "Scaled thumbnail opens the map");
    hit(ToggleList, 0);
    app.paint();
    check(!app.m.chartList && !app.screen.w && !app.m.previewSite().valid(),
          "Hide the list and stop showing video");
    hit(Marker, 19);
    hit(ToggleList, 0);
    check(app.m.chartList && app.m.pinned && app.m.popup == 19 && app.m.s.site == 11,
          "The pinned site survives a change of map width");
    hit(ToggleList, 0);
    SDL_Event search{};
    search.type = SDL_EVENT_KEY_DOWN;
    search.key.key = SDLK_F;
    search.key.mod = SDL_KMOD_CTRL;
    app.event(search);
    check(app.m.chartList && app.m.typing, "Search restores the list in full width mode");
    hit(Outside, 0);
    check(!app.m.chartOpen() && app.m.s.site == 11 && app.result == Stay, "Close cancels the preview");
    hit(OpenChart, 0);
    hit(SearchField, 0);
    app.paint();
    check(SDL_TextInputActive(app.window), "Map search activates UTF-8 input");
    SDL_Event typed{};
    typed.type = SDL_EVENT_TEXT_INPUT;
    typed.text.text = "Montorgueil";
    app.event(typed);
    check(app.m.matches.size() == 1 && app.m.popup == 55, "SDL map search");
    hit(ClearSearch, 0);
    app.paint();
    check(!SDL_TextInputActive(app.window) && app.m.matches.size() == ik::parisSites.size(),
          "Restore launcher shortcuts");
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
    check(app.m.previewSite() == ik::clip::Key{0, 2}, "Preview follows pointer rather than saved flight");
    app.animate(0);
    check(app.film.state == SitePreview::Pending && app.film.delay(5) == 175, "Debounced flight selection");
    hit(ClipArea, 0);
    check(app.m.popup == 2 && app.clipAction != app.lastAction && app.m.s.site == 11 && app.result == Stay,
          "Movie controls must never initiate a flight");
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
    app.event(hover);
    check(app.m.popup == 19 && app.m.pinned,"Hover cannot steal a selected pin");
    hit(ChartFree, 19);
    check(app.m.popup < 0 && app.m.s.site == 19 && app.result == Stay, "Scaled Paris marker");
    hit(SetMap, 1);
    hit(OpenChart, 0);
    hit(Marker, 3);
    hit(ChartFree, 3);
    check(!app.m.chartOpen() && app.m.s.site == 3 && app.result == Stay, "Scaled Perth marker");
    hit(SetMap, 0);
    check(app.m.s.site == 19, "Restore Paris departure");
    hit(OpenChart, 0);
    hit(Marker, 11);
    hit(ChartFree, 11);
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
    if (fs::exists("progress")) {
        using ik::startup::Stage;
        if (!ik::startup::active())
            return 3;
        ik::startup::signal(Stage::Device);
        ik::startup::signal(Stage::Pipelines);
        ik::startup::signal(Stage::Map);
        ik::startup::signal(Stage(255));
        if (!(binary.filename() == "ikaros_gpu" ? vk : gl) || fs::exists("late-failure")) {
            ik::startup::signal(Stage::Frame);
            ik::startup::signal(Stage::Ready);
        }
    } else if (ik::startup::active())
        return 3;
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

#ifdef __linux__
static void progressChannel() {
    using ik::startup::Stage;
    StartupChannel link;
    auto *env = SDL_CreateEnvironment(false);
    check(env && link.prepare(env), "Prepare a private loading channel");
    SDL_DestroyEnvironment(env);
    auto send = [&](Stage slot, Stage value) {
        check(pwrite(link.fd, &value, 1, sizeof ik::startup::signature + int(slot)) == 1,
              "Write a loading milestone");
    };
    auto stage = Stage::Launch;
    check(!link.update(stage), "No progress without a milestone");
    send(Stage::Device, Stage::Device);
    send(Stage::Textures, Stage::Textures);
    send(Stage::Ready, Stage(255));
    check(link.update(stage) && stage == Stage::Textures, "Coalesce progress and ignore an invalid event");
    send(Stage::Map, Stage::Map);
    send(Stage::Textures, Stage::Textures);
    check(!link.update(stage) && stage == Stage::Textures, "Late and duplicate events don't rewind progress");
    send(Stage::Terrain, Stage::Terrain);
    check(link.update(stage) && stage == Stage::Terrain, "Terrain follows texture setup");
    send(Stage::Frame, Stage::Frame);
    check(link.update(stage) && stage == Stage::Frame, "A pending frame isn't ready");
    send(Stage::Ready, Stage::Ready);
    check(link.update(stage) && stage == Stage::Ready && !link.update(stage), "Only ready completes loading");
}

static void flightHandoff(const fs::path &dir, int vk, Outcome expected, bool ready, bool close = false) {
    const auto root = fs::current_path();
    check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE), "dummy video");
    check(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE), "dummy renderer");
    Settings s;
    s.renderer = Settings::automatic;
    s.engine = Settings::vulkan;
    s.camera = Settings::topDown;
    Window app(s, true);
    app.paint();
    fs::current_path(dir);
    std::ofstream("exit-codes") << vk << " 0\n";
    std::ofstream("progress") << "active";
    if (ready)
        std::ofstream("late-failure") << "ready";
    check(s.save(), "save plan for progress test");
    if (close) {
        SDL_Event event{};
        event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        check(SDL_PushEvent(&event), "Dismiss loading without killing a flight");
    }
    const auto result = runGame(dir, s, false, Launch, &app);
    check(result == expected, "handoff and fallback with the startup channel");
    check(!app.controller && !app.preview.stream && !app.window && !app.renderer,
          "Release launcher resources on first frame");
    check(app.art.photo[0].rgb.empty() && app.film.pixels.empty(), "Release decoded images on first frame");
    check(s.renderer == Settings::automatic && s.engine == Settings::vulkan, "Auto survives retry");
    fs::remove("progress");
    fs::remove("late-failure");
    fs::current_path(root);
}
#endif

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
#ifdef __linux__
    progressChannel();
    flightHandoff(dir, 0, Outcome::Normal, false);
    flightHandoff(dir, Settings::startupFailure, Outcome::Recovered, false);
    flightHandoff(dir, Settings::startupFailure, Outcome::Failed, true);
    flightHandoff(dir, Settings::startupFailure, Outcome::Failed, true, true);
#endif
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
        if (action == Launch && config.engine == Settings::vulkan && outcome == Outcome::Normal &&
            !config.mission())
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

    const auto original = config;
    config.activity = 0;
    config.streetId = ik::nav::search("Rue Montorgueil", 1).front();
    config.streetX = 41768;
    config.streetZ = -8330;
    check(config.streetLaunch(), "Paris street plan with the automatic renderer");
    for (int code : {75, 126, 127})
        expect(false, Launch, code, 0, Outcome::Failed, {gpu});
    config = original;
    for (int id : {Settings::blueHour, Settings::trainFollow, Settings::lastTrain, Settings::parisMystery}) {
        config.activity = id;
        config.camera = 2;
        expect(false, Launch, 0, 0, Outcome::Normal, {gpu});
        for (int code : {75, 126, 127})
            expect(false, Launch, code, 0, Outcome::Failed, {gpu});
    }
    config.activity = 2;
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
    for (bool resume : {false, true}) {
        Settings street;
        selectStreet(street);
        Window guided(street, true);
        guided.m.startStreet(true);
        StreetGuide guide(guided.m, resume);
        check(!resume || (guide.step == 5 && guided.m.street.point.height == 6.), "Six metre draft");
        while (guide.step < 10) {
            const auto button = StreetGuide::sequence[guide.step];
            guided.guide = guide.prompt(true);
            guided.paint();
            guided.pad(button);
            check(guide.advance(guided), guided.guide.c_str());
        }
        check(guide.step == 10 && guided.result == Launch, "Guided street launch");
    }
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
