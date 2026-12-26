#include "menu/control.hpp"
#include "frame_limit.hpp"
#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;
using namespace ik::menu;

static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

static int field(const Model &m, Member member) {
    for (size_t i = 0; i < m.rows.size(); ++i)
        if (m.rows[i].field == member)
            return int(i);
    throw std::runtime_error("Missing menu field");
}

static void charts() {
    Artwork art;
    for (int city : {0, 1}) {
        auto pads = sites(city);
        check(!art.chart(city).rgb.empty(), "Offline map available");
        Settings settings;
        settings.map = city;
        Controls c(settings, true);
        auto &m = c.m;
        Canvas canvas(art, 960, 540);
        for (int n = 0; n < int(pads.size()); ++n) {
            c.key(SDLK_M);
            check(m.chartOpen() && m.zoom == 0 && m.popup == m.s.site, "Open chart on stored launch site");
            View v(m, canvas);
            v.draw();
            auto find = [&](Target k, int index) {
                auto it = std::find_if(v.hits.begin(), v.hits.end(),
                                       [&](auto &hit) { return hit.kind == k && hit.index == index; });
                check(it != v.hits.end(), "All sites have visible pins and list entries");
                return *it;
            };
            auto area = find(ChartArea, 0).rect;
            auto marker = find(Marker, n);
            auto rect = marker.rect;
            check(rect.x >= area.x && rect.y >= area.y && rect.x + rect.w <= area.x + area.w &&
                      rect.y + rect.h <= area.y + area.h,
                  "Inside map");
            for (auto &b : v.hits)
                if (b.kind == Marker && b.index != n)
                    check(std::abs(b.rect.x - rect.x) >= 30 || std::abs(b.rect.y - rect.y) >= 30,
                          "No overlapping hit boxes");
            auto top = std::find_if(v.hits.rbegin(), v.hits.rend(),
                                    [&](auto &h) { return h.rect.contains(rect.x + 15, rect.y + 15); });
            check(top != v.hits.rend() && top->kind == Marker && top->index == n, "Marker clickable");
            c.click(*top, rect.x + 15);
            check(m.chartOpen() && m.pinned && m.popup == n,"Map locks the departure for action selection");
            v.draw();
            c.click(find(ChartFree,n),0);
            check(c.result == Stay && m.popup < 0 && m.s.site == n && m.s.departure() == n,
                  "Map picks exact site without takeoff");
            c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
            check(m.chartOpen() && m.popup == n, "Controller shortcut");
            for (int j = 0; j < 3; j++)
                c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            check(m.zoom == 3 && m.popup == n, "Limit zoom");
            for (int level : {1, 2, 3}) {
                Chart chart(area, city, n, level);
                auto r = chart.pins[n];
                check(chart.shown(r), "Focused site remains on the chart");
                for (int j = 0; j < int(pads.size()); ++j) {
                    const auto &p = chart.pins[j];
                    if (j != n && chart.shown(p))
                        check(std::abs(r.x - p.x) >= r.w || std::abs(r.y - p.y) >= r.h,
                              "Zoomed departure hit boxes overlap");
                }
                const float worldX = chart.x + (r.x + 15 - area.x - area.w / 2) * chart.metres;
                const float worldZ = chart.z + (r.y + 15 - area.y - area.h / 2) * chart.metres;
                check(std::abs(pads[n].probe.x - worldX) < .01 && std::abs(pads[n].probe.z - worldZ) < .01,
                      "Zoomed pin exactly matches the flight probe");
            }
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            c.pad(SDL_GAMEPAD_BUTTON_EAST);
            check(m.popup < 0 && m.s.site == n && c.result == Stay, "Cancel preserves selected pin");
            c.key(SDLK_M);
            v.draw();
            const int count = int(pads.size());
            const int first = n / m.chartRows() * m.chartRows();
            int rows = 0;
            for (const Hit &h : v.hits) {
                if (h.kind == Pick) {
                    check(h.index == first + rows && h.rect.h >= 40.f,
                          "Visible rows are contiguous with a usable click target");
                    ++rows;
                }
            }
            check(rows == std::min(m.chartRows(), count - first), "Incomplete launch list");
            if (m.chartPages() > 1) {
                c.click(find(ChartPage, 1), 0);
                const int next = ((n / m.chartRows() + 1) % m.chartPages()) * m.chartRows();
                check(m.chartOpen() && m.popup == std::min(count - 1, next + n % m.chartRows()) &&
                          m.chartAnchor == m.popup && m.s.site == n,
                      "Paging changes map focus, never the saved departure");
                c.key(SDLK_PAGEUP);
                check(m.chartOpen() && m.popup / m.chartRows() == n / m.chartRows(),
                      "Page up returns to the previous group of departures");
                v.draw();
            }
            c.click(find(Pick, n), 0);
            c.key(SDLK_RETURN);
            check(m.s.site == n && m.popup < 0, "List and pin agree");
        }
        for (auto [w, h] : {std::pair{1024, 768}, {1920, 1200}, {960, 540}, {2560, 1080}}) {
            Canvas screen(art, w, h);
            View view(m, screen);
            auto find = [&](Target kind) {
                auto p = std::find_if(view.hits.begin(), view.hits.end(),
                                      [&](auto &hit) { return hit.kind == kind; });
                check(p != view.hits.end(), "Missing map control");
                return *p;
            };
            view.draw();
            const auto card = find(OpenChart);
            check(card.rect.x >= view.left + view.width && card.rect.w > 500 && card.rect.h > 200 &&
                      card.rect.y + card.rect.h < find(SetMap).rect.y,
                  "Large flight map thumbnail on the right, above the scenery choices");
            const auto saved = m.s.site;
            c.click(card, card.rect.x + 5);
            check(m.chartOpen() && m.popup == saved && c.result == Stay, "Thumbnail opens saved site");
            for (bool list : {true, false}) {
                view.draw();
                const auto area = find(ChartArea).rect;
                check(area.x == 0 && area.h >= screen.h * .8f &&
                          (list ? area.w > screen.w * .68f : area.w == screen.w),
                      "Map grows with the launcher window");
                int shown = 0;
                for (auto &pin : view.hits) {
                    if (!list)
                        check(pin.kind != Pick && pin.kind != ClipArea, "Hidden panel intercepts clicks");
                    if (pin.kind != Marker)
                        continue;
                    ++shown;
                    auto hit = std::find_if(view.hits.rbegin(), view.hits.rend(), [&](auto &other) {
                        return other.rect.contains(pin.rect.x + 15, pin.rect.y + 15);
                    });
                    check(hit != view.hits.rend() && hit->kind == Marker && hit->index == pin.index,
                          "Every overview pin is clickable");
                }
                check(shown == int(pads.size()) && m.previewSite().valid() == list,
                      "All sites available, video active only with visible list");
                c.click(find(ToggleList), 0);
            }
            c.key(SDLK_M);
            check(!m.chartOpen() && m.s.site == saved && c.result == Stay, "M closes without launching");
        }
        m.preset(3);
        c.key(SDLK_M);
        check(m.popup < 0, "Do not override fixed demo sites");
    }
    Controls trip({}, true);
    trip.m.s.site = 19;
    trip.m.s.perthSite = 4;
    trip.key(SDLK_M);
    trip.key(SDLK_C);
    check(trip.m.chartMap == 1 && trip.m.popup == 4 && !trip.m.s.map, "City preview does not edit plan");
    trip.key(SDLK_DOWN);
    trip.key(SDLK_ESCAPE);
    check(!trip.m.s.map && trip.m.s.site == 19 && trip.m.s.perthSite == 4, "Cancel city preview");
    trip.key(SDLK_M);
    trip.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    trip.key(SDLK_DOWN);
    trip.key(SDLK_RETURN);
    check(trip.m.s.map == 1 && trip.m.s.site == 5 && trip.m.s.parisSite == 19 && trip.result == Stay,
          "Commit Perth from Paris");
    trip.key(SDLK_M);
    trip.pad(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    trip.key(SDLK_RETURN);
    check(trip.m.s.map == 0 && trip.m.s.site == 19 && trip.m.s.perthSite == 5, "Return to Arc from Perth");
    for (int id = 0; id < int(ik::cityTrials.size()); ++id) {
        const auto &track = ik::cityTrials[id];
        Controls input({}, true);
        auto &m = input.m;
        m.s.site = 12;
        input.key(SDLK_M);
        if (track.map)
            input.key(SDLK_C);
        m.popup = track.site;
        check(m.chartTrial() == id, "Missing course on launch map");
        Canvas canvas(art, 1280, 800);
        View chart(m, canvas);
        chart.draw();
        auto button = std::find_if(chart.hits.begin(), chart.hits.end(), [&](const Hit &h) {
            return h.kind == ChartTrial && h.index == track.site;
        });
        check(button != chart.hits.end(), "Missing trial button");
        auto row = std::find_if(chart.hits.begin(), chart.hits.end(), [&](const Hit &h) {
            return h.kind == Pick && h.index == track.site;
        });
        check(row != chart.hits.end() && button->rect.y >= row->rect.y &&
                  button->rect.y + button->rect.h <= row->rect.y + row->rect.h,
              "Trial badge takes clicks from a neighbouring departure");
        if (id % 2)
            input.pad(SDL_GAMEPAD_BUTTON_WEST);
        else
            input.click(*button, button->rect.x);
        check(input.result == Stay && !m.chartOpen() && m.s.map == track.map && m.s.activity == 3 &&
                  m.s.trial == id && m.s.departure() == track.site && m.s.engine == Settings::vulkan &&
                  m.s.sportMusic(),
              "Select trial without takeoff");
        check(m.row == field(m, &Settings::trial) && m.rows[m.row].choices.size() == (track.map ? 2 : 14),
              "Course list by city");
        View plan(m, canvas);
        plan.draw();
        auto mini = std::find_if(plan.hits.begin(), plan.hits.end(),
                                 [](const Hit &h) { return h.kind == OpenChart; });
        check(mini != plan.hits.end() && mini->rect.x > plan.left + plan.width,
              "Trial thumbnail beside the medals");
        input.click(*mini, mini->rect.x + 5);
        check(m.chartOpen() && m.filter == Model::Timed && m.chartTrial() == id && input.result == Stay,
              "Trial thumbnail restores the selected course");
        input.key(SDLK_ESCAPE);
        input.key(SDLK_RIGHT);
        check(m.s.trial != id && ik::cityTrials[m.s.trial].map == track.map, "Cycle local courses");
        input.key(SDLK_LEFT);
        check(m.s.trial == id, "Return to course");
        m.row = field(m, &Settings::trialGhost);
        check(m.s.trialGhost == ik::trial::Own, "Personal ghost by default");
        input.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(m.s.trialGhost == ik::trial::Imported && m.s.trial == id, "Select a visiting ghost");
        input.key(SDLK_LEFT);
        input.key(SDLK_LEFT);
        check(m.s.trialGhost == ik::trial::Off, "Disable ghost");
        input.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(m.s.trialGhost == ik::trial::Own, "Restore personal ghost");
        input.key(SDLK_1);
        m.chooseMap(0);
        check(m.s.site == 12 && !m.s.activity && m.s.engine, "Trial kept free flight settings");
    }
    Settings vk;
    vk.renderer = Settings::vulkan;
    Controls locked(vk, true);
    locked.key(SDLK_M);
    locked.key(SDLK_X);
    check(!locked.m.chartOpen() && locked.m.s.activity == 3 && locked.m.s.engine == Settings::vulkan,
          "Explicit Vulkan can select Iéna from the map");
    Controls offline({}, false);
    offline.key(SDLK_M);
    offline.key(SDLK_X);
    check(offline.m.s.activity == 3 && offline.m.s.engine == Settings::gl &&
              offline.m.s.renderer == Settings::automatic,
          "OpenGL course when Vulkan is absent");
    Controls lake({}, true);
    lake.m.chooseMap(2);
    lake.key(SDLK_M);
    check(lake.m.popup < 0, "Lake keeps pier menu");
}

static void unifiedMap() {
    Controls c({}, true);
    auto &m = c.m;
    c.key(SDLK_M);
    check(m.matches.size() == 59, "All Paris departures");
    c.key(SDLK_SLASH);
    c.searchText("rue Montorgueil");
    check(m.matches.size() == 1 && m.popup == 55, "Street alias");
    c.key(SDLK_RETURN);
    check(m.s.site == 55 && !m.chartOpen(), "Street departure");
    c.key(SDLK_M);
    c.key(SDLK_F);
    c.key(SDLK_TAB, true);
    check(m.matches.size() == 1 && m.popup == 55 && m.s.starred(0, 55), "Favorite across filters");
    c.key(SDLK_F);
    check(!m.hasMatch(), "Favorite removal");
    c.key(SDLK_RETURN);
    check(m.chartOpen(), "No hidden selection on an empty page");
    c.key(SDLK_TAB);
    c.key(SDLK_SLASH);
    c.searchText("sacre coeur");
    check(m.matches.size() == 2, "Accents and ligatures");
    c.key(SDLK_ESCAPE);
    c.key(SDLK_TAB);
    check(m.matches.size() == 14, "Paris races only");
    c.key(SDLK_SLASH);
    c.searchText("rivoli");
    check(m.matches.size() == 1 && m.chartTrial() == 0, "Search a trial name");
    c.key(SDLK_DOWN);
    c.pad(SDL_GAMEPAD_BUTTON_BACK);
    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    check(m.s.activity == 3 && m.s.trial == 0 && m.s.trialSector == 1 && m.s.site == 55,
          "Sector start does not move the free-flight pad");
    c.key(SDLK_M);
    check(m.filter == Model::Timed && m.popup == 16 && m.sector == 1, "Restore selected sector");
    c.key(SDLK_S);
    c.key(SDLK_RETURN);
    check(m.s.trialSector == 2, "Third sector");
    c.key(SDLK_RIGHT);
    check(m.s.trialSector == 0, "Do not propagate training mode to another race");
    c.key(SDLK_RETURN);
    check(m.chartOpen(), "Course opens the same map");
    c.key(SDLK_C);
    check(m.matches.size() == 2, "Perth trials");
    c.key(SDLK_TAB, true);
    c.key(SDLK_RETURN);
    check(!m.s.activity && m.s.map == 1 && m.s.parisSite == 55, "Trial to free flight across cities");
    c.key(SDLK_M);
    m.focusSite(0);
    c.click({{}, ChartSector, 2}, 0);
    check(m.filter == Model::Timed && m.sector == 2, "Sector choice switches to the trial action");
    c.key(SDLK_RETURN);
    check(m.s.activity==3 && m.s.trialSector==2, "Sector choice survives confirmation");
}

static void persistence() {
    auto dir = (fs::temp_directory_path() / "ikaros-menu-XXXXXX").string();
    check(mkdtemp(dir.data()), "Temporary directory");
    const auto path = fs::path(dir) / "settings" / "test.cfg";
    Settings s;
    const auto defaults = Settings::load(path);
    check(defaults.maxFps == 0, "A new plan has no frame cap");
    check(defaults.weather == 0, "A new plan must start under clear skies");
    for (auto f : Settings::fields) {
        check(defaults.*f.member == s.*f.member, "Missing file defaults");
        s.*f.member = s.*f.member == f.lo ? f.hi : f.lo;
    }
    s.map = 2;
    s.site = 1;
    s.activity = 4;
    s.normalize();
    check(s.save(path), "Create settings directory");
    auto stored = Settings::load(path);
    check(stored.weather == 3, "Changing weather remains an explicit saved choice");
    for (auto f : Settings::fields)
        check(stored.*f.member == s.*f.member, f.key);

    s.map = 1;
    s.site = 14;
    s.weather = 2;
    check(s.save(path), "Replace settings");
    stored = Settings::load(path);
    check(stored.site == 0 && stored.weather == 1 && stored.activity == 0, "Invalid Perth options");
    s.engine = 1;
    for (int language : {0, 1})
        for (int quality : {Settings::Extreme110, Settings::Extreme125, Settings::Extreme150}) {
            Settings chosen;
            chosen.language = language;
            chosen.vkQuality = quality;
            chosen.maxFps = language ? 120 : 60;
            check(chosen.save(path), "Save extreme graphics settings");
            Model reopened(Settings::load(path), true);
            check(reopened.s.language == language && reopened.s.vkQuality == quality && !reopened.s.weather &&
                      reopened.s.cinematic() && reopened.s.maxFps == chosen.maxFps &&
                      reopened.s.cinemaScale() == (quality == 5 ? 110 : quality == 4 ? 125 : 150),
                  "Vulkan quality must survive a restart and language change");
        }
    for (int view = 0; view <= Settings::topDown; ++view) {
        s.camera = view;
        check(s.save(path) && Settings::load(path).camera == view, "Remember Vulkan camera");
    }
    const Settings inFlight = Settings::load(path);
    auto other = inFlight;
    other.volume = 16;
    other.maxFps = 60;
    check(other.save(path) && inFlight.rememberCamera(2, path), "Save camera on return");
    stored = Settings::load(path);
    check(stored.camera == 2 && stored.volume == 16 && stored.maxFps == 60,
          "Camera overwrote an unrelated setting");
    check(inFlight.rememberCamera(0, path) && Settings::load(path).camera == 2,
          "A stale session overwrote a newer camera selection");
    check(!s.save(path / "nested.cfg"), "Refuse a file as settings directory");
    std::ofstream(path) << "unknown=1\nno equals\nlanguage=1\nengine=-1\nmap=9\nscale=60x\n"
                           "muted=2\nsite=9999999999999999999\nvolume=17\nvolume=101\n"
                           "fpvProfile=7\nfpvAxis=-1\nfpvCurve=3\nfpvRollP=131\nfpvThrust=79\nfpvWash=0\n";
    stored = Settings::load(path);
    check(stored.language == 1 && stored.volume == 17 && !stored.muted && !stored.site &&
              stored.engine == Settings{}.engine && stored.map == Settings{}.map &&
              stored.scale == Settings{}.scale,
          "Skip malformed fields independently");
    check(stored.fpvProfile == Settings::Original && !stored.fpvAxis && !stored.fpvCurve &&
              stored.fpvRollP == 100 && stored.fpvThrust == 100 && !stored.fpvWash,
          "Reject out-of-range tuning fields without losing valid settings");
    std::ofstream(path) << "fps=1\nmaxFps=60\nmaxFps=90\nmaxFps=121\n";
    check(Settings::load(path).maxFps == 60, "Ignore invalid frame limits after a valid one");
    for (int invalid : {-1, 1, 30, 59, 61, 90, 119, 144, 999}) {
        std::ofstream(path) << "maxFps=" << invalid << "\n";
        check(Settings::load(path).maxFps == 0, "Unsupported frame limit");
        Settings bad;
        bad.maxFps = invalid;
        bad.normalize();
        check(bad.maxFps == 0, "Never clamp an invalid limit to a valid cap");
    }
    for (int engine : {0, 1}) {
        std::ofstream(path) << "engine=" << engine << "\nmap=1\nsite=4\n";
        auto legacy = Settings::load(path);
        check(legacy.maxFps == 0, "Keep older profiles uncapped");
        check(legacy.renderer == engine && legacy.site == 4 && legacy.fpvProfile == Settings::Original,
              "Respect explicit pre-Auto renderer and legacy physics");
        check(legacy.save(path) && Settings::load(path).renderer == engine, "Migrate old profile");
    }
    Model trip({}, true);
    trip.s.site = 19;
    trip.chooseMap(1);
    trip.s.site = 4;
    trip.chooseMap(2);
    trip.s.site = 1;
    trip.s.activity = 4;
    trip.s.camera = Settings::topDown;
    trip.rebuild();
    check(trip.s.save(path), "Persist Auto on OpenGL lake course");
    Model again(Settings::load(path), true);
    check(again.s.renderer == Settings::automatic && !again.s.engine && again.s.activity == 4 &&
              again.s.departure() == 0 && again.s.openGLCamera() == 1,
          "Restore course without forcing OpenGL");
    again.chooseMap(0);
    check(again.s.engine && again.s.site == 19 && again.s.camera == Settings::topDown,
          "Restore Vulkan and top-down after leaving course");
    again.chooseMap(1);
    check(again.s.site == 4, "Persist Perth site");
    again.chooseMap(2);
    check(again.s.site == 1 && again.s.engine, "Restore lake free flight");
    Model offline(Settings::load(path), false);
    offline.chooseMap(1);
    check(!offline.s.engine && offline.s.save(path), "Save without Vulkan installed");
    Model repaired(Settings::load(path), true);
    check(repaired.s.engine && repaired.s.renderer == Settings::automatic && repaired.s.site == 4,
          "Restore Vulkan automatically when available again");
    for (int id = 0; id < int(ik::cityTrials.size()); ++id) {
        Settings trial;
        trial.engine = Settings::gl;
        trial.map = ik::cityTrials[id].map;
        trial.activity = 3;
        trial.trial = id;
        check(trial.save(path), "Save city trial");
        auto loaded = Settings::load(path);
        check(loaded.activity == 3 && loaded.trial == id && loaded.departure() == ik::cityTrials[id].site,
              "Restore city trial");
    }
    fs::remove_all(dir);
}

static void flightPlan() {
    Settings s;
    s.activity = 2;
    s.camera = Settings::topDown;
    Controls fallback(s, false);
    fallback.key(SDLK_DOWN);
    check(!fallback.m.s.engine && !fallback.m.s.activity && fallback.m.s.openGLCamera() == 1 &&
              fallback.m.s.site == 16 && fallback.m.s.camera == Settings::topDown &&
              fallback.m.row == field(fallback.m, &Settings::renderer) &&
              fallback.m.rows.front().choices.size() == 2,
          "Auto uses OpenGL and the Rivoli pad without losing camera preference");
    fallback.key(SDLK_ESCAPE);
    check(fallback.result == Leave, "Exit from flight plan");
    for (int engine : {0, 1}) {
        Controls input({}, true);
        auto &m = input.m;
        input.key(SDLK_DOWN);
        input.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        input.pad(engine ? SDL_GAMEPAD_BUTTON_DPAD_RIGHT : SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        input.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        check(m.s.engine == engine && m.s.renderer == engine, "Manual renderer selection");
        int visited = 0;
        for (int city = 0; city < 3; ++city) {
            m.chooseMap(city);
            for (int activity : {0, 1, 2}) {
                if (!m.s.supports(activity))
                    continue;
                m.s.activity = activity;
                m.rebuild();
                m.row = field(m, &Settings::camera);
                const int count = engine ? 4 : 3;
                check(m.rows[m.row].enabled && int(m.rows[m.row].choices.size()) == count,
                      "Camera choices in free flight and demos");
                for (int i = 1; i <= count; ++i) {
                    input.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
                    check(m.s.camera == (i + 1) % count, "Camera selection and wraparound");
                }
            }
            m.s.activity = 0;
            m.rebuild();
            m.row = field(m, &Settings::site);
            check(m.rows[m.row].choices.size() == sites(city).size(), "All sites available");
            for (const auto &site : sites(city)) {
                const auto &r = m.rows[m.row];
                check(r.choices[r.selected(m.s)].label.ends_with(ik::siteText(site.name)), "Site name");
                ++visited;
                input.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            }
            check(m.s.site == 0, "Wrap to first site");
        }
        check(visited == int(ik::parisSites.size() + ik::perthSites.size() + ik::alpineSites.size()), "Site count");
        m.chooseMap(0);
        m.row = field(m, &Settings::activity);
        input.key(SDLK_LEFT);
        check(m.s.activity == 3 && m.s.departure() == 16 && m.s.engine == engine &&
                  m.rows[field(m, &Settings::trial)].enabled,
              "Time trial in both renderers");
        check(!m.rows.back().enabled && m.rows.back().choices.front().label == "FPV" &&
                  !m.rows[m.rows.size() - 2].enabled &&
                  m.rows[m.rows.size() - 2].choices.front().label == "Sport",
              "Rivoli time trial requires Sport FPV");
        if (engine) {
            input.key(SDLK_LEFT);
            check(m.s.activity == 2 && m.s.departure() == 16 && !m.rows[field(m, &Settings::site)].enabled,
                  "Demo with a fixed departure");
        }
        m.chooseMap(2);
        check(!m.s.activity, "Drop incompatible activity");
        m.switchTab(Image);
        m.row = field(m, &Settings::hud);
        input.key(SDLK_RETURN);
        check(!m.s.hud && m.rows[field(m, &Settings::fps)].enabled == !engine,
              "FPS counter depends on HUD only with Vulkan");
        m.switchTab(World);
        constexpr int scales[] = {0, 0, 0, 150, 125, 110};
        for (int quality : {0, 1, 2, 3, 4, 5}) {
            m.s.vkQuality = quality;
            m.rebuild();
            check(m.rows.back().enabled == (engine && quality > 0), "Christmas follows dynamic world");
            check(m.s.balanced() == (engine && quality == 1) &&
                      m.s.cinematic() == (engine && quality >= 3) &&
                      m.s.cinemaScale() == (engine ? scales[quality] : 0),
                  "Vulkan presets must leave OpenGL unchanged");
        }
    }
}

static void frameLimits() {
    using ik::frameDelayNs;
    constexpr Uint64 t = 4'200'000'000'000ULL;
    check(!frameDelayNs(0, t, t) && !frameDelayNs(30, t, t) && !frameDelayNs(60, t, t - 1),
          "Off, invalid rate or reversed clock");
    for (int rate : {60, 120}) {
        const Uint64 period = rate == 60 ? 16'666'667 : 8'333'334;
        check(frameDelayNs(rate, t, t) == period && frameDelayNs(rate, t, t + 4'000'000) == period - 4'000'000 &&
                  !frameDelayNs(rate, t, t + period) && !frameDelayNs(rate, t, t + period + 1),
              "Cap includes existing work, slow frames and display waits");
        check(frameDelayNs(rate, UINT64_MAX - 100, UINT64_MAX) == period - 100,
              "Frame limiter clock must not wrap");
    }
    for (int engine : {Settings::gl, Settings::vulkan})
        for (int language : {0, 1}) {
            Settings settings;
            settings.language = language;
            settings.renderer = engine;
            settings.hud = 0;
            settings.fps = 1;
            settings.vkQuality = Settings::Extreme150;
            Controls c(settings, true);
            auto &m = c.m;
            m.switchTab(Image);
            m.row = field(m, &Settings::maxFps);
            const auto &r = m.rows[m.row];
            check(r.enabled && r.choices.size() == 3 && r.selected(m.s) == 0 &&
                      r.choices.front().label == (language ? "Unlimited" : "Sans limite"),
                  "Frame limit choices and default in both languages");
            c.key(SDLK_RIGHT);
            check(m.s.maxFps == 60, "Keyboard selects 60 FPS");
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            check(m.s.maxFps == 120 && m.s.fps && !m.s.hud && m.s.vsync && m.s.taa &&
                      m.s.vkQuality == Settings::Extreme150,
                  "120 FPS stays independent of HUD, VSync and quality");
            c.key(SDLK_RETURN);
            check(m.popup == 2, "Frame limit popup selection");
            c.key(SDLK_DOWN);
            c.key(SDLK_RETURN);
            check(m.popup < 0 && !m.s.maxFps, "Disable frame cap again");
        }
}

static void automatic() {
    Controls c({}, true);
    auto &m = c.m;
    check(m.s.engine == 1 && m.s.renderer == Settings::automatic && m.s.vkQuality == 1,
          "Default balanced Vulkan");
    m.row = field(m, &Settings::vkQuality);
    c.key(SDLK_RIGHT);
    check(m.s.vkQuality == 2 && !m.s.cinematic() && m.s.dynamicWorld(), "Standard follows Balanced");
    c.key(SDLK_RIGHT);
    check(m.s.cinemaScale() == 110 && m.s.vkQuality == 5, "Extreme 110 follows Standard");
    c.key(SDLK_RIGHT);
    check(m.s.cinemaScale() == 125, "Extreme 125 follows 110");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    check(m.s.cinemaScale() == 110, "Controller cycles back to 110");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    c.key(SDLK_RIGHT);
    check(m.s.cinemaScale() == 150, "Extreme 150 follows 125");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    check(m.s.cinemaScale() == 125, "Controller cycles back to 125");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    check(m.s.cinemaScale() == 150, "Controller advances to 150");
    c.key(SDLK_RIGHT);
    m.switchTab(Image);
    check(m.s.vkQuality == 0 && m.rows.front().selected(m.s) == 0, "Quick quality mirrors Graphics");
    const int camera = m.s.camera, physics = m.s.fpvProfile;
    m.row = field(m, &Settings::vkQuality);
    c.key(SDLK_LEFT);
    check(m.s.cinematic() && m.s.dynamicWorld() && m.s.camera == camera && m.s.fpvProfile == physics,
          "Cinematic quality keeps the camera and flight settings");
    c.key(SDLK_RIGHT);
    m.switchTab(FlightPlan);
    m.s.site = 12;
    m.s.camera = Settings::topDown;
    m.row = field(m, &Settings::activity);
    c.key(SDLK_LEFT);
    check(m.s.activity == 3 && m.s.engine && m.s.departure() == 16 && m.s.renderer == 2, "Route time trial");
    c.key(SDLK_LEFT);
    check(m.s.activity == 2 && m.s.engine && m.s.departure() == 16 && m.s.camera == Settings::topDown,
          "Route Rivoli demo");
    m.chooseMap(2);
    check(!m.s.activity && m.s.engine, "Restore Vulkan when changing scenery");
    m.s.site = 1;
    c.key(SDLK_LEFT);
    check(m.s.activity == 4 && !m.s.engine && m.s.departure() == 0, "OpenGL course on lake");
    c.key(SDLK_RIGHT);
    check(!m.s.activity && m.s.engine && m.s.site == 1, "Free flight restores saved pad");
    m.chooseMap(1);
    m.s.site = 5;
    m.chooseMap(0);
    check(m.s.site == 12 && m.s.perthSite == 5 && m.s.lakeSite == 1, "Remember sites per map");
    c.key(SDLK_2);
    check(m.s.mode == 4 && m.s.camera == 0 && !m.s.activity && m.s.site == 12, "Sport preset");
    c.pad(SDL_GAMEPAD_BUTTON_WEST);
    check(m.s.mode == 3 && m.s.camera == 1 && !m.s.activity, "Acro preset");
    c.pad(SDL_GAMEPAD_BUTTON_WEST);
    check(m.s.activity == 1 && m.s.camera == 2 && m.s.departure() == 0, "Demo preset");
    c.pad(SDL_GAMEPAD_BUTTON_WEST);
    check(!m.s.activity && m.s.mode == 0 && m.s.camera == 1 && m.s.departure() == 12 && c.result == Stay,
          "Explore preset");
    m.row = field(m, &Settings::site);
    c.key(SDLK_RETURN);
    c.key(SDLK_3);
    check(m.popup == 12 && m.s.mode == 0, "Preset ignored in popup");
    c.key(SDLK_ESCAPE);
    m.switchTab(Audio);
    c.key(SDLK_LEFT);
    c.key(SDLK_3);
    check(m.s.map == 0 && m.s.site == 12 && !m.s.mode, "Audio navigation cannot change flight");
    Settings forced;
    forced.renderer = Settings::vulkan;
    forced.activity = 2;
    forced.site = 7;
    Controls noVulkan(forced, false);
    noVulkan.key(SDLK_SPACE);
    check(noVulkan.result == Stay && !noVulkan.notice.empty() && noVulkan.m.row == 0,
          "Unavailable manual Vulkan prompts for choice");
    noVulkan.key(SDLK_LEFT);
    check(!noVulkan.m.s.activity && noVulkan.m.s.site == 16,
          "Choosing Auto from a locked Vulkan demo keeps the Rivoli departure");
    noVulkan.key(SDLK_SPACE);
    check(noVulkan.result == Launch && !noVulkan.m.s.engine && noVulkan.m.s.renderer == Settings::automatic,
          "Choose Auto with OpenGL only");
}

static void navigation() {
    Controls c({}, true);
    auto &m = c.m;
    for (int tab = 1; tab <= TabCount; ++tab) {
        c.key(SDLK_TAB);
        check(m.tab == tab % TabCount && m.row == -1, "Keyboard tabs");
    }
    c.pad(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    check(m.tab == Tools, "Previous tab");
    c.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_UP);
    check(m.tab == FlightPlan && m.row == field(m, &Settings::camera), "Vulkan camera reachable");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_UP);
    check(m.row == field(m, &Settings::mode), "Mode before camera");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_UP);
    c.key(SDLK_KP_ENTER);
    c.key(SDLK_RIGHT);
    check(m.chartOpen() && m.zoom == 1 && m.popup == 0, "Zoom keeps the departure in focus");
    for (auto name : {"PORTE DU LOUVRE", "SAINT-EUSTACHE", "RUE MONTMARTRE", "MONTORGUEIL", "PASSAGE DU PRADO", "GALERIE VÉRO-DODAT", "PASSAGE DU CAIRE", "PASSAGE BRADY", "GALERIE COLBERT", "GALERIE VIVIENNE", "PASSAGE VERDEAU", "PASSAGE JOUFFROY", "PASSAGE DES PANORAMAS",
                      "PASSAGE DU BOURG-L’ABBÉ", "PASSAGE DU GRAND-CERF", "CANAL SAINT-MARTIN", "PLACE DU TERTRE", "PARVIS DU SACRÉ-CŒUR",
                      "PLACE DE LA BASTILLE", "PLACE DE LA NATION", "ARÈNES DE LUTÈCE", "SAINT-ÉTIENNE-DU-MONT", "CHAPELLE DE LA SORBONNE", "VAL-DE-GRÂCE", "SAINT-GERMAIN-DES-PRÉS", "TOUR JEAN-SANS-PEUR", "SAINT-SULPICE", "SAINT-GERVAIS", "PALAIS D’ANTIN",
                      "JARDIN DU LUXEMBOURG", "PALAIS-ROYAL · BASSIN", "PALAIS-ROYAL · COLONNES",
                      "SAINT-GERMAIN-L’AUXERROIS", "FONTAINE SAINT-MICHEL", "BOURSE DE COMMERCE",
                      "RÉPUBLIQUE", "SAINTE-CHAPELLE"}) {
        c.key(SDLK_UP);
        check(std::string_view(ik::parisSites.at(m.popup).name) == name, "New Paris departures");
    }
    c.key(SDLK_UP);
    check(m.popup == 21 && std::string_view(ik::parisSites[m.popup].name) == "CENTRE POMPIDOU",
          "Centre Pompidou follows Les Halles");
    c.key(SDLK_UP);
    check(m.popup == 20 && std::string_view(ik::parisSites[m.popup].name) == "LES HALLES",
          "Les Halles follows Arc de Triomphe without renumbering saved departures");
    c.key(SDLK_UP);
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    check(m.zoom == 2 && m.popup == 19, "Zoom on Arc de Triomphe after wraparound");
    c.pad(SDL_GAMEPAD_BUTTON_NORTH);
    check(m.filter == Model::Timed && m.popup == 19, "Access trials from gamepad");
    c.key(SDLK_TAB, true);
    c.key(SDLK_L);
    check(ik::english && m.popup == 19 && m.tab == FlightPlan, "Language change in popup");
    c.key(SDLK_SPACE);
    check(m.s.site == 19 && m.popup == -1 && c.result == Stay, "Space confirms popup only");
    c.key(SDLK_RETURN);
    c.key(SDLK_DOWN, false, true);
    check(m.popup == 20, "Repeat arrow reaches Les Halles");
    c.key(SDLK_DOWN, false, true);
    check(m.popup == 21, "Repeat arrow reaches Centre Pompidou");
    for (int site = 22; site < int(ik::parisSites.size()); ++site) {
        c.key(SDLK_DOWN, false, true);
        check(m.popup == site, "Repeat arrow reaches the new Paris sites");
    }
    c.key(SDLK_DOWN, false, true);
    check(m.popup == 0, "Repeat arrow");
    c.pad(SDL_GAMEPAD_BUTTON_EAST);
    check(m.s.site == 19 && m.popup == -1 && c.result == Stay, "Cancel popup");
    c.key(SDLK_TAB, true);
    c.key(SDLK_ESCAPE);
    c.key(SDLK_RETURN, false, true);
    check(m.tab == FlightPlan && c.result == Stay, "Ignore held launch key");
    c.pad(SDL_GAMEPAD_BUTTON_START);
    check(c.result == Launch, "Gamepad launch");
    for (int tool = 5; tool <= 9; ++tool) {
        Controls tools({}, true);
        tools.m.switchTab(Tools);
        for (int i = 5; i <= tool; ++i)
            tools.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        tools.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        check(tools.result == tool, "OpenGL tool selection");
    }
}

