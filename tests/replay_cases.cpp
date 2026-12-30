// Fixed-step flights through the real input, collision, judging and replay code.
// Only virtual stick deflections are injected. No forced positions, counters or causes.
#include "gpu/endurance_flight.hpp"
#include <iostream>
#include <map>

namespace {
using namespace ik;
using gpu::Pilot;
namespace fs = std::filesystem;
void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

enum class Error { HoldHeight, BankRight, Dive, TunnelLeft, TunnelRight, Climb };
struct Case {
    std::string_view key;
    int gate, sector; // Both one-based, from the course description, including untimed hoops.
    Error error;
    const char *cause, *advice;
};
constexpr Case cases[] = {
    {"iena-v1", 2, 1, Error::HoldHeight, "Porte manquée", "Trop haut"},
    {"iena-v1", 3, 2, Error::BankRight, "Porte manquée", "Trop à droite"},
    {"iena-v1", 4, 3, Error::HoldHeight, "Porte manquée", "Trop bas"},
    {"iena-v1", 3, 2, Error::Dive, "Amerrissage", "Reprends de la hauteur"},
    {"tuileries-sport-v1", 2, 1, Error::TunnelLeft, "Porte manquée", "Trop à gauche"},
    {"tuileries-sport-v1", 4, 2, Error::TunnelRight, "Porte manquée", "Trop à droite"},
    {"tuileries-sport-v1", 6, 2, Error::Climb, "Sortie du parcours", "Trop haut. Redescends"},
    {"jouffroy-v1", 2, 1, Error::HoldHeight, "Porte manquée", "Trop bas"},
    {"jouffroy-v1", 3, 2, Error::HoldHeight, "Porte manquée", "Trop haut"},
    {"jouffroy-v1", 4, 3, Error::Dive, "Atterrissage brutal", "Stabilise le drone"},
};

struct Pad {
    Pilot &p;
    SDL_JoystickID id;
    SDL_Joystick *js;
    explicit Pad(Pilot &pilot) : p(pilot) {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
        check(SDL_Init(SDL_INIT_GAMEPAD), "Gamepad subsystem");
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.name = "IKAROS replay cases";
        desc.naxes = 6;
        desc.nbuttons = 16;
        id = SDL_AttachVirtualJoystick(&desc);
        check(id && p.radio.open(id), "Virtual controller");
        js = SDL_GetGamepadJoystick(p.radio.dev);
        p.radio.cal.expo = 0.;
        p.radio.cal.dead = .01;
        for (int axis : {SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER})
            check(SDL_SetJoystickVirtualAxis(js, axis, -32768), "Neutral triggers");
    }
    ~Pad() {
        p.radio.close();
        SDL_DetachVirtualJoystick(id);
        SDL_Quit();
    }
    void sample(Sticks input, double dt = 1. / 60.) {
        const double raw[] = {input.yaw, -input.gas, input.roll, -input.pitch};
        for (int i = 0; i < 4; ++i) {
            double value = clamp(raw[i], -1., 1.);
            if (value)
                value = .99 * value + std::copysign(.01, value);
            check(SDL_SetJoystickVirtualAxis(js, i, Sint16(std::lround(32767. * value))), "Axis");
        }
        SDL_UpdateJoysticks();
        p.advance(dt);
    }
    void press(SDL_GamepadButton b) {
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    }
    void fly(int course, const Case *test = nullptr) {
        p.startTrial(course, 0, true);
        sample({}, 0.);
        for (int i = 0; i < 90 * 60 && !p.trialFinished(); ++i) {
            auto u = gpu::long_flight::raceSticks(p.f, test ? .74 : .94);
            if (test && p.f.rush.nextMark() + 1 == test->gate) {
                switch (test->error) {
                case Error::HoldHeight:
                    u.gas = 0.;
                    break;
                case Error::BankRight:
                    u.roll += .36;
                    break;
                case Error::Dive:
                    u.gas = -.95;
                    break;
                case Error::TunnelLeft:
                    u.roll -= .25;
                    break;
                case Error::TunnelRight:
                    u.roll += .25;
                    break;
                case Error::Climb:
                    u.gas = .8;
                    break;
                }
            }
            sample(u);
        }
        check(p.trialFinished(), "Flight timed out");
    }
};

int courseId(std::string_view key) {
    for (int i = 0; i < int(cityTrials.size()); ++i)
        if (key == cityTrials[i].key)
            return i;
    throw std::runtime_error("Missing course");
}

// A record holds both the whole ghost and the three independent best sectors.
// Compare the entire directory, including filenames and any accidental new files.
auto records() {
    std::map<fs::path, std::string> files;
    for (const auto &file : fs::directory_iterator("local/defis")) {
        std::ifstream in(file.path(), std::ios::binary);
        check(file.is_regular_file() && in.good(), "Unreadable personal record");
        auto &bytes = files[file.path()];
        bytes.assign(std::istreambuf_iterator<char>(in), {});
        check(!in.bad() && bytes.size() == file.file_size() && !bytes.empty(), "Incomplete record");
    }
    return files;
}

void key(Pilot &p, SDL_Keycode code) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = code;
    p.event(e);
}

