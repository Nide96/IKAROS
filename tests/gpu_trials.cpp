// CPU only. Compare the Vulkan input loop to the common gate judge, then
#include "trial_reference.hpp"
// drive it through an SDL virtual controller in an isolated player directory.
#include "gpu/pilot.hpp"
#include "gpu/iena_inspection.hpp"
#include <iostream>
using namespace ik;
using ik::gpu::Pilot;
namespace fs = std::filesystem;

namespace {
void check(bool ready, const char *why) {
    if (!ready)
        throw std::runtime_error(why);
}
void key(Pilot &p, SDL_Keycode code) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = code;
    p.event(e);
}
Sticks command(const Flight &f, double pitch) {
    const auto &track = f.rush.route();
    if (track.circuit())
        return referenceCircuit(f, pitch);
    if (track.bent())
        return referenceTurn(f, pitch);
    V delta = track.gates[f.rush.next] - f.a.p;
    if (f.rush.inGallery())
        return {clamp(.24 * delta.y - .074 * f.a.v.y, -.32, .32), 0., 0., pitch};
    double roll = .12 * glm::dot(delta, track.right()) - .035 * glm::dot(f.a.v, track.right());
    return {clamp(.38 * delta.y - .077 * f.a.v.y, -.75, .75), 0., clamp(roll, -.65, .65), pitch};
}
void isolated(int id, bool traffic) {
    const auto &track = cityTrials[id];
    Pilot p(!track.map, track.site, false, false, traffic, false, true);
    for (double pitch : {.5, .74, .94}) {
        p.startTrial(id);
        Flight reference;
        reference.c = p.f.c;
        reference.launchTrial(id);
        for (int i = 0; i < 60 * 240 && !p.trialFinished(); ++i) {
            const auto u = command(p.f, pitch);
            for (int j = 0; j < 8; ++j)
                reference.tick(u);
            // Uneven render boundaries must never quantise gate times.
            if (i & 1) {
                p.advanceSticks(u, 3);
                p.advanceSticks(u, 5);
            } else
                p.advanceTrial(u, 8);
            check(p.f.a.p == reference.a.p && p.f.rush.next == reference.rush.next,
                  "Flight diverged between the shared judge and the Vulkan pilot");
        }
        check(p.f.done && reference.done && p.f.rush.split == reference.rush.split &&
                  p.f.flying == reference.flying && p.f.wind == V(0),
              "Incorrect trial clock or wind");
        key(p, SDLK_E);
        check(p.race.assisted && !p.race.record && !p.race.saved && !p.race.exported &&
                  p.race.medal == Medal::None && !p.race.reward.active() && p.race.personal.best.frames.empty(),
              "Scripted input changed a record");
    }
    key(p, SDLK_F4);
    check(!p.f.rush.active && p.f.mode == GPS && p.f.grounded && p.f.departure == unsigned(track.site),
          "Wrong pad on leaving a trial");
    p.startFree(track.site);
    p.advanceSticks({.9, 0, 0, 0}, 16);
    check(p.f.mode == SPORT && !p.f.grounded && std::abs(p.f.flying - 16 * step) < 1.e-8 &&
              p.body.p == p.f.a.p,
          "Free-flight stick loop");
    key(p, SDLK_F4);
    check(p.f.rush.active && p.f.rush.course == id && p.race.assisted,
          "F4 from a compatible free-flight site");
    p.advanceTrial({0., 0., 0., -.75}, 480 * 3);
    check(p.trialFinished() && p.f.drillMiss && !p.f.done, "Leaving the course failed to stop the clock");
    key(p, SDLK_R);
    check(!p.trialFinished() && p.f.rush.first == 0, "Restart after gate miss");
}

struct Pad {
    Pilot &p;
    SDL_JoystickID id{};
    SDL_Joystick *js{};
    explicit Pad(Pilot &pilot) : p(pilot) {
        check(SDL_Init(SDL_INIT_GAMEPAD), "Gamepad subsystem");
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.name = "IKAROS trial test";
        desc.naxes = 6;
        desc.nbuttons = 16;
        id = SDL_AttachVirtualJoystick(&desc);
        check(id && p.radio.open(id), "Virtual gamepad");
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
            double value = raw[i];
            if (value)
                value = .99 * value + std::copysign(.01, value);
            check(SDL_SetJoystickVirtualAxis(js, i, Sint16(std::lround(32767. * value))), "Axis");
        }
        SDL_UpdateJoysticks();
        p.advance(dt);
    }
    void press(SDL_GamepadButton b, bool shoulder = false) {
        check(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, shoulder), "LB");
        SDL_UpdateJoysticks();
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    }
    void fly(double pitch, int until = 4) {
        sample({}, 0.);
        for (int i = 0; i < 60 * 240 && !p.trialFinished() && p.f.rush.next < until; ++i)
            sample(command(p.f, pitch));
        check(p.f.rush.next == until && !p.f.drillMiss && !p.f.crashed, "Virtual gamepad missed a gate");
    }
};