static void physics() {
    Settings initial;
    initial.map = 1;
    initial.site = 2;
    initial.camera = 2;
    initial.mode = ik::SPORT;
    Controls c(initial, true);
    auto &m = c.m;
    m.switchTab(Input);
    c.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    check(m.tab == Physics && m.s.fpvProfile == Settings::Original, "FPV tab from controller");
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_UP);
    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    check(m.s.fpvProfile == Settings::Expert && m.s.mode == ik::SPORT && m.s.camera == 2 && c.result == Stay,
          "Choosing a profile preserves the flight plan");
    auto change = [&](Member member, int delta = 1) {
        m.row = field(m, member);
        m.change(delta);
    };
    change(&Settings::fpvMotor, -1);
    change(&Settings::fpvThrust);
    change(&Settings::fpvCurve, 2);
    change(&Settings::fpvPage);
    for (int axis = 0; axis < 3; ++axis) {
        check(m.s.fpvAxis == axis, "Expert axis");
        for (auto member : Settings::gains[axis])
            change(member, axis + 1);
        change(&Settings::fpvAxis);
    }
    check(m.s.fpvRollP == 105 && m.s.fpvPitchI == 110 && m.s.fpvYawD == 115, "Independent PID axes");
    change(&Settings::fpvPid);
    change(&Settings::fpvPage, -1);
    check(!m.rows[field(m, &Settings::fpvDrive)].enabled && m.s.fpvDrive, "PID prerequisite");
    change(&Settings::fpvPage, -1);
    change(&Settings::fpvAero);
    for (auto member : {&Settings::fpvLift, &Settings::fpvWash, &Settings::fpvRoll}) {
        check(!m.rows[field(m, member)].enabled, "Inactive aero control");
        change(member);
        check(m.s.*member, "Disabled control preserves preference");
    }
    change(&Settings::fpvAero);
    change(&Settings::fpvPage, -1);
    change(&Settings::fpvPid);
    change(&Settings::fpvPage);
    change(&Settings::fpvWash);
    change(&Settings::fpvProfile, -1);
    change(&Settings::fpvProfile);
    check(!m.s.fpvWash && m.s.fpvRoll && m.s.fpvMotor == 95 && m.s.fpvThrust == 105 && m.s.fpvCurve == 2 &&
              m.s.fpvPitchP == 110,
          "Round trip via Racing preserves Expert");
    c.key(SDLK_3);
    check(m.s.map == 1 && m.s.site == 2 && m.presetIndex() == 2 && c.result == Stay,
          "Prepare Acro on the selected site without taking off");
    c.key(SDLK_UP);
    c.key(SDLK_RETURN);
    check(m.confirmReset && !m.s.fpvWash, "Reset needs confirmation");
    c.key(SDLK_ESCAPE);
    check(!m.confirmReset && m.tab == Physics && !m.s.fpvWash, "Cancel FPV reset");
    c.key(SDLK_RETURN);
    c.key(SDLK_RETURN);
    check(m.s.fpvWash && m.s.fpvYawP == 100 && m.s.fpvPitchI == 100 && m.s.fpvRollD == 100 &&
              m.s.fpvMotor == 100 && m.s.fpvThrust == 100 && m.s.fpvPage == Settings::Air && !m.s.fpvCurve &&
              m.s.fpvProfile == Settings::Expert && m.presetIndex() == 2 && m.s.map == 1 && m.s.site == 2,
          "Reset only Expert values, keep plan and open section");
    for (unsigned flags = 0; flags < 64; ++flags) {
        auto config = m.s;
        config.fpvAero = flags & 1;
        config.fpvPid = (flags >> 1) & 1;
        config.fpvDrive = (flags >> 2) & 1;
        config.fpvLift = (flags >> 3) & 1;
        config.fpvWash = (flags >> 4) & 1;
        config.fpvRoll = (flags >> 5) & 1;
        const auto p = ik::launchFpv(config, {});
        check(p && p->acroAero == bool(flags & 1) && p->acroPid == ((flags & 3) == 3) &&
                  p->acroDrive == ((flags & 7) == 7) && p->acroLift == ((flags & 15) == 15) &&
                  p->acroWash == ((flags & 31) == 31) && p->acroRoll == ((flags & 47) == 47),
              "Dependencies must not enable an unsupported combination");
    }
    ik::Params custom;
    custom.motorTau = .013;
    custom.maxN = 19.;
    custom.kp.z = 1.99;
    m.s.fpvMotor = 70;
    m.s.fpvThrust = 120;
    m.s.fpvRollP = 130;
    const auto limited = ik::launchFpv(m.s, custom);
    check(limited && limited->motorTau == .012 && limited->maxN == 20. && limited->kp.z < 2.,
          "Expert adjustments respect flight.cfg limits");
}