void review(Pad &pad, const Case &test, bool keyboard) {
    auto &p = pad.p;
    const Flight failed = p.f;
    const auto &info = p.replay.info;
    const auto frames = p.race.log.frames.size();
    const bool crash = test.error == Error::Dive;
    const auto &clock = failed.rush;
    check(failed.crashed == crash && failed.drillMiss != crash && !failed.done && !clock.complete() &&
              failed.cause == test.cause && clock.nextMark() + 1 == test.gate &&
              clock.cleared() + 1 == test.sector,
          "Unexpected physical outcome");
    check(p.replay.pending() && info.gate == test.gate && info.reason == test.cause &&
              info.advice.starts_with(test.advice) && (info.offset > 0.) == (info.reason == "Porte manquée"),
          "Wrong replay gate, cause or advice");
    if (test.error == Error::Climb) {
        const auto pose = tuileries_trial::project(failed.a.p);
        check(pose.height > 2. && pose.lateral2 < 1., "Expected a vertical departure near the centreline");
        english = true;
        const Incident translated(failed);
        english = false;
        check(translated.reason == "Left the course" && translated.advice.starts_with("Too high. Descend"),
              "Incorrect vertical departure advice in English");
    }
    check(!p.race.record && !p.race.reward.active() && p.race.medal == Medal::None && p.race.saved &&
              !p.race.assisted && !p.race.personal.best.frames.empty(),
          "Failure ranked, lost, or marked as practice");
    const double duration = std::min(failed.flying, 5.);
    check(std::abs(p.replay.duration() - duration) < 1.e-7, "Wrong replay duration");
    for (int i = 0; i < 100 && p.replay.pending(); ++i)
        p.advance(.1);
    check(p.replay.playing() && std::abs(p.renderFlight().t - (failed.t - duration)) < 1.e-7,
          "Automatic replay did not rewind");
    for (int i = 0; i < 60 && p.replay.playing() && p.replay.position() < duration; ++i)
        p.advance(.1);
    const auto &last = p.renderFlight();
    check(p.replay.playing() && !last.crashed && !last.drillMiss && last.t == failed.t &&
              last.a.p == failed.a.p && last.rush.nextMark() + 1 == test.gate &&
              last.rush.split == clock.split,
          "Last replay pose or gate missing");
    auto action = [&](SDL_Keycode k, SDL_GamepadButton b) {
        if (keyboard)
            key(p, k);
        else
            pad.press(b);
    };
    action(SDLK_SPACE, SDL_GAMEPAD_BUTTON_NORTH);
    action(SDLK_E, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    check(!p.replay.playing() && p.trialFinished() && p.f.flying == failed.flying && p.f.a.p == failed.a.p &&
              p.f.cause == failed.cause && p.f.rush.split == clock.split &&
              p.race.log.frames.size() == frames && !p.race.exported && !p.race.record,
          "Replay changed or exported the result");
    action(SDLK_SPACE, SDL_GAMEPAD_BUTTON_NORTH);
    check(p.replay.playing() && p.replay.position() == 0., "Could not replay from the result card");
    action(SDLK_R, SDL_GAMEPAD_BUTTON_WEST);
    check(!p.replay.available() && !p.trialFinished() && p.f.rush.course == clock.course &&
              p.f.rush.first == test.sector - 1 && p.f.a.p == clock.route().startPosition(test.sector - 1) &&
              p.race.assisted && p.race.log.assisted,
          "Incorrect sector restart");
    action(SDLK_RETURN, SDL_GAMEPAD_BUTTON_SOUTH);
    check(!p.replay.available() && p.f.rush.course == clock.course && p.f.rush.first == 0 &&
              p.f.a.p == clock.route().startPosition() && p.race.userFlight() && !p.race.assisted &&
              !p.race.log.assisted,
          "Incorrect full restart");
}

void run() {
    english = false;
    Pilot p(true, 0, false, false);
    Pad pad(p);
    for (auto key : {"iena-v1", "tuileries-sport-v1", "jouffroy-v1"}) {
        const int id = courseId(key);
        pad.fly(id);
        check(p.f.done && p.race.record && p.race.stored, "Missing reference record");
    }
    const auto before = records();
    check(before.size() == 3, "Missing reference records");
    int number = 0;
    for (const auto &test : cases) {
        const int id = courseId(test.key);
        const auto count = listLogs().size();
        pad.fly(id, &test);
        const auto &info = p.replay.info;
        const bool keyboard = ++number % 2;
        std::cout << number << "  " << test.key << "  P" << info.gate << " S" << p.f.rush.cleared() + 1
                  << "  " << info.reason << "  " << info.advice << "  " << std::fixed << std::setprecision(3)
                  << p.replay.duration() << " s  " << (keyboard ? "clavier" : "manette") << std::flush;
        review(pad, test, keyboard);
        const auto logs = listLogs();
        check(logs.size() == count + 1 && logs.front().trial == id && logs.front().cause == test.cause &&
                  !trial::eligible(logs.front()),
              "Missing, duplicated or ranked failure log");
        check(records() == before && !fs::exists("runs/partage"), "Record changed or ghost exported");
        std::cout << "  OK\n";
    }
    static_assert(std::size(cases) == 10);
    check(!SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO), "Tests must remain off screen");
    std::cout << "CPU • 10/10 portes et causes, 10 reprises de secteur et 10 relances complètes. "
                 "3 fichiers de records identiques octet par octet.\n";
}
} // namespace

int main() try {
    const auto source = fs::current_path();
    const auto base = source / ".work/replay-cases" /
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    check(fs::create_directories(base), "New disposable profile required");
    fs::copy_file(source / "flight.cfg", base / "flight.cfg");
    fs::create_directory_symlink(source / "assets", base / "assets");
    fs::current_path(base);
    run();
    fs::current_path(source);
    fs::remove_all(base);
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