void practiceFromResult(Pad &pad) {
    auto &p = pad.p;
    const int id = p.f.rush.course;
    for (int target = 0; target < 3; ++target) {
        pad.press(SDL_GAMEPAD_BUTTON_SOUTH);
        check(!p.race.assisted && !p.f.rush.first && !p.race.reward.active(), "South did not start a ranked attempt");

        // Lose time on just one section of the real Iéna trial. The imported
        // ghost is slower than the personal record used for the recommendation.
        if (target)
            pad.fly(.94, target + 1);
        pad.fly(.5, target + 2);
        if (target < 2)
            pad.fly(.94);
        const auto best = p.race.personal.best.split, sectors = p.race.personal.sectors;
        if (target == 1)
            pad.press(SDL_GAMEPAD_BUTTON_WEST);
        else
            key(p, SDLK_R);
        check(!p.trialFinished() && p.f.rush.first == target && p.race.userFlight() && p.race.assisted &&
                  p.race.log.assisted && p.f.a.p == cityTrials[id].startPosition(target),
              "Recommended sector must be unranked, including the first one");
        key(p, SDLK_R);
        check(p.race.assisted && p.f.rush.first == target, "Repeating practice made it ranked");
        pad.fly(.94);
        key(p, SDLK_E);
        trial::Personal disk;
        disk.load(id);
        check(p.race.saved && !p.race.exported && !p.race.record && p.race.medal == Medal::None &&
                  !p.race.reward.active() && disk.best.split == best && disk.sectors == sectors,
              "A targeted practice changed the record, earned a medal or allowed export");
    }
    key(p, SDLK_RETURN);
    pad.sample({}, 0.);
    for (int i = 0; i < 180 && !p.trialFinished(); ++i)
        pad.sample({0., 0., 0., -.75});
    check(p.f.drillMiss && !p.race.assisted, "Expected a missed first sector");
    pad.press(SDL_GAMEPAD_BUTTON_WEST);
    check(p.race.assisted && p.race.log.assisted && !p.f.rush.first,
          "Practising a missed first sector must be unranked");
}

