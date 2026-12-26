#include "launch_gl.hpp"
#include <fstream>

using namespace ik;
namespace fs = std::filesystem;

static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}

static void flights() {
    LaunchSettings s;
    s.renderer = s.engine = LaunchSettings::gl;
    s.camera = 2;
    for (s.map = 0; s.map < 3; ++s.map) {
        const int count = s.siteCounts[s.map];
        s.activity = 0;
        for (s.site = 0; s.site < count; ++s.site) {
            Session g;
            g.tuning.acroAero = true;
            g.tuning.acroTii = 1;
            s.mode = s.site % modeCount;
            launchOpenGL(g, s);
            check(g.page == Page::Fly && g.f.unlimited && !g.autoFly, "free flight");
            check(g.f.acroAirActive() == (s.mode == ACRO && g.f.c.acroAero), "free Acro aerodynamics");
            check(g.f.acro.rate[0] == 379 && g.f.acro.expo[2] == 67 && !g.radio.acro().rate[0],
                  "TII stick defaults are not saved to the device");
            check(g.f.perth == (s.map != 2) && g.f.paris == (s.map == 0), "map");
            check(g.f.departure == unsigned(s.site) && g.f.mode == s.mode && g.camera == 2, "launch");
            check(g.f.anchor == g.f.a.p, "position hold at takeoff");
            const auto pose = g.f.a;
            g.key(SDLK_R);
            check(g.f.a.p == pose.p && g.f.a.q == pose.q && g.f.mode == s.mode, "restart");
            g.key(SDLK_N);
            check(g.f.departure == unsigned((s.site + 1) % count) && g.f.mode == s.mode, "next pad");
            g.key(SDLK_ESCAPE);
            check(g.page == Page::Pause && !g.returningToLauncher(), "pause");
            g.key(SDLK_B);
            check(g.returningToLauncher(), "back to launcher");
        }
        Session demo;
        s.activity = 1;
        s.site = count - 1;
        s.mode = ACRO;
        launchOpenGL(demo, s);
        check(demo.autoFly && demo.f.departure == 0 && demo.f.mode == GPS, "demo defaults");
        demo.key(SDLK_R);
        check(demo.autoFly && demo.f.mode == GPS && demo.camera == 2, "restart demo");
    }
}

static void acroPhysics() {
    LaunchSettings s;
    s.renderer = s.engine = LaunchSettings::gl;
    s.map = 2;
    s.mode = ACRO;
    s.fpvProfile = LaunchSettings::Racing;
    Session g;
    g.tuning = preset(g.initial, 3);
    g.tuning.kp.x = .18;
    g.tuning.acroPid = false;
    g.radio.keyboardAcro.rate[1] = 460;
    g.radio.keyboardAcro.expo[2] = 25;
    launchOpenGL(g, s);
    auto racing = [&] {
        check(g.f.acro.rate == std::array<int, 3>{708, 460, 434} &&
                  g.f.acro.expo == std::array<int, 3>{72, 51, 25},
              "Circuit curve with personal overrides");
        check(g.f.controller().acroPid && g.f.controller().kp == g.initial.kp &&
                  g.f.controller().motorTau == preset(g.initial, 2).motorTau &&
                  g.f.controller().maxN == preset(g.initial, 2).maxN,
              "Racing uses the configured motor and PID response");
        check(g.f.c.kp.x == .18 && g.f.c.pack == g.tuning.pack && !g.tuning.acroPid &&
                  !g.radio.keyboardAcro.rate[0],
              "Workshop, battery and stick profile unchanged");
    };
    racing();
    g.key(SDLK_R);
    racing();
    g.key(SDLK_N);
    racing();
    g.f.select(SPORT);
    check(&g.f.controller() == &g.f.c && !g.f.acroAirActive(), "Restore workshop in Sport");
    g.f.select(ACRO);
    racing();
    s.fpvProfile = LaunchSettings::Original;
    launchOpenGL(g, s);
    check(!g.f.launchAcro && g.f.controller().kp.x == .18 && !g.f.acro.rate[0], "Original workshop restored");
    s.fpvProfile = LaunchSettings::Training;
    s.activity = 8;
    Session editor;
    launchOpenGL(editor, s);
    check(editor.acroEditorParams().controls({}).rate[0] == 379 && !editor.radio.keyboardAcro.rate[0],
          "Calibration starts at the active profile without storing TII values");
    s.activity = 4;
    Session course;
    launchOpenGL(course, s);
    check(!course.f.launchAcro && !course.f.acroAirActive(), "School and course retain their own controller");
    s.activity = 0;
    s.engine = LaunchSettings::vulkan;
    s.renderer = LaunchSettings::automatic;
    s.fpvProfile = LaunchSettings::Expert;
    s.fpvRollP = 115;
    s.fpvWash = 0;
    Session fallback;
    launchOpenGL(fallback, s);
    check(!fallback.f.controller().acroWash && fallback.f.controller().acroRoll &&
              fallback.f.controller().kp.z == fallback.initial.kp.z * 1.15,
          "Expert settings survive Vulkan fallback");
}

