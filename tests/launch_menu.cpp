#include "menu/control.hpp"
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

static void persistence() {
    auto dir = (fs::temp_directory_path() / "ikaros-menu-XXXXXX").string();
    check(mkdtemp(dir.data()), "Temporary directory");
    const auto path = fs::path(dir) / "settings" / "test.cfg";
    Settings s;
    const auto defaults = Settings::load(path);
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
    for (auto f : Settings::fields)
        check(stored.*f.member == s.*f.member, f.key);

    s.map = 1;
    s.site = 14;
    s.weather = 2;
    check(s.save(path), "Replace settings");
    stored = Settings::load(path);
    check(stored.site == 0 && stored.weather == 1 && stored.activity == 0, "Invalid Perth options");
    s.engine = 1;
    for (int view = 0; view <= Settings::topDown; ++view) {
        s.camera = view;
        check(s.save(path) && Settings::load(path).camera == view, "Remember Vulkan camera");
    }
    const Settings inFlight = Settings::load(path);
    auto other = inFlight;
    other.volume = 16;
    check(other.save(path) && inFlight.rememberCamera(2, path), "Save camera on return");
    stored = Settings::load(path);
    check(stored.camera == 2 && stored.volume == 16, "Camera overwrote an unrelated setting");
    check(inFlight.rememberCamera(0, path) && Settings::load(path).camera == 2,
          "A stale session overwrote a newer camera selection");
    check(!s.save(path / "nested.cfg"), "Refuse a file as settings directory");
    std::ofstream(path) << "unknown=1\nno equals\nlanguage=1\nengine=-1\nmap=9\nscale=60x\n"
                           "muted=2\nsite=9999999999999999999\nvolume=17\nvolume=101\n";
    stored = Settings::load(path);
    check(stored.language == 1 && stored.volume == 17 && !stored.muted && !stored.site &&
              stored.engine == Settings{}.engine && stored.map == Settings{}.map &&
              stored.scale == Settings{}.scale,
          "Skip malformed fields independently");
    for (int engine : {0, 1}) {
        std::ofstream(path) << "engine=" << engine << "\nmap=1\nsite=4\n";
        auto legacy = Settings::load(path);
        check(legacy.renderer == engine && legacy.site == 4, "Respect explicit pre-Auto renderer");
        check(legacy.save(path) && Settings::load(path).renderer == engine, "Migrate old profile");
    }
    Model trip({}, true);
    trip.s.site = 18;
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
    check(again.s.engine && again.s.site == 18 && again.s.camera == Settings::topDown,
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
        check(visited == 27, "Site count");
        m.chooseMap(0);
        m.row = field(m, &Settings::activity);
        input.key(SDLK_LEFT);
        check(m.s.activity == (engine ? 2 : 3) && !m.rows[field(m, &Settings::site)].enabled,
              "Rivoli activity and fixed departure");
        if (!engine)
            check(!m.rows.back().enabled && m.rows.back().choices.front().label == "FPV",
                  "Rivoli time trial requires FPV");
        m.chooseMap(2);
        check(!m.s.activity, "Drop incompatible activity");
        m.switchTab(Image);
        m.row = field(m, &Settings::hud);
        input.key(SDLK_RETURN);
        check(!m.s.hud && m.rows[field(m, &Settings::fps)].enabled == !engine,
              "FPS counter depends on HUD only with Vulkan");
        m.switchTab(World);
        for (int quality : {0, 1, 2}) {
            m.s.vkQuality = quality;
            m.rebuild();
            check(m.rows.back().enabled == (engine && quality > 0), "Christmas follows dynamic world");
        }
    }
}

static void automatic() {
    Controls c({}, true);
    auto &m = c.m;
    check(m.s.engine == 1 && m.s.renderer == Settings::automatic && m.s.vkQuality == 1,
          "Default medium Vulkan");
    m.row = field(m, &Settings::vkQuality);
    c.key(SDLK_LEFT);
    m.switchTab(Image);
    check(m.s.vkQuality == 0 && m.rows.front().selected(m.s) == 0, "Quick quality mirrors Graphics");
    m.switchTab(FlightPlan);
    m.s.site = 12;
    m.s.camera = Settings::topDown;
    m.row = field(m, &Settings::activity);
    c.key(SDLK_LEFT);
    check(m.s.activity == 3 && !m.s.engine && m.s.departure() == 16 && m.s.renderer == 2, "Route time trial");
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
    check(m.popup == 10, "Second column of Paris sites");
    c.key(SDLK_UP);
    c.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    check(m.popup == 18, "Short final column");
    c.pad(SDL_GAMEPAD_BUTTON_NORTH);
    c.key(SDLK_TAB);
    check(ik::english && m.popup == 18 && m.tab == FlightPlan, "Language change in popup");
    c.key(SDLK_SPACE);
    check(m.s.site == 18 && m.popup == -1 && c.result == Stay, "Space confirms popup only");
    c.key(SDLK_RETURN);
    c.key(SDLK_DOWN, false, true);
    check(m.popup == 0, "Repeat arrow");
    c.pad(SDL_GAMEPAD_BUTTON_EAST);
    check(m.s.site == 18 && m.popup == -1 && c.result == Stay, "Cancel popup");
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
    for (auto focus : {&Settings::fullscreen, &Settings::vsync}) {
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
        float x = r.x + r.w * (target == RowBody || target == Outside ? .1f : .5f);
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
    click(Pick, 18);
    check(m.s.site == 18 && m.popup < 0, "Mouse selection");
    click(RowBody, field(m, &Settings::site));
    click(Outside);
    check(m.s.site == 18 && m.popup < 0, "Dismiss popup");
    click(SetTab, Image);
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
    flightPlan();
    automatic();
    navigation();
    optionLists();
    constraints();
    mouse();
    audio();
    check(!SDL_WasInit(SDL_INIT_VIDEO), "No window or GPU required");
    SDL_Quit();
    std::cout << "Launcher: settings, 27 sites, controls, CPU view and dummy audio OK\n";
} catch (const std::exception &e) {
    std::cerr << "Launcher: " << e.what() << '\n';
    SDL_Quit();
    return 1;
}