void manual(int id) {
    const auto &track = cityTrials[id];
    Pilot p(!track.map, track.site, false, false, true);
    Pad pad(p);
    LaunchSettings s;
    s.map = track.map;
    s.activity = 3;
    s.trial = id;
    s.trialGhost = trial::Own;
    s.wind = true;
    s.hud = false;
    s.camera = LaunchSettings::topDown;
    s.mode = ACRO;
    p.configure(s);
    for (auto k : {SDLK_B, SDLK_F, SDLK_C, SDLK_V, SDLK_N, SDLK_H})
        key(p, k);
    check(p.f.rush.active && p.f.rush.course == id && p.viewId() == 1 && p.hud && !p.demo && p.f.unlimited &&
              p.f.mode == SPORT && p.cameraPreference() == s.camera && !p.rival(),
          "Trial launch or locked controls");
    key(p, SDLK_ESCAPE);
    pad.sample({0., 0., 0., 1.}, .15);
    check(p.paused && p.f.flying == 0., "Pause advanced the clock");
    pad.press(SDL_GAMEPAD_BUTTON_START);
    pad.fly(.74);
    const auto first = p.f.rush.split;
    check(p.race.medal == (track.medals.bronze == 0. ? Medal::None : Medal::Silver) && p.race.saved && p.race.stored && p.race.record &&
              p.race.personal.best.split == first && !p.race.assisted && !p.race.log.assisted,
          "Unranked complete run");
    check(p.race.reward.first && p.race.reward.medal == p.race.medal &&
              p.race.reward.completed == id + 1 &&
              p.race.reward.promoted == (id == 0 || id == 4 || id == 11),
          "First ranked run did not advance the passport");
    auto logs = listLogs();
    Log log;
    check(!logs.empty() && logs.front().trial == id && trial::eligible(logs.front()) &&
              readLog(logs.front(), log) && trial::fromLog(log, id, first).has_value(),
          "Blackbox cannot replay a Vulkan race");
    pad.press(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    key(p, SDLK_E);
    int files = 0, source = -1;
    for (const auto &file : fs::directory_iterator("runs/partage"))
        if (file.path().filename().string().starts_with(track.key)) {
            check(trial::importFile(file.path(), source), "Import of the exported course");
            ++files;
        }
    check(p.race.exported && !p.race.exportFailed && files == 1 && source == id,
          "Duplicate or missing export");
    key(p, SDLK_RETURN);
    check(p.rival() == &p.race.personal.best && !p.ghostPose(), "Ghost visible before start");
    pad.fly(.74, 2);
    check(p.ghostPose().has_value(), "Ghost not visible after launch");
    // Pausing, changing focus and resuming cannot reset a valid lap or
    // advance the ghost. Enter / South resume here just as in OpenGL.
    const auto frozen = *p.ghostPose();
    const auto clock = p.f.flying;
    for (auto k : {SDLK_RETURN, SDLK_KP_ENTER}) {
        SDL_Event leave{};
        leave.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        p.event(leave);
        pad.sample({}, .15);
        key(p, k);
        check(!p.paused && p.f.flying == clock && p.ghostPose() && p.ghostPose()->t == frozen.t,
              "Keyboard resume changed the trial clock");
    }
    pad.press(SDL_GAMEPAD_BUTTON_START);
    pad.press(SDL_GAMEPAD_BUTTON_SOUTH);
    check(!p.paused && p.f.flying == clock && p.f.rush.next == 2, "South restarted a paused trial");
    pad.press(SDL_GAMEPAD_BUTTON_EAST);
    check(p.paused && !p.quit, "East should pause the challenge");
    pad.press(SDL_GAMEPAD_BUTTON_EAST);
    check(!p.paused && !p.quit && p.f.flying == clock, "East should resume the challenge");
    pad.press(SDL_GAMEPAD_BUTTON_WEST);
    check(p.f.rush.first == 1 && p.race.assisted && !p.ghostPose(), "Wrong practice sector");
    pad.fly(.74, 2);
    auto pose = p.ghostPose();
    check(pose && std::abs(pose->t - first[0] - p.f.rush.elapsed(p.f.flying)) < 1.e-6, "Sector ghost desync");
    pad.fly(.94);
    key(p, SDLK_E);
    check(!p.race.exported && p.race.saved && !p.race.record && p.race.medal == Medal::None &&
              p.race.personal.best.split == first && p.race.personal.sectors == first,
          "Practice improved record or allowed export");
    p.race.ghost = trial::Imported;
    pad.press(SDL_GAMEPAD_BUTTON_SOUTH);
    check(!p.race.assisted && p.rival() == &p.race.imported && p.race.imported.split == first,
          "Imported opponent unavailable on next trial");
    pad.fly(.94);
    check(p.race.reward.active() && !p.race.reward.first && !p.race.reward.promoted &&
              p.race.reward.completed == id + 1, "Repeated course promoted twice");
    check(p.race.record && p.race.medal == (track.medals.bronze == 0. ? Medal::None : Medal::Gold) && p.race.reference == first &&
              p.race.personal.best.split == p.f.rush.split &&
              p.race.personal.best.seconds() < trial::total(first),
          "Personal best or imported split comparison");
    trial::Personal checkDisk;
    checkDisk.load(id);
    check(checkDisk.best.split == p.f.rush.split, "Missing personal best after restart");
    if (id == trialAt(0, 0))
        practiceFromResult(pad);
    pad.press(SDL_GAMEPAD_BUTTON_START);
    pad.press(SDL_GAMEPAD_BUTTON_WEST, true);
    check(!p.quit && !p.paused && !p.f.rush.active && p.f.mode == GPS && p.f.env.breeze && !p.hud &&
              p.f.departure == unsigned(track.site) && p.cameraPreference() == s.camera,
          "Back to free flight");
    if (id == trialAt(0, 0)) {
        pad.press(SDL_GAMEPAD_BUTTON_EAST, true);
        check(!p.ienaGuide && !p.hud && !p.paused && !p.quit,
              "Guide toggle changed the launcher's HUD or paused free flight");
        pad.press(SDL_GAMEPAD_BUTTON_EAST, true);
        check(p.ienaGuide && !p.hud, "Cannot restore the Iena guide with the controller");
        pad.press(SDL_GAMEPAD_BUTTON_START);
        pad.press(SDL_GAMEPAD_BUTTON_EAST, true);
        check(!p.ienaGuide && p.paused && !p.quit, "Guide shortcut exited a paused flight");
        key(p, SDLK_G);
        pad.press(SDL_GAMEPAD_BUTTON_START);
        check(p.ienaGuide && !p.paused && !p.quit, "Cannot resume after toggling the guide");
    }
    key(p, SDLK_F4);
    check(p.f.rush.active && p.f.rush.course == id, "F4 lost the selected route at a shared pad");
    key(p, SDLK_P);
    key(p, SDLK_F4);
    check(!p.quit && !p.paused && !p.f.rush.active && p.f.mode == GPS, "F4 while paused");
    key(p, SDLK_F4);
    pad.press(SDL_GAMEPAD_BUTTON_START);
    pad.press(SDL_GAMEPAD_BUTTON_WEST);
    check(p.quit && p.paused && p.f.rush.active, "West alone did not return to settings");
    check(!SDL_WasInit(SDL_INIT_VIDEO), "Tests are CPU only");
    std::cout << track.key << " • " << trial::total(first) << " / " << checkDisk.best.seconds() << " s\n";
}

void interrupted() {
    Pilot p(true, cityTrials[0].site, false, false);
    Pad pad(p);
    LaunchSettings s;
    s.activity = 3;
    s.trial = 0;
    s.trialGhost = trial::Off;
    p.configure(s);
    check(!p.rival(), "Ghost disabled");
    const auto count = listLogs().size();
    pad.fly(.74, 2);
    key(p, SDLK_ESCAPE);
    key(p, SDLK_B);
    const auto logs = listLogs();
    check(p.quit && logs.size() == count + 1 && logs.front().result == "stopped" &&
              !trial::eligible(logs.front()),
          "Unfinished race must remain a partial Blackbox");
}

void blocked() {
    // Regular files stand in for unavailable player folders. No permission
    // changes are needed and this behaves the same in CI as on a laptop.
    std::ofstream("local") << "busy";
    std::ofstream("runs") << "busy";
    Pilot p(true, cityTrials[0].site, false, false);
    Pad pad(p);
    p.startTrial(0, 0, true);
    pad.fly(.94);
    key(p, SDLK_E);
    check(p.f.done && !p.race.stored && !p.race.record && !p.race.saved && !p.race.exported &&
              p.race.exportFailed && !p.race.reward.active(),
          "Inaccessible user files reported as saved");
    key(p, SDLK_RETURN);
    check(!p.rival() && !p.trialFinished(), "A failed save became a permanent ghost");
}
} // namespace