static void optionLists() {
    // A named choice is a list even with just two entries. Only true on/off
    // switches should change immediately when clicked or confirmed.
    for (bool vk : {false, true}) {
        for (int renderer : {Settings::automatic, Settings::gl, Settings::vulkan}) {
            for (int city = 0; city < 3; ++city) {
                for (int lang : {0, 1}) {
                    Settings s;
                    s.language = lang;
                    s.renderer = renderer;
                    s.map = city;
                    Controls c(s, vk);
                    auto &m = c.m;
                    for (int tab = 0; tab < TabCount; ++tab) {
                        m.switchTab(tab);
                        for (int i = 0; i < int(m.rows.size()); ++i) {
                            const auto &r = m.rows[i];
                            if (!r.enabled || r.action != Edit || r.isToggle)
                                continue;
                            auto member = r.field;
                            const int before = m.s.*member;
                            const int selected = r.selected(m.s);
                            const bool slider = r.slider();
                            m.row = i;
                            c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
                            check(c.result == Stay && m.s.*member == before &&
                                      m.popup == (slider ? -1 : selected),
                                  "Selecting a named choice or focusing a slider must not change its value");
                            if (!slider) {
                                c.key(SDLK_DOWN);
                                c.pad(SDL_GAMEPAD_BUTTON_EAST);
                                check(m.popup < 0 && c.result == Stay && m.s.*member == before,
                                      "Cancelling a list preserves the plan");
                            }
                        }
                    }
                }
            }
        }
    }
}

