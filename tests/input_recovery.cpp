// Feed SDL's own hotplug and button events to the Vulkan pilot. No graphics
// driver, window, physical transmitter or player profile is used.
#include "gpu/pilot.hpp"
#include "gpu/hud.hpp"
#include <iostream>

namespace {
using namespace ik;
using gpu::Pilot;
namespace fs = std::filesystem;

void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

struct Workspace {
    fs::path source = fs::current_path();
    fs::path dir = source / ".work/input-recovery" /
                   std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    Workspace() {
        fs::create_directories(dir / "local");
        fs::copy_file(source / "flight.cfg", dir / "flight.cfg");
        for (auto name : {"assets", "fonts"})
            fs::create_directory_symlink(source / name, dir / name);
        fs::current_path(dir);
        check(rc::selectDevice(""), "Select automatic controller");
    }
    ~Workspace() {
        std::error_code ec;
        fs::current_path(source, ec);
        fs::remove_all(dir, ec);
    }
};

void key(Pilot &p, SDL_Keycode code) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = code;
    p.event(e);
}

void pump(Pilot &p) {
    SDL_UpdateJoysticks();
    SDL_Event e;
    while (SDL_PollEvent(&e))
        p.event(e);
}

struct Device {
    SDL_JoystickID id{};
    SDL_Joystick *js{};
    explicit Device(bool xbox = true) {
        SDL_VirtualJoystickDesc d;
        SDL_INIT_INTERFACE(&d);
        d.name = xbox ? "IKAROS Test Xbox" : "IKAROS Test RC";
        d.type = xbox ? SDL_JOYSTICK_TYPE_GAMEPAD : SDL_JOYSTICK_TYPE_FLIGHT_STICK;
        d.vendor_id = xbox ? 0x045e : 0xff01;
        d.product_id = xbox ? 0x02ea : 0x64;
        d.naxes = 6;
        d.nbuttons = 16;
        id = SDL_AttachVirtualJoystick(&d);
        js = SDL_OpenJoystick(id);
        check(js && SDL_IsJoystickVirtual(id), "Attach virtual joystick");
        for (int i = 0; i < 6; ++i)
            axis(i, xbox && i >= 4 ? -32768 : 0);
        SDL_UpdateJoysticks();
    }
    ~Device() {
        SDL_CloseJoystick(js);
        SDL_DetachVirtualJoystick(id);
    }
    void axis(int index, Sint16 value) { check(SDL_SetJoystickVirtualAxis(js, index, value), "Set axis"); }
    void button(Pilot &p, int index, bool down) {
        check(SDL_SetJoystickVirtualButton(js, index, down), "Set button");
        pump(p);
    }
    void tap(Pilot &p, int index) {
        button(p, index, true);
        button(p, index, false);
    }
};