// Replay control events on CPU, inside the disposable test directory.
void firstFlights() {
    LaunchSettings profile;
    profile.map = 1;
    profile.mode = 4;
    profile.hud = 0;
    profile.destination = 7;
    profile.trialSector = 2;
    profile.vkQuality = LaunchSettings::Eco;
    for (auto which : {LaunchSettings::Iena, LaunchSettings::Tunnel, LaunchSettings::Sprint}) {
        auto s = profile.firstFlight(which);
        const bool bridge = which == LaunchSettings::Iena;
        Pilot p(true, s.departure(), false, false, s.dynamicWorld(), false, true);
        p.configure(s);
        check(p.f.paris && p.hud && p.ienaGuide && p.viewId() == 1 && !p.weather && p.lighting == 1 &&
              !p.streetPlan && !p.f.env.breeze, "First flight does not match briefing");
        if (which == LaunchSettings::Tunnel) {
            check(p.traffic && p.f.grounded && p.f.departure == tunnelPad, "Missing ramp");
            check(glm::length(p.f.a.p - tuileries::point(0.,0.,foot)) < .01, "Ramp support");
            check(glm::dot(p.f.a.q * V(0.,0.,-1.), glm::normalize(tuileries::point(8.) - tuileries::point(0.))) > .995,
                  "Ramp heading");
            for (int i = 0; i < 90; ++i)
                p.advanceSticks({.36, 0., 0., 0.}, 8);
            check(!p.f.grounded && !p.f.crashed, "Ramp lift");
        }
        if (which != LaunchSettings::Sprint)
            key(p, SDLK_F4);
        check(p.f.rush.active && p.f.mode == SPORT && !p.f.rush.first &&
              p.f.rush.course == trialAt(0, bridge ? 0 : louvrePad), "F4 from discovery");
        key(p, SDLK_RETURN);
        key(p, SDLK_F4);
        check(p.f.mode == GPS && p.f.grounded && !p.f.rush.active &&
              p.f.departure == unsigned(bridge ? 0 : tunnelPad), "Return pad after restart");
    }
    const auto id = trialAt(0, louvrePad);
    check(trial::atPad(0, tunnelPad, id+1) == id+1 && trial::atPad(0, tunnelPad, 0) == id,
          "Ambiguous tunnel selection");
}
void checkObservation() {
    fs::create_directory("local");
    auto events = [] {
        std::ifstream in("local/study.tsv");
        std::string result, name;
        long long time = 0, last = 0;
        while (in >> time >> name) {
            check(time >= last, "Study clock regressed");
            last = time;
            result += " " + name;
        }
        return result;
    };
    unsetenv("IKAROS_STUDY_051");
    unsetenv("IKAROS_STUDY_057");
    study::note("home");
    check(!fs::exists("local/study-057.tsv"), "0.57 study enabled by default");
    check(events().empty(), "Telemetry enabled by default");
    setenv("IKAROS_STUDY_051", "1", 1);
    Pilot p(true, 0, false, false, true);
    gpu::inspectIena(p, [&](std::string_view) {
        p.studyFrame();
        p.studyFrame();
    });
    check(events() == " gps arch", "Expected one GPS crossing");
    Pad pad(p);
    key(p, SDLK_F4);
    p.studyFrame();
    key(p, SDLK_RETURN); // reset before any result
    p.studyFrame();
    pad.fly(.94);
    key(p, SDLK_RETURN); // result not presented
    p.studyFrame();
    check(events() == " gps arch course course course", "Counted premature restart");
    pad.fly(.50, 2);
    pad.fly(.94);
    p.studyFrame();
    p.studyFrame();
    check(trial::retry(p.f.rush, p.race.personal, p.race.assisted, true).practice,
          "Practice recommendation missing from the result card");
    pad.press(SDL_GAMEPAD_BUTTON_WEST);
    p.studyFrame();
    check(p.race.assisted && p.f.rush.first == 0 && events().ends_with(" chrono result sector"), "Counted sector as full retry");
    pad.fly(.94);
    p.studyFrame();
    pad.press(SDL_GAMEPAD_BUTTON_SOUTH);
    p.studyFrame();
    p.studyFrame();
    check(events().ends_with(" sector result retry"), "Missing full gamepad restart");
    pad.fly(.74);
    p.studyFrame();
    key(p, SDLK_RETURN);
    p.studyFrame();
    check(events().ends_with(" result retry chrono result retry"), "Missing full keyboard restart");
    unsetenv("IKAROS_STUDY_051");
    setenv("IKAROS_STUDY_057", "1", 1);
    study::note("home");
    p.studyFrame();
    pad.fly(.74);
    p.studyFrame();
    key(p, SDLK_RETURN);
    p.studyFrame();
    unsetenv("IKAROS_STUDY_057");
    std::ifstream input("local/study-057.tsv");
    const std::string log(std::istreambuf_iterator<char>(input), {});
    check(log.find("\tresult\tiena-v1\tfinish\n") != std::string::npos &&
          log.ends_with("\tretry\tiena-v1\t-\n"), "Unkeyed 0.57 study");
    std::cout << "Study events verified on CPU •" << events() << '\n';
}

int main(int argc, char **argv) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
    const auto source = fs::current_path();
    const auto base = fs::absolute(argc > 1 ? argv[1] : ".work/trials-gpu-qa") /
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    fs::create_directories(base);
    fs::copy_file(source / "flight.cfg", base / "flight.cfg");
    fs::create_directory_symlink(source / "assets", base / "assets");
    fs::current_path(base);
    for (int id = 0; id < int(cityTrials.size()); ++id)
        for (bool traffic : {true, false})
            isolated(id, traffic);
    check(!fs::exists("runs") && !fs::exists("local"), "Automated trials wrote player data");
    for (int id = 0; id < int(cityTrials.size()); ++id)
        manual(id);
    interrupted();
    fs::create_directory("observation");
    fs::copy_file(base / "flight.cfg", base / "observation/flight.cfg");
    fs::create_directory_symlink(source / "assets", base / "observation/assets");
    fs::current_path("observation");
    firstFlights();
    checkObservation();
    fs::current_path(base);
    fs::create_directory("blocked");
    fs::copy_file(base / "flight.cfg", base / "blocked/flight.cfg");
    fs::create_directory_symlink(source / "assets", base / "blocked/assets");
    fs::current_path("blocked");
    blocked();
    fs::current_path(source);
}