static void constraints() {
    Settings s;
    s.map = 2;
    s.renderer = Settings::gl;
    s.fps = 1;
    Controls c(s, true);
    auto &m = c.m;
    m.switchTab(World);
    check(!m.rows.front().enabled && m.rows.front().choices.front().label == "Classique" &&
              m.rows.back().choices.front().label == "Vulkan requis",
          "Auto OpenGL lake lighting and Christmas availability");
    m.s.glQuality = 2;
    m.rebuild();
    check(m.rows.front().enabled, "High quality enables sun at the lake");
    m.switchTab(Image);
    auto taa = [&]() -> const Row & { return m.rows[field(m, &Settings::taa)]; };
    check(!taa().enabled && !taa().isToggle && m.s.taa, "Unavailable TAA preserves its preference");
    m.chooseMap(0);
    check(taa().enabled && taa().isToggle, "High city supports TAA");
    m.s.camera = 2;
    m.rebuild();
    check(!taa().enabled && taa().choices.front().label == "FPV ou poursuite", "Cinema disables GL TAA");
    m.s.activity = 3;
    m.rebuild();
    check(taa().enabled, "Rivoli forces the FPV camera");
    m.s.scale = 80;
    m.rebuild();
    check(!taa().enabled && m.s.taa, "Low scale disables GL TAA temporarily");
    m.s.activity = 0;
    m.s.renderer = Settings::vulkan;
    m.s.hud = 0;
    m.rebuild();
    check(taa().enabled && !m.rows.back().enabled && !m.rows.back().isToggle && m.s.fps,
          "Hidden HUD suspends the Vulkan FPS counter without erasing it");
    m.row = field(m, &Settings::hud);
    c.key(SDLK_RETURN);
    check(m.rows.back().enabled && m.s.fps && m.s.hud, "HUD restores the counter");

    m.s.renderer = Settings::automatic;
    for (auto focus : {&Settings::fullscreen, &Settings::vsync, &Settings::maxFps}) {
        m.s.map = 2;
        m.s.activity = 4;
        m.rebuild();
        m.row = field(m, focus);
        m.chooseMap(1);
        check(m.s.engine && m.row == field(m, focus == &Settings::vsync ? &Settings::vkQuality : focus),
              "Changing maps across renderers preserves focus or selects Quality");
    }
}