void xboxRecovery() {
    Pilot p(true, 0, false, false);
    p.configure(LaunchSettings{});
    {
        Device pad;
        pump(p);
        p.advance(.01);
        check(p.radio.xbox && !p.radio.needCentre && p.f.grounded, "Auto-detect Xbox at Iéna");
    }
    pump(p);
    check(p.paused && p.inputInterrupted && !p.radio.active(), "Pause on ground disconnect");
    key(p, SDLK_RETURN);
    check(!p.paused && !p.demo && p.f.grounded, "Keyboard resume started demo");
    key(p, SDLK_G);
    check(!p.ienaGuide, "Keyboard guide control");
    {
        Device pad;
        pump(p);
        p.advance(.01);
        pad.button(p, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
        pad.tap(p, SDL_GAMEPAD_BUTTON_EAST);
        pad.button(p, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
        check(p.ienaGuide && p.radio.xbox, "LB + B after reconnect");
        pad.axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
        pump(p);
        p.advance(.15);
        check(!p.f.grounded && p.f.flying > 0., "Xbox takeoff");
    }
    const auto position = p.f.a.p;
    const auto time = p.f.flying;
    p.advance(.1); // The polling path must catch a loss before the queued remove event.
    check(p.paused && p.inputInterrupted && !p.radio.active(), "Pause in flight without event");
    Device replacement;
    replacement.axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    replacement.axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    pump(p);
    p.advance(.1);
    replacement.tap(p, SDL_GAMEPAD_BUTTON_SOUTH);
    check(p.paused && p.radio.needCentre && p.f.a.p == position, "Resumed with throttle open");
    replacement.axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    pump(p);
    p.advance(.1);
    check(p.radio.needCentre && p.radio.notice(), "Trigger guard lost");
    replacement.axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    pump(p);
    p.advance(.1);
    check(p.paused && !p.radio.needCentre && p.f.flying == time, "Neutral must not unpause");
    replacement.tap(p, SDL_GAMEPAD_BUTTON_SOUTH);
    check(!p.paused && !p.inputInterrupted && !p.demo && p.f.a.p == position && p.f.flying == time,
          "Xbox A replaced flight with demo");
    p.advance(.02);
    check(!p.f.crashed && p.f.flying > time, "No flight after resume");
}

void results() {
    Pilot p(true, 0, false, false);
    p.configure(LaunchSettings{});
    const int id = trialAt(0, 0);
    const auto &track = cityTrials[id];
    {
        Device pad;
        pump(p);
        p.startTrial(id, 0, true);
        p.f.a.p = track.mark(0) + (track.markRadius(0) + .4) * up - .45 * track.markNormal(0);
        p.f.a.v = 8. * track.markNormal(0);
        p.advance(.2);
        check(p.f.drillMiss && p.replay.pending(), "Expected an actual miss");
    }
    pump(p);
    check(p.paused && p.replay.pending(), "Unplug skipped replay");
    key(p, SDLK_RETURN);
    check(!p.paused && p.replay.pending(), "Resume discarded replay");
    key(p, SDLK_SPACE);
    const auto time = p.f.flying;
    {
        Device pad;
        pump(p);
        p.advance(.1);
        check(!p.paused && p.trialFinished() && p.radio.xbox, "Missing result after reconnect");
    }
    pump(p);
    check(!p.paused && p.trialFinished() && p.f.flying == time && !p.race.record, "Unplug hid result");
    {
        Device pad;
        pump(p);
        p.advance(.02);
        pad.tap(p, SDL_GAMEPAD_BUTTON_WEST);
        check(!p.quit && !p.trialFinished() && !p.paused && p.f.rush.active, "X quit instead of retrying");
        p.startTrial(id);
        for (int i = 0; i < 1800 && !p.trialFinished(); ++i) {
            const V delta = track.gates[p.f.rush.next] - p.f.a.p;
            const auto v = p.f.a.v;
            const double roll = .12 * glm::dot(delta, track.right()) - .035 * glm::dot(v, track.right());
            p.advanceTrial({clamp(.38 * delta.y - .077 * v.y, -.75, .75), 0., clamp(roll, -.65, .65), .74},
                           8);
        }
        check(p.f.done && !p.race.record && p.race.assisted, "Unranked Iéna finish");
    }
    pump(p);
    check(!p.paused && p.f.done && !p.radio.active(), "Unplug hid completed run");
    key(p, SDLK_RETURN);
    check(!p.quit && !p.trialFinished() && !p.f.rush.first && p.f.rush.course == id, "Keyboard retry");
}

void radioGuide() {
    Device tx(false);
    const auto selected = rc::devices({tx.id}).at(0);
    rc::Profile profile;
    for (int i = 0; i < 4; ++i)
        profile.axis[i].channel = i;
    profile.layout = 3; // Right-hand throttle.
    profile.lowThrottle = true;
    profile.switches[0] = {rc::Source::Button, 0};
    check(rc::save(selected, profile) && rc::selectDevice(selected.key), "Select test transmitter");
    Pilot p(true, 0, false, false);
    gpu::HudLayout hud;
    hud.rasterize();
    auto card = [&] {
        pump(p);
        p.advance(.02);
        hud.radioState(p.radio, p.demo, p.paused, p.inputInterrupted);
        hud.ienaGuide = p.ienaGuide && !p.radio.armLocked();
        hud.layout(p.f, 1280, 800, 1, 0, false, p.paused, false, 0, false, false, false);
        return std::any_of(hud.vertices.begin(), hud.vertices.end(), [&](const auto &v) {
            return v.position == F2(hud.extent.x * .5f - 240.f, hud.extent.y - 116.f);
        });
    };
    check(!card() && p.radio.mapped() && p.radio.needCentre && hud.radioNotice, "Unsafe throttle prompt");
    tx.axis(3, 32767);
    check(!card() && p.radio.armLocked() && hud.radioNotice, "Guide concealed arming warning");
    tx.tap(p, 0);
    check(card() && p.radio.armed && !hud.radioNotice && hud.takeoff == iena::RadioTakeoff::Armed,
          "Arming did not restore takeoff guide");
    for (bool en : {false, true}) {
        english = en;
        const auto cue = iena::cue(p.f, false, false, true, false, hud.takeoff);
        check(cue.step == iena::Step::Takeoff &&
                  std::string_view(cue.action).starts_with(en ? "Armed" : "Drone armé"),
              "Guide lost arming state");
    }
    tx.tap(p, 0);
    check(!card() && p.radio.armLocked(), "Disarming kept takeoff guide");
    tx.tap(p, 0);
    check(card(), "New arm command");
    tx.axis(3, -32768);
    check(card() && !p.f.grounded && !p.f.crashed, "Mapped guide lost after takeoff");
}
} // namespace

int main() try {
    Workspace profile;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
    check(SDL_Init(SDL_INIT_GAMEPAD), "SDL gamepad input");
    // The automatic scan opens the first available pad. Leave a connected
    // user's controller untouched, including its LEDs, vibration and profile.
    if (!rc::ids().empty()) {
        std::cout << "Input recovery requires an isolated SDL joystick list\n";
        SDL_Quit();
        return 77;
    }
    xboxRecovery();
    results();
    radioGuide();
    check(!SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO), "Unexpected video or audio initialization");
    SDL_Quit();
    std::cout << "CPU input recovery: Xbox, keyboard, Iéna results, radio and arming OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