static void fallbackFlights() {
    LaunchSettings s;
    s.renderer = LaunchSettings::automatic;
    s.engine = LaunchSettings::vulkan;
    s.weather = 3;
    s.wind = s.hud = 0;
    s.fullscreen = s.muted = 1;
    s.light = 2;
    for (s.map = 0; s.map < 3; ++s.map) {
        s.activity = 0;
        for (s.site = 0; s.site < s.siteCounts[s.map]; ++s.site) {
            s.mode = s.site % modeCount;
            s.camera = s.site % LaunchSettings::topDown;
            Session g;
            launchOpenGL(g, s);
            check(g.page == Page::Fly && g.f.unlimited && !g.autoFly && g.fromLauncher, "fallback flight");
            check(g.f.perth == (s.map != 2) && g.f.paris == (s.map == 0), "fallback map");
            check(g.f.departure == unsigned(s.site) && g.f.mode == s.mode && g.camera == s.camera,
                  "fallback departure, mode and camera");
            check(!g.hud && !g.f.env.breeze && g.fullscreen && g.muted && g.r.weather == 3,
                  "fallback preferences");
            check(g.note == "Vulkan indisponible / OpenGL" && g.noteUntil > g.timer, "French fallback");
        }
        s.activity = 1;
        s.camera = LaunchSettings::topDown;
        s.site = 0;
        Session demo;
        launchOpenGL(demo, s);
        check(demo.autoFly && demo.f.mode == GPS && demo.f.departure == 0, "fallback autopilot");
        check(demo.camera == (s.map == 2 ? 1 : 4), "vertical camera only in cities");
        if (s.map != 2)
            demo.key(SDLK_V);
        check(demo.camera == 1, "return to FPV");
    }

    s.map = 0;
    s.site = 1;
    s.activity = 2;
    s.mode = ACRO;
    s.language = 1;
    check(s.save(), "save Vulkan flight");
    const auto saved = LaunchSettings::load();
    english = true;
    Session rivoli;
    launchOpenGL(rivoli, saved);
    check(rivoli.f.paris && rivoli.f.departure == 16 && !rivoli.autoFly && !rivoli.f.rush.active &&
              rivoli.f.unlimited && rivoli.f.mode == ACRO && rivoli.camera == 4,
          "Vulkan Rivoli demo becomes a free flight at pad 17");
    check(rivoli.note == "OpenGL / Rivoli free flight", "English fallback");
    const auto after = LaunchSettings::load();
    for (auto &field : LaunchSettings::fields)
        check(after.*field.member == saved.*field.member, "Vulkan settings preserved on disk");
    english = false;

    s.renderer = LaunchSettings::vulkan;
    bool refused = false;
    try {
        Session forced;
        launchOpenGL(forced, s);
    } catch (const std::runtime_error &) {
        refused = true;
    }
    check(refused, "explicit Vulkan must not silently switch to OpenGL");
}

static void rivoliWind() {
    LaunchSettings s;
    s.engine = LaunchSettings::gl;
    s.activity = 3;
    for (bool windy : {false, true}) {
        s.wind = windy;
        Session g;
        launchOpenGL(g, s);
        g.key(SDLK_ESCAPE);
        g.key(SDLK_K);
        g.key(SDLK_DOWN);
        g.key(SDLK_DOWN);
        check(g.page == Page::Config && g.setting == 2 && !g.windEnabled(), "Rivoli displays calm wind");
        g.key(SDLK_RIGHT);
        check(!g.windEnabled() && g.f.env.breeze == windy && g.note == "Rivoli   /   Sport sans vent",
              "Rivoli keeps the free-flight wind setting locked");
        g.key(SDLK_ESCAPE);
        g.key(SDLK_ESCAPE);
        g.key(SDLK_F4);
        check(!g.f.rush.active && g.windEnabled() == windy, "Restore wind on leaving Rivoli");
        g.key(SDLK_T);
        check(g.windEnabled() != windy, "Wind adjustable again in free flight");
    }
}