// Draw into system memory and resolve overlapping hit boxes in paint order.
static void mouse() {
    Artwork art;
    for (const auto &photo : art.photo)
        check(!photo.rgb.empty(), "Map preview");
    Canvas canvas(art, 800, 500);
    Controls c({}, true);
    auto &m = c.m;
    auto click = [&](Target target, int index = 0) {
        View v(m, canvas);
        v.draw();
        auto hit = std::find_if(v.hits.begin(), v.hits.end(),
                                [&](auto h) { return h.kind == target && h.index == index; });
        check(hit != v.hits.end(), "Missing mouse target");
        const auto r = hit->rect;
        float x = r.x + r.w * (target == Outside ? .01f : target == RowBody ? .1f : .5f);
        float y = r.y + (target == Panel ? 20.f : r.h * .5f);
        auto top =
            std::find_if(v.hits.rbegin(), v.hits.rend(), [&](auto h) { return h.rect.contains(x, y); });
        check(top != v.hits.rend() && top->kind == target && top->index == index, "Obscured target");
        c.click(*top, x);
    };
    click(SetPreset, 2);
    check(m.s.mode == 3 && c.result == Stay, "Mouse preset never launches flight");
    click(SetPreset, 0);
    click(SetMap, 2);
    click(RowBody, field(m, &Settings::site));
    check(m.popup == 0 && !m.s.site, "Clicking the lake departure opens both piers");
    check(m.previewSite() == ik::clip::Key{2, 0}, "Lake launch video");
    c.key(SDLK_P);
    c.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    check(c.clipAction == 2 && m.popup == 0 && !m.s.site && c.result == Stay, "Local playback only");
    click(Panel);
    check(m.popup == 0, "Clicking in the list header does not dismiss the list");
    click(Pick, 1);
    check(m.s.site == 1 && m.popup < 0 && c.result == Stay, "Choose north pier without taking off");
    click(SetMap, 0);
    click(RowBody, field(m, &Settings::camera));
    click(Pick, Settings::topDown);
    check(m.s.camera == Settings::topDown && m.popup < 0, "Mouse top-down camera");
    click(SetEngine, 0);
    check(m.s.camera == 1, "Top-down falls back to FPV in OpenGL");
    click(SetLang, 1);
    check(!m.s.engine && ik::english, "Mouse renderer and language");
    click(RowBody, field(m, &Settings::site));
    for (int page = 0; page < m.chartPages() && m.popup / m.chartRows() != 18 / m.chartRows(); ++page)
        click(ChartPage, 1);
    click(Pick, 18);
    click(ChartFree, 18);
    check(m.s.site == 18 && m.popup < 0, "Mouse selection");
    click(RowBody, field(m, &Settings::site));
    click(Outside);
    check(m.s.site == 18 && m.popup < 0, "Dismiss popup");
    click(SetTab, Image);
    click(RowBody, field(m, &Settings::maxFps));
    click(Pick, 2);
    check(m.s.maxFps == 120 && m.s.vsync, "Frame cap and vertical sync via mouse");
    click(Decrease, field(m, &Settings::glQuality));
    click(RowBody, field(m, &Settings::scale));
    check(m.s.scale == 100 && m.popup < 0, "Slider label must not change the resolution");
    click(Scale, field(m, &Settings::scale));
    c.slide(c.rail.x - 100);
    check(m.s.scale == 50 && !m.rows[field(m, &Settings::taa)].enabled, "Scale minimum");
    c.slide(c.rail.x + c.rail.w + 100);
    check(m.s.scale == 125 && m.rows[field(m, &Settings::taa)].enabled, "Scale maximum");
    click(SetTab, World);
    click(Increase, field(m, &Settings::light));
    click(SetMap, 2);
    check(m.s.site == 1 && m.s.light == 1, "Restore north pier and adapt blue hour at the lake");
    click(SetTab, Input);
    click(RowBody, field(m, &Settings::rumble));
    check(!m.s.rumble, "Mouse toggle");
    click(SetTab, Physics);
    click(SetPhysics, Settings::Expert);
    click(Scale, field(m, &Settings::fpvMotor));
    c.slide(c.rail.x - 100);
    check(m.s.fpvMotor == 70, "Minimum motor time");
    click(Increase, field(m, &Settings::fpvPage));
    click(RowBody, field(m, &Settings::fpvAxis));
    click(Pick, 2);
    click(Scale, field(m, &Settings::fpvYawD));
    c.slide(c.rail.x + c.rail.w + 100);
    check(m.s.fpvYawD == 130 && m.s.fpvPitchD == 100, "Maximum yaw D with mouse");
    click(RowBody, int(m.rows.size()) - 1);
    check(m.presetIndex() == 2 && c.result == Stay && m.s.fpvYawD == 130, "Mouse Acro setup");
    click(Fly);
    check(c.result == Launch, "Mouse launch");
}

