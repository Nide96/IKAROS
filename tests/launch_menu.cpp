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

static void eastParis() {
    Artwork art;
    check(art.chart(0).w == 2688 && art.chart(0).h == 2048, "Missing eastern street raster");
    Settings settings;
    settings.engine = Settings::vulkan;
    settings.map = 0;
    Controls controls(settings, true);
    auto &m = controls.m;
    Canvas canvas(art, 1536, 960);
    for (auto name : {"Rue de Belleville", "Place Gambetta", "Rue Montgallet", "Rue de Ménilmontant",
                      "Place Léon Blum", "Rue de la Roquette", "Rue de Charonne"}) {
        controls.key(SDLK_M);
        View v(m, canvas);
        v.draw();
        auto area = std::find_if(v.hits.begin(), v.hits.end(), [](const Hit &h) { return h.kind == ChartArea; });
        check(m.canPickStreet() && area != v.hits.end(), "Missing Paris map hit region");
        Chart chart(area->rect, 0, m.chartAnchor, 0, &m);
        const auto id = ik::nav::search(name, 1).at(0);
        const auto &place = ik::nav::places()[id];
        const auto marker = chart.project({place.x, 0., place.z});
        const float x = marker.x + 15, y = marker.y + 15;
        const auto p = chart.unproject(x, y);
        check(std::hypot(p.x - place.x, p.z - place.z) < .01, "Map inverse projection");
        const auto top = std::find_if(v.hits.rbegin(), v.hits.rend(),
                                      [&](const Hit &h) { return h.rect.contains(x, y); });
        check(top != v.hits.rend() && (top->kind == ChartStreet || top->kind == ChartArea),
              "Eastern street blocked by numbered pad");
        controls.click(*top, x, y);
        check(m.street.id == id && m.street.validation.ok && m.s.streetId == -1 && controls.result == Stay,
              "Map click must preview a safe street without committing it");
        m.closeStreet(false);
    }
    controls.key(SDLK_M);
    const Rect r{0, 72, canvas.w - 369, canvas.h - 144};
    Chart chart(r, 0, m.chartAnchor, 0, &m);
    const auto outside = chart.project({8470, 0, -350});
    controls.click({r, ChartArea}, outside.x + 15, outside.y + 15);
    check(!m.street.open() && !controls.notice.empty() && m.chartOpen(), "Outside click became a departure");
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
        // Saussure used to disappear above the atlas after the two
        // Batignolles bridge departures were added. Exercise both layouts.
        for (auto [w, h] : {std::pair{960, 540}, {1920, 1200}, {1280, 1024}, {3440, 1440}}) {
            const float scale = std::min(w / 1220.f, h / 800.f);
            for (float sidebar : {0.f, 369.f}) {
                Chart chart({0, 72, w / scale - sidebar, h / scale - 144}, city, 0, 0);
                for (size_t i = 0; i < pads.size(); ++i) {
                    auto p = chart.pins.at(i);
                    check(chart.shown(p), "Overview keeps every launch site visible");
                    for (size_t j = 0; j < i; ++j) {
                        auto q = chart.pins[j];
                        check(std::abs(p.x - q.x) >= p.w || std::abs(p.y - q.y) >= p.h,
                              "Distinct marker targets in overview");
                    }
                }
            }
        }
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
        m.focusSite(track.site);
        if (track.circuit()) {
            input.key(SDLK_SLASH);
            input.searchText(track.fr);
        }
        check(m.chartTrial() == id && m.previewSite().site == track.site, "Missing course on launch map");
        const int item = m.popup;
        Canvas canvas(art, 1280, 800);
        View chart(m, canvas);
        chart.draw();
        auto button = std::find_if(chart.hits.begin(), chart.hits.end(), [&](const Hit &h) {
            return h.kind == ChartTrial && h.index == item;
        });
        check(button != chart.hits.end(), "Missing trial button");
        auto row = std::find_if(chart.hits.begin(), chart.hits.end(), [&](const Hit &h) {
            return h.kind == Pick && h.index == item;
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
        check(m.row == field(m, &Settings::trial) && m.rows[m.row].choices.size() == (track.map ? 2 : 19),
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
    check(m.matches.size() == ik::parisSites.size(), "All Paris departures");
    static_assert(ik::parisSites.size() <= 30 * std::size(ik::LaunchSettings::parisGroups));
    for (int pad = 60; pad < int(ik::parisSites.size()); ++pad) {
        m.s.starGroup(0, pad) ^= 1 << (pad % 30);
        check(m.s.starred(0, pad) && !m.s.starred(0, pad-30) && !m.s.starred(0, pad-60) &&
                  (pad < 90 || !m.s.starred(0, pad-90)),
              "Quays and passages have independent favorites");
        m.s.starGroup(0, pad) ^= 1 << (pad % 30);
    }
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
    check(m.matches.size() == 19, "Paris races only");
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

static void sharedDeparture() {
    const int pad = ik::passage_site::panoramas, sprint = ik::trialAt(0, pad);
    check(sprint >= 0 && std::string_view(ik::cityTrials[sprint].key) == "panoramas-v1",
          "Panoramas keeps the original sprint");
    Settings settings;
    settings.site = pad;
    Controls c(settings, true);
    auto &m = c.m;
    c.key(SDLK_M);
    check(m.chartTrial() == sprint, "Default timed shortcut from free flight");
    c.key(SDLK_TAB);
    check(m.chartTrial() == sprint, "Retain the sprint on entering the trials list");
    c.key(SDLK_DOWN);
    const int circuit = m.chartTrial();
    check(circuit >= 0 && ik::cityTrials[circuit].circuit() && m.previewSite() == ik::clip::Key{0, pad},
          "Second route at the same departure");
    Artwork art;
    Canvas canvas(art, 960, 540);
    for (int zoom : {0, 3}) {
        m.zoomBy(zoom);
        View chart(m, canvas);
        chart.draw();
        auto pin = [&](int item) {
            auto hit = std::find_if(chart.hits.begin(), chart.hits.end(), [&](const Hit &h) {
                return h.kind == Marker && h.index == item;
            });
            check(hit != chart.hits.end(), "Both Panoramas courses have a clickable pin");
            return *hit;
        };
        auto a = pin(pad), b = pin(m.popup);
        check(std::abs(a.rect.x - b.rect.x) >= 30 || std::abs(a.rect.y - b.rect.y) >= 30,
              "Shared site has distinct hit areas");
        c.click(a, a.rect.x);
        check(m.chartTrial() == sprint, "Reach Panoramas sprint from circuit map");
        c.click(b, b.rect.x);
        check(m.chartTrial() == circuit, "Reach circuit from the sprint");
    }
    c.key(SDLK_F);
    c.key(SDLK_S);
    c.key(SDLK_RETURN);
    check(m.s.activity == 3 && m.s.trial == circuit && m.s.trialSector == 1 && m.s.starred(0, pad),
          "Select circuit practice and share the site favorite");
    c.key(SDLK_M);
    check(m.chartTrial() == circuit && m.sector == 1, "Restore circuit sector on map");
    c.key(SDLK_X);
    check(m.s.activity == 0 && m.s.site == pad, "Free-flight shortcut uses the physical site");
    c.key(SDLK_M);
    c.key(SDLK_L);
    c.key(SDLK_SLASH);
    c.searchText("three glass roofs");
    check(m.matches.size() == 1 && m.chartTrial() == circuit, "Search additional course by English name");
    c.pad(SDL_GAMEPAD_BUTTON_WEST);
    check(m.s.activity == 3 && m.s.trial == circuit && m.s.trialSector == 0, "Controller selects the circuit");
    c.key(SDLK_M);
    c.key(SDLK_TAB);
    check(m.matches.size() == 1 && m.popup == pad && m.chartTrial() == sprint, "One favorite per site");
    c.key(SDLK_X);
    check(m.s.trial == sprint && m.s.activity == 3, "Original sprint still accessible");
}

static void hallesCircuit() {
    Settings settings;
    settings.map = 1;
    settings.parisSite = 20;
    settings.perthSite = 3;
    settings.trialSector = 2;
    selectCircuit(settings, "ventre-sport-v1");
    check(settings.trial == 17 && settings.activity == 3 && !settings.map && !settings.trialSector &&
              settings.site == 20 && settings.departure() == 57 && settings.perthSite == 3,
          "Halles menu shortcut starts at Saint-Eustache and keeps both free-flight pads");
    const auto &track = ik::cityTrials[settings.trial];
    check(track.ventre() && ik::trialAt(0, 57) == 17, "Saint-Eustache trial shortcut");
    for (auto query : {"ventre de paris", "belly of paris", "saint eustache", "les halles", "canopée",
                       "Canopy", "patio", "chatelet"}) {
        Controls c(settings, true);
        auto &m = c.m;
        c.key(SDLK_M);
        c.key(SDLK_SLASH);
        c.searchText(query);
        check(m.matches.size() == 1 && m.chartTrial() == 17 && m.previewSite() == ik::clip::Key{0, 57},
              "Halles landmarks resolve to the Sport circuit on the trial map");
    }
    Artwork art;
    Canvas panel(art, 960, 540);
    for (int sector : {0, 1, 2}) {
        settings.language = sector == 1;
        settings.trialSector = sector;
        Controls c(settings, true);
        auto &m = c.m;
        c.key(SDLK_M);
        check(m.zoom == 3 && m.sector == sector && m.chartTrial() == 17, "Open the remaining Halles course");
        Chart chart({0, 72, 851, 656}, 0, m.chartAnchor, m.zoom, &m);
        int points = 0;
        Chart::routePoints(track, sector, [&](ik::V p) {
            check(chart.shown(chart.project(p)), "Show the complete Halles route including all bends");
            ++points;
        });
        check(points == int(ik::ventre::nodes.size()) - ik::ventre::marks[track.markForGate(sector)],
              "Map follows all bends from the selected Halles gate");
        View altitude(m, panel);
        altitude.clipState = SitePreview::Missing;
        altitude.draw();
        check(std::none_of(altitude.hits.begin(), altitude.hits.end(),
                           [](const Hit &h) { return h.kind == ClipArea; }),
              "No playback controls over the Halles altitude profile");
        c.key(SDLK_RETURN);
        check(m.s.trial == 17 && m.s.trialSector == sector && m.s.site == 20,
              "Return from the map without changing sector or pad");
    }
    selectCircuit(settings, "verrieres-sport-v1");
    check(settings.trial == 16 && !settings.trialSector && settings.departure() == ik::passage_site::panoramas,
          "The Trois Verrières shortcut remains available");
}

static void destinations() {
    Settings preset;
    preset.map = 1;
    preset.site = preset.perthSite = 3;
    preset.activity = 3;
    preset.mode = 4;
    selectNavigation(preset);
    check(!preset.map && !preset.activity && preset.site == ik::passage_site::grandCerf &&
              preset.parisSite == preset.site && preset.perthSite == 3 && preset.mode == 4 &&
              ik::nav::places().at(preset.destination).name == "Rue Montorgueil",
          "Navigation shortcut uses the named destination and preserves Perth and the flight mode");
    Artwork art;
    Canvas screen(art, 1220, 800);
    for (int language : {0, 1}) {
        Settings s;
        s.language = language;
        s.site = s.parisSite = 20;
        Controls c(s, true);
        auto &m = c.m;
        auto dir = (fs::temp_directory_path() / "ikaros-favorites-XXXXXX").string();
        check(mkdtemp(dir.data()), "Temporary favorites directory");
        m.favorites.file = fs::path(dir) / "local" / "navigation-favorites.txt";
        auto click = [&](Target k, int index = 0) {
            View v(m, screen);
            v.draw();
            auto it = std::find_if(v.hits.begin(), v.hits.end(),
                                   [&](const Hit &h) { return h.kind == k && h.index == index; });
            check(it != v.hits.end(), "Destination action exists");
            const auto r = it->rect;
            const auto x = r.x + r.w / 2, y = r.y + r.h / 2;
            auto top = std::find_if(v.hits.rbegin(), v.hits.rend(),
                                    [&](const Hit &h) { return h.rect.contains(x, y); });
            check(top != v.hits.rend() && top->kind == k && top->index == index,
                  "Destination action is clickable");
            c.click(*top, x);
        };
        check(!m.destination(-1) && !m.destination(int(ik::nav::places().size())), "Invalid destination IDs");
        c.key(SDLK_N);
        check(m.editingDestination && m.typing && m.chartOpen() && !m.previewSite().valid(),
              "Destination opens with keyboard focus and no launch clip");
        c.searchText("MontorgueiLé");
        c.key(SDLK_BACKSPACE);
        check(m.proposed() && m.proposed()->name == "Rue Montorgueil" && m.s.destination == -1,
              "Search streets without changing the saved plan");
        c.key(SDLK_RETURN);
        check(!m.chartOpen() && !m.typing && !m.editingDestination && m.s.destination == preset.destination &&
                  m.s.departure() == 20 && m.s.parisSite == 20 && c.result == Stay,
              "Choosing a street keeps the launch pad and waits for takeoff");
        click(OpenDestination);
        check(m.proposed() && m.proposed()->name == "Rue Montorgueil", "Selected street comes first");
        c.key(SDLK_DOWN);
        check(m.suggestion == 1, "Keyboard selects the next suggestion");
        c.key(SDLK_ESCAPE);
        check(!m.chartOpen() && m.s.destination == preset.destination, "Cancel returns to flight plan");
        c.key(SDLK_M);
        click(OpenDestination);
        c.searchText("zzzzzzzzzzzz");
        c.key(SDLK_RETURN);
        check(m.editingDestination && !m.proposed() && m.s.destination == preset.destination,
              "No match cannot overwrite destination");
        click(DestinationCancel);
        check(m.chartOpen() && !m.editingDestination && m.s.destination == preset.destination,
              "Cancel returns to the departure map");
        click(OpenDestination);
        c.searchText("Montorgueil");
        click(DestinationReset);
        c.searchText("Rivoli");
        // "Rivoli" also finds landmarks. Select the street by its visible name.
        const auto street = std::find_if(m.suggestions.begin(), m.suggestions.end(), [&](int id) {
            const auto *place = m.destination(id);
            return place && place->name == "Rue de Rivoli";
        });
        check(street != m.suggestions.end() && m.suggestions.size() > 1, "Rivoli offers several choices");
        const int row = int(street - m.suggestions.begin()), target = *street;
        if (m.suggestion == row)
            c.key(SDLK_DOWN);
        click(DestinationRow, row);
        check(m.proposed() && m.proposed()->name == "Rue de Rivoli" && m.s.destination == preset.destination,
              "Mouse previews the selected street without changing the saved destination");
        click(DestinationSet);
        check(!m.chartOpen() && m.s.destination == target && m.s.departure() == 20,
              "Mouse confirms the new destination only");
        click(OpenDestination);
        click(DestinationRemove);
        check(!m.chartOpen() && m.s.destination == -1 && m.s.site == 20, "Clear by mouse");
        c.key(SDLK_N);
        c.key(SDLK_RETURN);
        c.key(SDLK_N);
        c.key(SDLK_DELETE);
        check(!m.chartOpen() && m.s.destination == -1 && m.s.site == 20, "Clear by keyboard");

        check(!fs::exists(m.favorites.file.parent_path()), "Browsing does not create a profile");
        c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
        c.pad(SDL_GAMEPAD_BUTTON_START);
        check(m.editingDestination && m.typing, "Start opens destinations on the free-flight map");
        c.searchText("rue montorgueil");
        c.pad(SDL_GAMEPAD_BUTTON_NORTH);
        check(m.favorites.contains(preset.destination) && !m.favoriteError && m.s.destination == -1,
              "Favorite is saved without changing the route");
        c.pad(SDL_GAMEPAD_BUTTON_WEST);
        check(m.favoritesOnly && m.suggestions == m.favorites.ids && m.suggestions.size() == 1,
              "Controller filters favorites");
        click(DestinationFavorite);
        check(m.suggestions.empty() && !m.proposed() && !m.favoriteError, "Remove the last favorite");
        c.key(SDLK_RETURN);
        check(m.editingDestination && m.typing, "Cannot confirm an empty list");
        click(DestinationFilter);
        c.searchText("rue de rivoli");
        c.key(SDLK_F2);
        c.key(SDLK_F2, false, true);
        check(!m.favoritesOnly && m.favorites.contains(target), "Repeat must not undo the keyboard shortcut");
        c.key(SDLK_ESCAPE);
        c.key(SDLK_ESCAPE);

        // Simulate another flight writing the same file while the menu is away.
        ik::nav::Favorites flight;
        flight.file = m.favorites.file;
        check(flight.load() && flight.ids == std::vector<int>{target}, "Named favorite survives a new session");
        check(flight.toggle(preset.destination), "Add in-flight favorite");
        for (int id = 0; id < 8; ++id)
            check(flight.toggle(id), "Store more favorites than fit on one screen");
        std::ofstream(flight.file, std::ios::app) << "Rue de Rivoli\r\nInvalid name\n\n";
        c.key(SDLK_N);
        c.key(SDLK_TAB);
        check(m.favoritesOnly && m.suggestions == flight.ids && m.suggestions.size() == 10,
              "Reload after flight ignores duplicate and stale entries");
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_UP);
        check(m.suggestion == 9, "Up wraps to the last favorite");
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        check(m.suggestion == 2, "Left goes back one page");
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(m.suggestion == 9, "Right returns to the last favorite");
        click(DestinationRow, 8);
        check(m.suggestions.at(m.suggestion) == 6, "Scrolled favorite is visible and clickable");
        c.searchText("montorgueil");
        check(m.suggestions == std::vector<int>{preset.destination}, "Filter a long favorite list by name");
        c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        check(!m.chartOpen() && m.s.destination == preset.destination && m.s.site == 20 && c.result == Stay,
              "Controller selects the saved destination only");
        c.key(SDLK_N);
        c.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
        check(m.s.destination == -1 && m.favorites.ids == flight.ids, "Clearing guidance preserves favorites");
        check(!flight.toggle(-1) && !flight.toggle(int(ik::nav::places().size())), "Reject invalid favorites");
        m.favorites.file = dir;
        c.key(SDLK_N);
        c.key(SDLK_F2);
        check(m.favoriteError && m.favorites.ids == flight.ids && fs::is_directory(dir),
              "Unwritable profile keeps the current list and reports a failure");
        fs::remove_all(dir);
    }
    for (int map : {0, 1, 2}) {
        Settings s;
        s.map = map;
        s.activity = map ? 0 : 3;
        Controls c(s, true);
        c.key(SDLK_N);
        check(!c.m.editingDestination && !c.m.chartOpen(),
              "No destination shortcut for trials or other maps");
    }
}

static void sentierCircuit() {
    const int pad = ik::passage_site::grandCerf, sprint = ik::trialAt(0, pad);
    check(sprint >= 0 && std::string_view(ik::cityTrials[sprint].key) == "grandcerf-v1",
          "Grand-Cerf keeps the original sprint");
    Settings settings;
    settings.map = 1;
    settings.parisSite = 20;
    settings.perthSite = 3;
    settings.trialSector = 2;
    selectCircuit(settings, "sentier-sport-v1");
    const int id = settings.trial;
    const auto &track = ik::cityTrials.at(id);
    check(id == 18 && track.sentier() && settings.activity == 3 && !settings.map && !settings.trialSector &&
              settings.site == 20 && settings.departure() == pad && settings.perthSite == 3,
          "Sentier shortcut preserves both free-flight pads");
    for (auto query : {"secrets du sentier", track.en, "Grand-Cerf", "Bourg-l’Abbé", "bourg l'abbe",
                       "passage du Caire", "Cairo", "rue Saint-Denis", "place du Caire", "rue de Palestro",
                       "Réaumur", "Catwalks"}) {
        Controls c(settings, true);
        auto &m = c.m;
        c.key(SDLK_M);
        c.key(SDLK_SLASH);
        c.searchText(query);
        check(m.chartTrial() == id && std::count(m.matches.begin(), m.matches.end(), m.trialItem(id)) == 1,
              "Find Sentier from the trial list by either name and each gallery");
    }
    Artwork art;
    Canvas panel(art, 960, 540);
    for (int sector : {0, 1, 2}) {
        settings.language = sector == 1;
        settings.trialSector = sector;
        Controls c(settings, true);
        auto &m = c.m;
        c.key(SDLK_M);
        check(m.zoom == 3 && m.sector == sector && m.chartTrial() == id && m.routeProfile() &&
                  !m.previewSite().valid(),
              "The remaining Sentier profile replaces the sprint clip");
        Chart chart({0, 72, 851, 656}, 0, m.chartAnchor, m.zoom, &m);
        int node = ik::sentier::marks.at(track.markForGate(sector));
        Chart::routePoints(track, sector, [&](ik::V p) {
            check(p == ik::sentier::nodes.at(node++) && chart.shown(chart.project(p)),
                  "Sentier chart follows all gallery turns");
        });
        check(node == int(ik::sentier::nodes.size()), "Sentier chart reaches the end of the Caire");
        View altitude(m, panel);
        altitude.clipState = SitePreview::Playing;
        altitude.draw();
        check(std::none_of(altitude.hits.begin(), altitude.hits.end(),
                           [](const Hit &h) { return h.kind == ClipArea; }),
              "No playback controls over the Sentier altitude profile");
        c.key(SDLK_RETURN);
        check(m.s.trial == id && m.s.trialSector == sector && m.s.site == 20,
              "Return from the map without changing the route, sector or pad");
    }
    settings.trialSector = 0;
    Controls c(settings, true);
    auto &m = c.m;
    c.key(SDLK_M);
    c.key(SDLK_F);
    c.key(SDLK_UP);
    check(m.chartTrial() == sprint && m.previewSite() == ik::clip::Key{0, pad} && m.s.starred(0, pad),
          "Sprint and Sentier share one favorite and retain separate chart entries");
    c.key(SDLK_DOWN);
    c.pad(SDL_GAMEPAD_BUTTON_BACK);
    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    check(m.s.activity == 3 && m.s.trial == id && m.s.trialSector == 1 && m.s.departure() == pad,
          "Controller selects the second Sentier sector");
}

static void tuileriesCircuit() {
    const auto &track = ik::cityTrials.at(19);
    check(track.tunnel() && ik::trialAt(0, 60) == 19 && track.markCount() == 8,
          "Tuileries appended after Sentier, accessible from Port du Louvre");
    check(track.mark(0) == ik::tuileries::point(8.) &&
              track.mark(1) == ik::tuileries::point(ik::tuileries::entrance) &&
              track.mark(6) == ik::tuileries::point(ik::tuileries::end) &&
              track.mark(7) == ik::tuileries::point(ik::tuileries::end + 28.),
          "Start at the murals, cross both portals, finish in daylight");
    for (int renderer : {Settings::gl, Settings::vulkan}) {
        Settings s;
        s.map = 1;
        s.parisSite = 20;
        s.perthSite = 3;
        s.renderer = s.engine = renderer;
        selectCircuit(s, "tuileries-sport-v1");
        check(s.trial == 19 && s.activity == 3 && !s.map && s.site == 20 && s.departure() == 60 &&
                  s.perthSite == 3 && s.engine == renderer && s.supports(3),
              "Tuileries shortcut preserves renderer and both free-flight pads");
        for (auto query : {track.fr, track.en, "fresques", "murals", "street art", "Port du Louvre", "61"}) {
            Controls c(s, true);
            c.key(SDLK_M);
            c.key(SDLK_SLASH);
            c.searchText(query);
            check(c.m.chartTrial() == 19, "Find the tunnel by name, murals or site");
        }
        for (int sector : {0, 1, 2}) {
            s.trialSector = sector;
            Controls c(s, true);
            c.key(SDLK_M);
            auto &m = c.m;
            check(m.chartTrial() == 19 && m.routeProfile() && !m.previewSite().valid() && m.sector == sector,
                  "Show the tunnel profile instead of the Port du Louvre clip");
            Chart chart({0, 72, 851, 656}, 0, m.chartAnchor, m.zoom, &m);
            int i = ik::tuileries_trial::marks.at(track.markForGate(sector));
            Chart::routePoints(track, sector, [&](ik::V p) {
                check(p == ik::tuileries_trial::nodes.at(i++) && chart.shown(chart.project(p)),
                      "Tuileries chart must follow the tunnel bends");
            });
            check(i == int(ik::tuileries_trial::nodes.size()), "Tuileries chart reaches the finish");
            c.key(SDLK_RETURN);
            check(m.s.trial == 19 && m.s.trialSector == sector && m.s.site == 20, "Keep sector and free pad");
        }
    }
}

static void cathedralCircuit() {
    const auto &track = ik::cityTrials.at(20);
    check(track.cathedral() && track.markCount() == 12 && ik::trialAt(0, 60) == 19 &&
              track.startPosition() == ik::cityTrials[19].startPosition(),
          "The long circuit shares the Louvre launch without replacing the original tunnel trial");
    for (int renderer : {Settings::gl, Settings::vulkan}) {
        Settings s;
        s.parisSite = 12;
        s.renderer = s.engine = renderer;
        selectCircuit(s, "cathedrale-sport-v1");
        check(s.trial == 20 && s.activity == 3 && s.site == 12 && s.departure() == 60 &&
                  s.engine == renderer && s.supports(3), "Cathedral shortcut preserves renderer and pad");
        for (auto query : {track.fr, track.en, "cathédrale", "Notre Dame", "Pont Neuf", "Vert-Galant",
                           "Quai des Orfèvres", "Saint-Michel", "Petit-Pont"}) {
            Controls c(s, true);
            c.key(SDLK_M);
            c.key(SDLK_SLASH);
            c.searchText(query);
            check(c.m.chartTrial() == 20, "Find the cathedral by name, bridge or riverbank");
        }
        for (int sector : {0, 1, 2}) {
            s.trialSector = sector;
            Controls c(s, true);
            c.key(SDLK_M);
            auto &m = c.m;
            check(m.chartTrial() == 20 && m.routeProfile() && !m.previewSite().valid() && m.sector == sector,
                  "Cathedral circuit has a dedicated altitude profile");
            Chart chart({0, 72, 851, 656}, 0, m.chartAnchor, m.zoom, &m);
            int i = ik::cathedrale::marks.at(track.markForGate(sector));
            Chart::routePoints(track, sector, [&](ik::V p) {
                check(p == ik::cathedrale::nodes.at(i++) && chart.shown(chart.project(p)),
                      "Cathedral route follows both river bends");
            });
            check(i == int(ik::cathedrale::nodes.size()), "Cathedral chart reaches the parvis");
            c.key(SDLK_RETURN);
            check(m.s.trial == 20 && m.s.trialSector == sector && m.s.site == 12, "Keep sector and free pad");
        }
    }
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
    for (int mission : {Settings::blueHour, Settings::trainFollow, Settings::lastTrain, Settings::parisMystery}) {
        Settings chosen;
        chosen.engine = chosen.renderer = Settings::gl;
        chosen.parisStars = 1 << 8;
        selectParisMission(chosen, mission);
        check(chosen.save(path), "Persist one Vulkan flight with an OpenGL preference");
        Controls reopened(Settings::load(path), true);
        check(reopened.m.s.renderer == Settings::gl && reopened.m.s.engine == Settings::vulkan &&
                  reopened.m.s.activity == mission, "Reopen the selected Vulkan mission");
        reopened.showHome();
        reopened.key(SDLK_V);
        check(reopened.m.s.engine == Settings::gl && reopened.m.s.save(path),
              "Free flight restores OpenGL even after a restart");
        const auto free = Settings::load(path);
        check(!free.activity && free.renderer == Settings::gl && free.engine == Settings::gl &&
                  free.parisStars == chosen.parisStars, "Preserve renderer and favorites across flights");
    }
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
    for (auto name : {"TUNNEL DES TUILERIES", "RUE DIDOT", "RUE DES PLANTES", "PONT CARDINET", "PONT DE LA RUE LEGENDRE",
                      "BOULEVARD DES BATIGNOLLES", "PETITE CEINTURE • JEAN-MOULIN",
                      "PONT DE LA RUE LA CONDAMINE", "PONT DE LA RUE DES DAMES",
                      "RUE VERCINGÉTORIX", "PORTIQUES D’ORLÉANS", "RUE DU MOULIN-DES-LAPINS",
                      "RUE FERNAND-HOLWECK", "RUE CHRISTINE-DE-PISAN", "RUE DE SABLONVILLE",
                      "TAPISSERIES • SAUSSURE", "RUE DES TAPISSERIES", "PASSAGE PONCELET",
                      "PASSAGE DOISY", "GEFFROY-DIDELOT • DAMES", "GEFFROY-DIDELOT • BATIGNOLLES",
                      "PONT NEUF • BAS SUD", "PONT NEUF • BAS NORD", "QUAI DES ORFÈVRES", "QUAI DE L’HORLOGE",
                      "CITÉ GERMAIN-PILON", "PASSAGE DES ABBESSES", "RUE DE SEINE", "COUR DU COMMERCE", "RUE DE NEVERS",
                      "PASSAGE DAUPHINE", "RUE RAMBUTEAU", "PONT ALEXANDRE III", "PORT DE SOLFÉRINO", "PORT DU LOUVRE",
                      "PORT DES INVALIDES", "PORTE DU LOUVRE", "SAINT-EUSTACHE", "RUE MONTMARTRE", "MONTORGUEIL", "PASSAGE DU PRADO", "GALERIE VÉRO-DODAT", "PASSAGE DU CAIRE", "PASSAGE BRADY", "GALERIE COLBERT", "GALERIE VIVIENNE", "PASSAGE VERDEAU", "PASSAGE JOUFFROY", "PASSAGE DES PANORAMAS",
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

static void parisMission(int id) {
    const bool rail = id == Settings::trainFollow;
    const auto target = rail ? ToggleTrain : TogglePhoto;
    const auto shortcut = rail ? SDLK_T : SDLK_H;
    const auto pad = rail ? SDL_GAMEPAD_BUTTON_RIGHT_STICK : SDL_GAMEPAD_BUTTON_BACK;
    Artwork art;
    Canvas canvas(art, 960, 540);
    for (int language : {0, 1}) {
        Settings s;
        s.language = language;
        s.site = s.parisSite = 16;
        s.mode = rail ? 0 : 4;
        s.camera = 2;
        s.hud = 0;
        s.weather = s.wind = 1;
        s.light = rail ? 2 : 1;
        s.vkQuality = rail && language ? Settings::Eco : Settings::Extreme110;
        s.destination = 0;
        s.track = rail ? 3 : 6;
        Controls c(s, true);
        auto &m = c.m;
        auto button = [&](Target target) {
            View v(m, canvas);
            v.pad = v.sony = language;
            v.draw();
            auto it = std::find_if(v.hits.rbegin(), v.hits.rend(), [&](auto &h) { return h.kind == target; });
            check(it != v.hits.rend(), "Mission button reachable");
            c.click(*it, it->rect.x + 5);
        };
        button(target);
        const auto flight = m.s.forFlight();
        check(flight.activity == id && flight.engine == Settings::vulkan && !flight.map &&
                  flight.camera == 1 && flight.hud && !flight.wind && !flight.weather &&
                  flight.site == m.s.departure() && !flight.track && !m.canNavigate(),
              "Fixed Paris FPV mission with clear weather, HUD and no navigation overlay");
        if (rail) {
            check(flight.site == 0 && flight.mode == 4 && flight.light == 1 && flight.sportMusic() &&
                      flight.dynamicWorld() && flight.vkQuality == (language ? Settings::Balanced : Settings::Extreme110),
                  "Saint-Lazare uses Sport, sunlight and moving trains");
            check(std::string_view(departureName(m.s)).find("Saint-Lazare") != std::string_view::npos,
                  "Dedicated train departure never displays the generic site name");
            auto &quality = m.rows[field(m, &Settings::vkQuality)];
            check(quality.choices[quality.selected(m.s)].value == flight.vkQuality,
                  "Selected quality matches effective mission quality");
        } else {
            check(flight.site == 1 && !flight.mode && flight.light == 2 && flight.vkQuality == Settings::Extreme110,
                  "Trocadero photo flight uses GPS and blue hour");
            check(!m.rows[field(m, &Settings::site)].enabled, "Fixed photo takeoff");
        }
        button(OpenChart);
        check(m.missionMap, "Expand the mission map");
        View chart(m, canvas);
        chart.draw();
        check(!chart.hits.empty(), "Expanded mission map has a return control");
        c.pad(SDL_GAMEPAD_BUTTON_EAST);
        check(!m.missionMap && c.result == Stay, "Close mission map without quitting");
        c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
        check(m.missionMap, "Controller expands the mission map");
        c.key(SDLK_M);
        c.pad(pad);
        for (auto f : Settings::fields)
            check(m.s.*f.member == s.*f.member, "Mission exit restores the free-flight plan");
        c.key(shortcut);
        check(m.s.activity == id, "Keyboard mission shortcut");
        button(target);
        m.row = field(m, &Settings::activity);
        c.key(SDLK_RIGHT);
        c.key(SDLK_RIGHT);
        if (rail)
            c.key(SDLK_RIGHT);
        check(m.s.activity == id, "Mission in regular activity list");
        c.pad(SDL_GAMEPAD_BUTTON_START);
        check(c.result == Launch, "Start launches the mission");
    }
    Settings preset;
    preset.map = 1;
    preset.site = 3;
    preset.parisSite = 14;
    preset.renderer = preset.engine = Settings::gl;
    if (rail)
        selectTrainFollow(preset);
    else
        selectBlueHour(preset);
    check(preset.activity == id && !preset.map && preset.site == 14 && preset.perthSite == 3 &&
              preset.engine == Settings::vulkan && !preset.supports(id, Settings::gl),
          "Direct mission preset selects Paris Vulkan and retains both free-flight pads");
    Controls missing(preset, false);
    missing.key(SDLK_SPACE);
    check(missing.result == Stay && !missing.m.canLaunch() && missing.m.s.activity == id,
          "Unavailable Vulkan never silently launches free flight");
    missing.key(shortcut);
    check(missing.m.canLaunch() && !missing.m.s.activity && missing.m.s.engine == Settings::gl,
          "Explicit mission exit restores automatic renderer selection");
    for (int map : {1, 2}) {
        preset.map = map;
        check(!preset.supports(id), "Mission restricted to Paris");
    }
}

static void streetTakeoff() {
    Settings s;
    s.site = s.parisSite = 16;
    s.mode = 4;
    s.destination = ik::nav::search("Rue de Rivoli", 1).front();
    const int montorgueil = ik::nav::search("Rue Montorgueil", 1).front();
    Settings gl = s;
    gl.renderer = gl.engine = Settings::gl;
    selectStreet(gl);
    Controls preset(gl, true);
    preset.m.startStreet(true);
    check(preset.m.street.open() && preset.m.s.engine == Settings::gl,
          "Street preview opens without changing the OpenGL profile");
    preset.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    check(preset.m.s.streetLaunch() && preset.m.s.engine == Settings::vulkan &&
              preset.m.s.renderer == Settings::gl && preset.result == Stay,
          "Confirming a custom takeoff temporarily selects Vulkan");
    selectStreet(s);
    Controls c(s, true);
    auto &m = c.m;
    auto &draft = m.street;
    m.startStreet(true);
    check(draft.id == montorgueil && draft.validation.ok && draft.point.height == 5,
          "Montorgueil opens with a checked five-metre launch");
    Artwork art;
    Canvas canvas(art, 960, 540);
    View view(m, canvas);
    view.draw();
    auto pin = std::find_if(view.hits.begin(), view.hits.end(), [](auto &h) { return h.kind == StreetPoint; });
    check(pin != view.hits.end(), "Map accepts precise launch points");
    const auto initial = draft.point;
    c.click(*pin, pin->rect.x + pin->rect.w * .5 + 3, pin->rect.y + pin->rect.h * .5);
    c.pad(SDL_GAMEPAD_BUTTON_NORTH);
    c.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    check(draft.point.x > initial.x && draft.point.height == 6 && draft.point.heading == initial.heading + 5,
          "Mouse and pad adjust the same preview");
    c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    check(m.suggestions.size() > 4000 && m.suggestion == 7, "Pad can page through the street directory");
    c.searchText("Rivoli");
    check(m.editingDestination && !m.suggestions.empty() &&
              std::all_of(m.suggestions.begin(), m.suggestions.end(), ik::street_launch::validStreet),
          "Street search excludes landmarks");
    c.key(SDLK_RETURN);
    check(!m.editingDestination && draft.open() && draft.id != montorgueil, "Change launch street");
    c.key(SDLK_ESCAPE);
    for (auto f : Settings::fields)
        check(m.s.*f.member == s.*f.member, "Cancel leaves the whole flight plan untouched");
    m.startStreet(true);
    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
    check(m.s.streetLaunch() && m.s.streetId == montorgueil && m.s.destination == s.destination &&
              m.s.mode == 4 && m.s.forFlight().mode == 0 && m.s.site == 16 && c.result == Stay,
          "Street launch uses GPS without overwriting destination, mode or official pad");
    auto dir = (fs::temp_directory_path() / "ikaros-street-XXXXXX").string();
    check(mkdtemp(dir.data()), "Temporary street settings directory");
    const auto path = fs::path(dir) / "street.cfg";
    check(m.s.save(path), "Save street plan");
    const auto saved = Settings::load(path);
    fs::remove_all(dir);
    for (auto f : Settings::fields)
        check(m.s.*f.member == saved.*f.member, "Street plan survives restart");
    Controls missing(saved, false);
    missing.key(SDLK_SPACE);
    check(missing.result == Stay && !missing.m.canLaunch(), "Vulkan unavailable blocks street launch");
    c.key(SDLK_U);
    for (int n = 0; n < 3; ++n)
        c.key(SDLK_RIGHT, true);
    const int fallback = draft.validation.fallback;
    check(draft.open() && !draft.validation.ok && fallback >= 0, "Off-street point offers a fallback");
    c.key(SDLK_RETURN);
    c.key(SDLK_SPACE);
    check(c.result == Stay && draft.open() && m.s.streetLaunch(), "Never launch or switch pads silently");
    c.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    check(c.result == Stay && !draft.open() && !m.s.streetLaunch() && m.s.site == fallback &&
              m.s.destination == s.destination,
          "Explicit fallback only updates the plan");
    c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
    c.pad(SDL_GAMEPAD_BUTTON_START);
    c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
    check(draft.open() && draft.id == s.destination && draft.validation.ok,
          "Controller opens the editor with the current destination");
    c.pad(SDL_GAMEPAD_BUTTON_START);
    check(c.result == Launch && m.s.streetLaunch() && !draft.open(), "Start flies from the approved point");
}

static void passportUI() {
    Artwork art;
    Canvas compact(art,960,540);
    for (int language : {0,1}) {
        Settings s;
        s.language = language;
        s.map = 1;
        s.mysteryLevel = 2;
        Controls c(s,true);
        c.showHome();
        c.pad(SDL_GAMEPAD_BUTTON_NORTH);
        auto &m = c.m;
        check(m.passportPage && m.passportPage->tab == PassportPage::Overview, "Open passport from home");
        for (int i=0; i<4; ++i) {
            check(m.passportPage->tab == i, "Passport shoulder tabs");
            View v(m,compact);
            v.pad = true;
            v.sony = !language;
            v.draw();
            for(auto &hit:v.hits)
                check(hit.rect.x>=0 && hit.rect.y>=0 && hit.rect.x+hit.rect.w<=compact.w+.1 &&
                      hit.rect.y+hit.rect.h<=compact.h+.1, "Passport bounds");
            if (i<3) c.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        }
        check(!m.passportPage->reveal, "Hide undiscovered views by default");
        c.pad(SDL_GAMEPAD_BUTTON_WEST);
        check(m.passportPage->pins.size()==50, "Explicitly reveal 50 locations");
        c.pad(SDL_GAMEPAD_BUTTON_EAST);
        check(!m.passportPage && m.home==Model::Passport && m.s.map==1 && m.s.mysteryLevel==2,
              "Close passport without changing the flight");
        c.key(SDLK_K);
        c.key(SDLK_TAB);
        for (int id=0; id<ik::passport::Profile::total; ++id) {
            m.passportPage->record=id;
            c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
            check(!m.passportPage && c.result==Stay && m.home<0,"Record opens a briefing");
            if (id<50)
                check(m.mysteryBook() && m.s.mysteryId==id,"Mystery selected from records");
            else if (id < PassportPage::firstTrial)
                check(m.s.activity == (id == PassportPage::photos ? Settings::blueHour
                                     : id == PassportPage::train ? Settings::trainFollow : Settings::lastTrain),
                      "Mission from records");
            else {
                const int idx = id - PassportPage::firstTrial;
                check(m.s.activity == 3 && m.s.trial == idx && m.s.map == ik::cityTrials[idx].map,
                      "Trial selected from records");
            }
            c.showHome();
            c.key(SDLK_K);
            c.key(SDLK_RIGHT);
        }
    }
}

// Exercise the actual confirm action as well as the button drawn on a compact
// screen. Replace only the in-memory snapshot so local records cannot bias it.
static void passportSuggestions() {
    Artwork art;
    Canvas screen(art, 960, 540);
    for (int language : {0, 1}) {
        auto scenario = [&](bool available, int renderer, int photos, int missions, int trials,
                            int expected) {
            Settings settings;
            settings.language = language;
            settings.renderer = renderer;
            Controls c(settings, available);
            auto &m = c.m;
            c.showHome();
            if (language)
                c.pad(SDL_GAMEPAD_BUTTON_NORTH);
            else
                c.key(SDLK_K);
            check(m.passportPage.has_value(), "Passport opens with either renderer");
            auto &page = *m.passportPage;
            auto &p = page.profile;
            p = {};
            page.pictures.clear();
            p.found = photos;
            p.races = trials;
            p.completed = photos + missions + trials;
            for (int i = 0; i < photos; ++i)
                p.photos[i].autonomy = 1;
            if (missions >= 1)
                p.blue.medal = ik::Medal::Silver;
            if (missions >= 2)
                p.train.medal = ik::Medal::Silver;
            if (missions >= 3)
                p.lastTrain.medal = ik::Medal::Silver;
            for (int i = 0; i < trials; ++i) {
                p.trials[i].seconds = 10.;
                p.trials[i].medal = i == 2 ? ik::Medal::Bronze : ik::Medal::Gold;
            }
            p.rank = int(std::upper_bound(p.thresholds.begin(), p.thresholds.end(), p.completed) -
                         p.thresholds.begin()) - 1;
            p.next = p.rank + 1 == int(p.thresholds.size()) ? 0 : p.thresholds[p.rank + 1];
            page.setPins(false);
            auto confirm = [&] {
                if (language)
                    c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
                else
                    c.key(SDLK_RETURN);
            };
            auto canConfirm = [&] {
                View view(m, screen);
                view.pad = language;
                view.draw();
                return std::any_of(view.hits.begin(), view.hits.end(), [](const Hit &h) {
                    return h.kind == MysteryKey && h.index == SDLK_RETURN;
                });
            };
            if (!available) {
                c.key(SDLK_TAB);
                for (int id : {0, PassportPage::photos, PassportPage::train, PassportPage::lastTrain}) {
                    page.record = id;
                    check(!canConfirm(), "Locked record has no launch action");
                    confirm();
                    check(m.passportPage && page.record == id && c.result == Stay,
                          "A locked record must not open another activity");
                }
                c.key(SDLK_RIGHT);
                for (int tab : {PassportPage::Album, PassportPage::Map}) {
                    check(page.tab == tab && !canConfirm(), "Empty photo tabs must never offer a race");
                    confirm();
                    check(m.passportPage && page.tab == tab, "Stay on the locked photo page");
                    c.key(SDLK_RIGHT);
                }
            }
            if (renderer == Settings::gl && available) {
                c.key(SDLK_TAB);
                page.record = PassportPage::train;
                check(canConfirm(), "Manual OpenGL still permits an explicit Vulkan mission choice");
                c.key(SDLK_LEFT);
            }
            check(canConfirm(), "Passport always offers a playable next activity");
            confirm();
            check(!m.passportPage && m.home < 0 && c.result == Stay && m.canLaunch(),
                  "Confirm prepares a playable briefing without starting a flight");
            if (expected >= PassportPage::firstTrial) {
                const int idx = expected - PassportPage::firstTrial;
                check(m.s.activity == 3 && m.s.trial == idx && !m.s.trialSector &&
                          m.s.map == ik::cityTrials[idx].map,
                      "Prefer unfinished trials, then improve the weakest medal");
                if (!available || renderer == Settings::gl)
                    check(m.s.engine == Settings::gl, "OpenGL recommendations must work on OpenGL");
                check(m.s.renderer == renderer, "A recommendation must preserve the preferred renderer");
            } else if (expected < PassportPage::photos)
                check(m.mysteryBook() && m.s.mysteryId == expected, "Next undiscovered place");
            else
                check(m.s.activity == (expected == PassportPage::photos ? Settings::blueHour
                                     : expected == PassportPage::train ? Settings::trainFollow : Settings::lastTrain),
                      "After the photo book, suggest the remaining missions before trials");
        };
        constexpr int trial = PassportPage::firstTrial;
        scenario(false, Settings::automatic, 0, 0, 0, trial);
        scenario(false, Settings::vulkan, 0, 0, 1, trial + 1);
        scenario(false, Settings::automatic, 0, 0, 19, trial + 19);
        scenario(false, Settings::automatic, 0, 0, 20, trial + 20);
        scenario(false, Settings::automatic, 0, 0, int(ik::cityTrials.size()), trial + 2);
        scenario(true, Settings::gl, 0, 0, 0, trial);
        scenario(true, Settings::automatic, 1, 0, 0, 1);
        scenario(true, Settings::automatic, 50, 0, 0, PassportPage::photos);
        scenario(true, Settings::automatic, 50, 1, 0, PassportPage::train);
        scenario(true, Settings::automatic, 50, 2, 0, PassportPage::lastTrain);
        scenario(true, Settings::automatic, 50, 3, 1, trial + 1);
        scenario(true, Settings::automatic, 50, 3, 19, trial + 19);
        scenario(true, Settings::automatic, 50, 3, int(ik::cityTrials.size()), trial + 2);
    }
}

static void rendererRecovery() {
    for (int language : {0, 1}) {
        for (int activity : {Settings::blueHour, Settings::trainFollow, Settings::lastTrain, Settings::parisMystery, 0}) {
            Settings plan;
            plan.language = language;
            plan.activity = activity;
            plan.site = plan.parisSite = 16;
            plan.mysteryId = 14;
            if (!activity) {
                plan.streetId = ik::nav::search("Rue Montorgueil", 1).front();
                plan.streetX = 41768;
                plan.streetZ = -8330;
            }
            for (auto key : {SDLK_V, SDLK_C, SDLK_P}) {
                Controls c(plan, true);
                auto &m = c.m;
                const auto before = m.s;
                c.offerOpenGL();
                check(m.home >= 0 && !c.notice.empty() && c.result == Stay,
                      "Vulkan failure offers a choice instead of launching a substitute");
                for (auto f : Settings::fields)
                    check(m.s.*f.member == before.*f.member, "Offer preserves the complete pending plan");
                c.key(key);
                check(c.result == Stay && m.home < 0, "Review the plan before any retry");
                if (key == SDLK_P) {
                    check(m.s.activity == activity && m.s.streetId == before.streetId &&
                              m.s.engine == Settings::vulkan && m.s.mysteryId == before.mysteryId,
                          "Keep the original exclusive activity available for correction");
                } else {
                    check(m.s.engine == Settings::gl && m.canLaunch() && !m.s.streetLaunch() &&
                              m.s.activity == (key == SDLK_C ? 3 : 0) && m.s.renderer == before.renderer,
                          "Explicit alternative prepares an OpenGL trial or standard takeoff");
                }
            }
        }
    }
}

static void firstFlights() {
    Artwork art;
    check(!art.photo[3].rgb.empty() && !art.photo[4].rgb.empty() && !art.photo[5].rgb.empty(), "First-flight screenshots missing");
    for (bool vk : {false, true})
        for (int lang : {0, 1}) {
            Settings s;
            s.map = 1;
            s.site = s.perthSite = 3;
            s.parisSite = 60;
            s.parisStars4 = 16;
            s.renderer = Settings::automatic;
            s.vkQuality = Settings::Eco;
            s.mode = 4;
            s.weather = s.wind = 1;
            s.hud = 0;
            s.camera = 2;
            s.language = lang;
            Controls c(s, vk);
            c.showHome();
            auto &m = c.m;
            const auto prior = m.s;
            auto same = [&] {
                for (auto &f : Settings::fields)
                    check(m.s.*f.member == prior.*f.member, "First flight overwrote the personal plan");
            };
            m.home = Model::Discover;
            for (auto item : Model::homeOrder) {
                check(m.home == item, "Tab must reach every card");
                c.key(SDLK_TAB);
            }
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            check(m.home == Model::LastTrain, "Find the metro opposite Iena");
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            check(m.home == Model::TimedRuns, "Move to time trials");
            c.key(SDLK_UP);
            c.key(SDLK_LEFT);
            c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
            c.key(SDLK_RETURN, false, true);
            check(m.intro == Settings::Iena && c.result == Stay, "Held key skipped Iena briefing");
            const auto a = m.introPlan();
            check(!a.map && !a.site && !a.activity && !a.mode && a.hud && a.camera == 1 && a.light == 1 &&
                  !a.weather && !a.wind && a.streetId == -1 && a.destination == -1 && a.engine == vk &&
                  a.rememberCamera(2, "absent.cfg"), "Wrong GPS plan or camera persisted");
            c.pad(SDL_GAMEPAD_BUTTON_EAST);
            check(m.home == Model::Discover && !m.intro && c.result == Stay, "Lost focus on cancel");
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            c.pad(SDL_GAMEPAD_BUTTON_START);
            check(m.intro == Settings::Tunnel && m.introPlan().site == ik::tunnelPad &&
                  (!vk || m.introPlan().dynamicWorld()), "Free tunnel access");
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            const auto b = m.introPlan();
            check(m.intro == Settings::Sprint && b.activity == 3 && !b.trialSector && b.mode == 4 &&
                  std::string_view(ik::cityTrials[b.trial].key) == "tuileries-sport-v1", "Wrong sprint");
            c.key(SDLK_ESCAPE);
            check(m.home == Model::Tunnel && !m.intro, "Tunnel cancel lost focus");
            c.key(SDLK_U);
            c.key(SDLK_S);
            c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
            check(c.result == Launch && m.intro == Settings::Sprint, "Confirm sprint");
            same();
            for (auto [w, h] : {std::pair{960,540}, {1280,800}, {1920,1200}}) {
                Canvas canvas(art, w, h);
                for (auto k : {Settings::None, Settings::Iena, Settings::Tunnel, Settings::Sprint}) {
                    m.intro = k;
                    m.home = k == Settings::Tunnel || k == Settings::Sprint ? Model::Tunnel : Model::Discover;
                    View view(m, canvas);
                    view.pad = view.sony = lang;
                    view.draw();
                    for (auto &hit : view.hits)
                        check(hit.rect.x >= 0 && hit.rect.y >= 0 && hit.rect.x + hit.rect.w <= canvas.w &&
                              hit.rect.y + hit.rect.h <= canvas.h, "Clipped first-flight button");
                    if (const char *dir = std::getenv("IKAROS_MENU_PROOFS"); vk && dir) {
                        auto path = fs::path(dir) / (std::to_string(w) + "-" + std::to_string(lang) + "-" +
                                                   std::to_string(k) + ".png");
                        png_image image{};
                        image.version = PNG_IMAGE_VERSION;
                        image.width = w;
                        image.height = h;
                        image.format = PNG_FORMAT_BGRA;
                        auto pixels = canvas.pixels;
                        for (auto &pixel : pixels)
                            pixel |= 0xff000000u;
                        check(png_image_write_to_file(&image, path.c_str(), false, pixels.data(), 0, nullptr),
                              "Cannot save menu proof");
                    }
                }
            }
        }
}

static void homeCategories() {
    Artwork art;
    Canvas compact(art, 960, 540);
    for (int language : {0, 1}) {
        Settings s;
        s.language = language;
        s.site = s.parisSite = 16;
        s.destination = 7;
        s.mode = 4;
        s.mysteryId = 14;
        Controls c(s, true);
        auto &m = c.m;
        auto hit = [&](SDL_Keycode key) {
            View view{m, compact};
            view.pad = view.sony = language;
            view.draw();
            const auto card = std::find_if(view.hits.begin(), view.hits.end(), [&](const Hit &h) {
                return h.kind == MysteryKey && h.index == int(key);
            });
            check(card != view.hits.end(), "Missing home or photo button");
            c.click(*card, card->rect.x + 5, card->rect.y + 5);
        };
        c.showHome();
        hit(SDLK_D);
        check(m.photoMenu == 0 && !m.s.activity, "Photo category only previews");
        View grid(m, compact);
        grid.draw();
        int photoCount = 0;
        for (auto &tile : grid.hits) {
            if (tile.kind != PhotoTile)
                continue;
            check(tile.index == photoCount++ && tile.rect.x >= 0 && tile.rect.y >= 0 &&
                  tile.rect.x + tile.rect.w <= compact.w && tile.rect.y + tile.rect.h <= compact.h,
                  "All photo tiles fit the compact view");
        }
        check(photoCount == 25, "First page of photo challenges");
        c.pad(SDL_GAMEPAD_BUTTON_WEST);
        check(m.photoCursor == 39 && m.s.mysteryId == 14, "Second page without changing the mission");
        View more(m, compact);
        more.draw();
        for (auto &tile : more.hits)
            if (tile.kind == PhotoTile)
                check(tile.index == photoCount++, "Second page in catalogue order");
        check(photoCount == 50, "Both pages include every mystery");
        c.key(SDLK_PAGEUP);
        check(m.photoCursor == 14, "Return to the first page with keyboard");
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        check(m.photoCursor == 19 && m.s.mysteryId == 14, "Preview must not change the mission");
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_UP);
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(m.photoMenu == 1, "Select Blue Hour");
        c.pad(SDL_GAMEPAD_BUTTON_EAST);
        check(m.home == Model::Photos && m.photoMenu < 0 && !m.s.activity && m.s.site == 16,
              "Back to home without changing the flight");
        c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        hit(SDLK_H);
        check(m.home < 0 && m.photoMenu < 0 && m.s.activity == Settings::blueHour &&
                  m.s.forFlight().light == 2 && m.s.forFlight().camera == 1 && c.result == Stay,
              "Blue Hour opens the correct flight plan");
        hit(SDLK_D);
        hit(SDLK_J);
        check(m.mysteryBook() && m.s.mysteryId == 14, "Direct switch to journal");
        hit(SDLK_D);
        c.key(SDLK_ESCAPE);
        check(m.mysteryBook() && m.photoMenu < 0, "Cancel returns to journal");
        c.key(SDLK_ESCAPE);
        c.key(SDLK_ESCAPE);
        check(m.home == Model::Photos && c.result == Stay, "Plan returns home");
        hit(SDLK_V);
        check(m.home < 0 && !m.s.activity && m.s.mode == 4 && m.s.destination == 7 && m.s.site == 16,
              "Free flight keeps the pilot's settings");
        c.key(SDLK_ESCAPE);
        hit(SDLK_C);
        check(m.chartOpen() && m.filter == Model::Timed && m.s.activity == 3 && m.hasMatch(),
              "Time trials opens the filtered map");
        c.key(SDLK_ESCAPE);
        c.key(SDLK_ESCAPE);
        hit(SDLK_M);
        const auto metro = m.s.forFlight();
        check(m.home < 0 && metro.activity == Settings::lastTrain && metro.mode == 4 && metro.light == 2 &&
                  !metro.site && metro.camera == 1 && metro.hud && !metro.weather && !metro.wind &&
                  metro.destination == -1 && !metro.christmas && metro.dynamicWorld() && metro.sportMusic() &&
                  std::string_view(departureName(m.s)).find("Barbès") != std::string_view::npos,
              "Line 2 starts in Sport FPV at blue hour");
        c.key(SDLK_M);
        check(m.missionMap, "Expand the metro map");
        c.pad(SDL_GAMEPAD_BUTTON_EAST);
        c.key(SDLK_ESCAPE);
        check(m.home == Model::LastTrain, "Return to the metro card");
        hit(SDLK_T);
        check(m.home < 0 && m.s.activity == Settings::trainFollow && m.s.forFlight().mode == 4,
              "Train opens the Sport briefing");
        c.key(SDLK_ESCAPE);
        hit(SDLK_P);
        check(m.home < 0 && m.tab == FlightPlan && m.s.activity == Settings::trainFollow, "Keep last plan");
        c.key(SDLK_ESCAPE);
        c.key(SDLK_D);
        c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        c.pad(SDL_GAMEPAD_BUTTON_START);
        check(c.result == Launch && m.s.activity == Settings::blueHour, "Launch blue hour with the pad");

        s.mysteryId = 0;
        Controls browse(s, true);
        browse.showHome();
        browse.key(SDLK_D);
        browse.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        check(browse.m.photoMenu == 1, "Right shoulder selects Blue Hour");
        browse.pad(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        for (int col = 0; col < 5; ++col) {
            if (col)
                browse.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            for (int row = 0; row < 10; ++row) {
                browse.pad(SDL_GAMEPAD_BUTTON_SOUTH);
                check(browse.m.mysteryBook() && browse.m.s.mysteryId == row * 5 + col,
                      "Pad selects the highlighted photo");
                browse.key(SDLK_D);
                browse.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            }
        }
        Settings metroPlan = s;
        metroPlan.vkQuality = language ? Settings::Eco : Settings::Extreme110;
        metroPlan.christmas = metroPlan.weather = metroPlan.wind = 1;
        metroPlan.hud = 0;
        Controls dispatch(metroPlan, true);
        dispatch.showHome();
        dispatch.key(SDLK_M);
        const auto launch = dispatch.m.s.forFlight();
        check(launch.vkQuality == (language ? Settings::Balanced : Settings::Extreme110) &&
                  launch.hud && !launch.christmas && !launch.weather && !launch.wind &&
                  dispatch.m.s.vkQuality == metroPlan.vkQuality && dispatch.m.s.christmas &&
                  dispatch.m.s.weather && dispatch.m.s.wind && !dispatch.m.s.hud,
              "M2 keeps the saved quality and weather, including after an Eco override");
        if (language)
            dispatch.pad(SDL_GAMEPAD_BUTTON_START);
        else
            dispatch.key(SDLK_SPACE);
        check(dispatch.result == Launch && dispatch.m.s.activity == Settings::lastTrain &&
                  dispatch.m.s.engine == Settings::vulkan, "Space or Start launches the M2 mission");

        s.map = 1;
        s.renderer = s.engine = Settings::gl;
        Controls gl(s, true);
        gl.showHome();
        gl.key(SDLK_D);
        gl.key(SDLK_J);
        check(gl.m.mysteryBook() && gl.m.s.engine == Settings::vulkan && gl.m.s.map == 0 &&
                  gl.m.s.renderer == Settings::gl, "Photo entry keeps the OpenGL preference");
        gl.showHome();
        gl.key(SDLK_V);
        check(!gl.m.s.activity && gl.m.s.engine == Settings::gl,
              "Free flight restores OpenGL after photography");
        gl.showHome();
        gl.key(SDLK_T);
        check(gl.m.s.activity == Settings::trainFollow && gl.m.s.engine == Settings::vulkan &&
                  gl.m.s.renderer == Settings::gl, "Train entry uses Vulkan without changing preference");
        gl.showHome();
        gl.key(SDLK_V);
        check(!gl.m.s.activity && gl.m.s.engine == Settings::gl,
              "Free flight restores OpenGL after train tracking");
        gl.showHome();
        gl.pad(SDL_GAMEPAD_BUTTON_WEST);
        check(gl.m.intro == Settings::Iena, "West opens the Iena briefing");
        gl.pad(SDL_GAMEPAD_BUTTON_EAST);
        gl.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
        check(gl.m.s.activity == Settings::lastTrain && gl.m.s.engine == Settings::vulkan &&
                  gl.m.s.renderer == Settings::gl, "L3 opens the metro without changing the saved renderer");
        gl.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
        check(gl.m.missionMap, "L3 expands the metro map");
        gl.pad(SDL_GAMEPAD_BUTTON_EAST);
        gl.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
        check(!gl.m.s.activity && gl.m.s.engine == Settings::gl, "R3 leaves the metro for free flight");
        gl.showHome();
        gl.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
        check(gl.m.home < 0 && !gl.m.s.activity && gl.result == Stay, "R3 from home opens free flight");
        Controls unavailable(s, false);
        unavailable.showHome();
        unavailable.key(SDLK_M);
        check(!unavailable.notice.empty() && unavailable.m.home == Model::LastTrain &&
                  unavailable.result == Stay && !unavailable.m.s.activity, "Metro reports missing Vulkan");
        unavailable.key(SDLK_D);
        unavailable.key(SDLK_H);
        check(unavailable.m.photoMenu >= 0 && unavailable.result == Stay && !unavailable.m.s.activity &&
                  unavailable.m.s.map == 1, "Missing Vulkan keeps photo cards visible without launching");
        unavailable.key(SDLK_ESCAPE);
        unavailable.key(SDLK_T);
        check(!unavailable.notice.empty() && unavailable.m.home >= 0, "Train reports missing Vulkan");
    }
}

static void mysteryMissions() {
    Artwork art;
    Canvas compact(art, 960, 540);
    for (int language : {0, 1}) {
        Settings s;
        s.language = language;
        s.site = s.parisSite = 16;
        s.destination = 7;
        s.mode = 4;
        s.wind = s.weather = s.christmas = 1;
        s.light = 2;
        Controls c(s, true);
        auto &m = c.m;
        c.key(SDLK_J);
        check(m.mysteryBook() && !m.canNavigate() && m.s.activity == Settings::parisMystery, "Open journal");
        for (int level = 0; level < 3; ++level) {
            for (int i = 0; i < int(ik::mystery::places.size()); ++i) {
                check(m.s.mysteryId == i && m.s.mysteryLevel == level && !m.s.mysteryStreet, "Browse 150 challenges");
                const auto flight = m.s.forFlight();
                const auto &p = ik::mystery::places[i];
                check(flight.site == p.site && !flight.mode && !flight.weather && !flight.wind &&
                          flight.hud && flight.light == 1 && !flight.christmas && flight.destination == -1,
                      "Mystery selects the designated site, daylight, GPS and clean guidance");
                View v(m, compact);
                check(level ? v.mysteryTitle(i) != p.name() : v.mysteryTitle(i) == p.name(), "Answer visibility");
                if (i == 0 || i == 14 || i == 15 || i == 24 || i == 45 || i == 49) {
                    v.pad = v.sony = language;
                    v.draw();
                    check(std::count_if(v.hits.begin(), v.hits.end(), [](auto &hit) {
                        return hit.kind == MysteryPlace;
                    }) == (i < 45 ? 15 : 5), "Journal page size in compact mode");
                }
                c.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            }
            c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        }
        c.key(SDLK_UP);
        c.key(SDLK_LEFT);
        check(m.s.mysteryId == 49 && m.s.mysteryLevel == 2, "Wrap around");
        c.key(SDLK_ESCAPE);
        check(!m.mysteryBook() && c.result == Stay && m.s.activity == Settings::parisMystery, "Back to plan");
        c.pad(SDL_GAMEPAD_BUTTON_LEFT_STICK);
        check(m.mysteryBook(), "Reopen journal from plan");
        c.pad(SDL_GAMEPAD_BUTTON_NORTH);
        check(m.street.open() && !m.missionMap && m.street.validation.ok, "Choose a personal street");
        c.key(SDLK_N);
        check(m.editingDestination && m.street.open(), "Find street in Mystery");
        c.key(SDLK_ESCAPE);
        c.pad(SDL_GAMEPAD_BUTTON_SOUTH);
        check(m.s.streetLaunch() && m.s.mysteryStreet && m.mysteryBook() && m.s.destination == 7,
              "Confirmed point keeps the flight plan");
        const auto personal = m.s;
        auto dir = (fs::temp_directory_path() / "ikaros-mystery-XXXXXX").string();
        check(mkdtemp(dir.data()), "Temporary mystery settings");
        const auto path = fs::path(dir) / "flight.cfg";
        check(personal.save(path), "Persist mission");
        const auto loaded = Settings::load(path);
        fs::remove_all(dir);
        check(loaded.streetLaunch() && loaded.forFlight().streetLaunch() && loaded.mysteryId == 49 &&
                  loaded.mysteryLevel == 2 && loaded.streetId == personal.streetId, "Restore personal mission");
        c.pad(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
        check(!m.s.streetLaunch() && m.s.departure() == ik::mystery::places[49].site &&
                  m.s.streetId == personal.streetId, "Default mystery departure preserves street profile");
        c.pad(SDL_GAMEPAD_BUTTON_BACK);
        check(!m.s.activity && m.s.mode == 4 && m.s.destination == 7 && m.s.site == 16 &&
                  m.s.light == 2 && m.s.christmas && m.s.wind && m.s.weather, "Restore free-flight preferences");
        Controls unavailable(personal, false);
        unavailable.key(SDLK_SPACE);
        check(unavailable.result == Stay && !unavailable.m.canLaunch(), "No OpenGL fallback for mysteries");
        Controls ready(personal, true);
        ready.pad(SDL_GAMEPAD_BUTTON_START);
        check(ready.result == Launch && ready.m.s.streetLaunch(), "Start a mission from a confirmed street");
    }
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
    eastParis();
    unifiedMap();
    sharedDeparture();
    hallesCircuit();
    sentierCircuit();
    tuileriesCircuit();
    cathedralCircuit();
    destinations();
    streetTakeoff();
    firstFlights();
    homeCategories();
    passportUI();
    passportSuggestions();
    rendererRecovery();
    mysteryMissions();
    parisMission(Settings::blueHour);
    parisMission(Settings::trainFollow);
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