static void settings() {
    LaunchSettings s;
    s.renderer = s.engine = LaunchSettings::gl;
    s.camera = LaunchSettings::topDown;
    Session manual;
    launchOpenGL(manual, s);
    check(manual.camera == 1 && manual.page == Page::Fly && !manual.noteUntil, "manual OpenGL");
    s.camera = 2;
    s.renderer = LaunchSettings::automatic; // Auto can select OpenGL when Vulkan is not installed.
    s.activity = 3;
    s.adaptive = s.muted = s.fps = s.fullscreen = 1;
    s.dynamicScale = s.wind = s.rumble = s.hud = 0;
    s.weather = s.light = s.music = 2;
    s.volume = 34;
    s.musicVolume = 68;
    s.track = 5;
    Session g;
    g.radio.sony = true;
    g.r.profile(2, 91);
    launchOpenGL(g, s);
    check(g.f.rush.active && g.f.mode == SPORT && g.camera == 1 && g.hud, "Rivoli rules");
    for (int id = 0; id < int(cityTrials.size()); ++id) {
        for (int sector : {1, 2}) {
            LaunchSettings practice = s;
            practice.map = cityTrials[id].map;
            practice.trial = id;
            practice.trialSector = sector;
            Session training;
            launchOpenGL(training, practice);
            check(training.f.rush.first == sector && training.f.a.p == cityTrials[id].startPosition(sector) &&
                  training.log.assisted, "Practice sector position or record eligibility");
        }
        LaunchSettings plan = s;
        plan.engine = LaunchSettings::vulkan;
        plan.map = cityTrials[id].map;
        plan.trial = id;
        plan.trialGhost = trial::Imported;
        plan.camera = LaunchSettings::topDown;
        Session recovered;
        launchOpenGL(recovered, plan);
        check(recovered.f.rush.active && recovered.f.rush.course == id && recovered.camera == 1 &&
                  recovered.f.mode == SPORT && recovered.trialGhost == trial::Imported && recovered.hud &&
                  plan.camera == LaunchSettings::topDown && plan.engine == LaunchSettings::vulkan,
              "Free-flight vertical camera overrode FPV rules on fallback");
    }
    check(g.fullscreen && g.showFps && !g.pacing.automatic && !g.pacing.riverAuto, "display");
    check(g.r.lighting(true) == 2 && g.r.scale == .91f && g.r.weather == 2 && !g.f.env.breeze, "scene");
    check(g.muted && abs(g.volume - .34) < 1e-6 && abs(g.sound.track.musicGain - .68) < 1e-6, "volume");
    check(g.sound.track.music == Music::Constant &&
              std::string_view(g.sound.track.trackName()) == FlightMusic::catalog[4].name,
          "music");
    check(!g.radio.enableRumble && g.radio.adaptive, "controller");
    english = true;
    g.key(SDLK_F5);
    check(g.note.starts_with("Weather"), "English weather");
    g.changeMusic();
    check(g.note.starts_with("Music") && g.note.ends_with("Adaptive"), "English music");
    english = false;
    g.changeMusic();
    check(g.note.starts_with("Musique") && g.note.ends_with("Coupée"), "French music");
    g.padKey(SDL_GAMEPAD_BUTTON_START);
    g.padKey(SDL_GAMEPAD_BUTTON_WEST);
    check(g.returningToLauncher(), "gamepad return");

    Session lake;
    s.activity = 4;
    s.map = 2;
    s.mode = ANGLE;
    launchOpenGL(lake, s);
    check(!lake.f.unlimited && !lake.f.freeFly && !lake.hud && lake.f.mode == ANGLE, "lake course");
    check(!lake.radio.adaptive, "non-Sony controller");

    constexpr Page pages[]{Page::School, Page::Workshop, Page::Archive, Page::Config, Page::Title};
    for (s.activity = 5; s.activity <= 9; ++s.activity) {
        Session menu;
        launchOpenGL(menu, s);
        check(menu.page == pages[s.activity - 5] && !menu.returningToLauncher(), "menu");
        menu.key(SDLK_ESCAPE);
        check(s.activity == 9 ? !menu.run : menu.returningToLauncher(), "exit menu");
    }
}

int main(int argc, char **argv) {
    // Export the exact sources passed to OpenGL without opening a graphics device.
    if (argc == 2 && std::string_view(argv[1]) == "--city-shaders") {
        for (bool paris : {false, true})
            for (bool supersampled : {false, true}) {
                std::string name = paris ? "paris" : "perth";
                name += supersampled ? "-super.frag" : "-base.frag";
                std::ofstream out(name);
                out << urbanFragment(paris, supersampled);
                out.close();
                check(out.good(), "write city fragment shader");
            }
        return 0;
    }
    check(argc == 1, "unexpected launch_gl_test argument");
    // Demo and workshop write local state. Keep user preferences and runs out
    // of this test, which deliberately never opens an SDL or OpenGL device.
    const auto root = fs::current_path();
    const auto temp = fs::temp_directory_path() / ("ikaros-launch-gl-" + std::to_string(getpid()));
    check(SDL_setenv_unsafe("IKAROS_RESOURCES", root.c_str(), 1) == 0, "assets");
    check(fs::create_directory(temp), "temporary directory");
    fs::current_path(temp);
    fs::create_directory("local");
    fs::create_directory("runs");
    flights();
    acroPhysics();
    fallbackFlights();
    rivoliWind();
    settings();
    fs::current_path(root);
    fs::remove_all(temp);
}