static void audio() {
    Settings s;
    s.mode = ik::ACRO;
    s.track = 6;
    Controls c(s, true);
    c.m.switchTab(Audio);
    check(!c.preview.stream && !SDL_WasInit(SDL_INIT_AUDIO), "Silent menu by default");
    auto listen = [&] {
        c.m.row = -1;
        c.key(SDLK_UP);
        c.key(SDLK_RETURN);
        check(c.m.playing && c.preview.stream && c.preview.player && c.preview.cursor > 0, "Start preview");
        check(std::string_view(SDL_GetCurrentAudioDriver()) == "dummy", "Dummy audio only");
    };
    auto stopped = [&] { check(!c.m.playing && !c.preview.stream && !c.preview.player, "Stop preview"); };
    listen();
    check(std::string_view(c.preview.player->name()) == ik::FlightMusic::catalog[5].name, "Opening track");
    check(SDL_PauseAudioStreamDevice(c.preview.stream) && SDL_ClearAudioStream(c.preview.stream),
          "Pause dummy output");
    c.preview.cursor = Preview::frames;
    check(!c.preview.fill(c.m.s), "No looping when preview has drained");
    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    stopped();
    listen();
    c.m.row = field(c.m, &Settings::track);
    c.key(SDLK_RIGHT);
    stopped();
    listen();
    c.m.row = field(c.m, &Settings::muted);
    c.key(SDLK_RETURN);
    stopped();
    check(!c.m.rows.back().enabled, "Mute disables playback");
    c.key(SDLK_RETURN);
    listen();
    c.key(SDLK_TAB);
    stopped();
    c.m.switchTab(FlightPlan);
    c.m.row = field(c.m, &Settings::mode);
    c.key(SDLK_LEFT);
    check(!c.m.s.track, "Reset incompatible track on switching banks");
}

int main() try {
    check(SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE), "Force dummy audio");
    check(SDL_Init(SDL_INIT_EVENTS), "SDL events");
    persistence();
    frameLimits();
    flightPlan();
    automatic();
    navigation();
    charts();
    unifiedMap();
    physics();
    optionLists();
    constraints();
    mouse();
    audio();
    check(!SDL_WasInit(SDL_INIT_VIDEO), "No window or GPU required");
    SDL_Quit();
    std::cout << "Launcher: settings, all sites, controls, CPU view and dummy audio OK\n";
} catch (const std::exception &e) {
    std::cerr << "Launcher: " << e.what() << '\n';
    SDL_Quit();
    return 1;
}
