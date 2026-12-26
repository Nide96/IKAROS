#include "launch_fpv.hpp"
#include "radio.hpp"
using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void checkConnectionTypes() {
    using rc::Link;
    SDL_GUID guid{};
    const auto detect = [&](SDL_JoystickConnectionState state) { return rc::linkType(guid, state, false); };
    check(detect(SDL_JOYSTICK_CONNECTION_UNKNOWN) == Link::Unknown &&
              detect(SDL_JOYSTICK_CONNECTION_INVALID) == Link::Unknown &&
              detect(SDL_JOYSTICK_CONNECTION_WIRED) == Link::Wired &&
              detect(SDL_JOYSTICK_CONNECTION_WIRELESS) == Link::Wireless,
          "Do not infer USB or Bluetooth from a generic SDL connection");
    guid.data[0] = 3;
    check(detect(SDL_JOYSTICK_CONNECTION_UNKNOWN) == Link::Usb &&
              detect(SDL_JOYSTICK_CONNECTION_WIRED) == Link::Usb &&
              detect(SDL_JOYSTICK_CONNECTION_WIRELESS) == Link::UsbReceiver,
          "USB transport with or without wireless receiver evidence");
    guid.data[0] = 5;
    check(detect(SDL_JOYSTICK_CONNECTION_WIRELESS) == Link::Bluetooth &&
              detect(SDL_JOYSTICK_CONNECTION_UNKNOWN) == Link::Bluetooth &&
              rc::linkType(guid, SDL_JOYSTICK_CONNECTION_WIRELESS, true) == Link::Virtual,
          "Bluetooth bus and virtual devices");
    guid.data[1] = 7;
    check(detect(SDL_JOYSTICK_CONNECTION_UNKNOWN) == Link::Unknown, "Use both bus bytes");
}

static void validation() {
    rc::Profile p;
    for (int i = 0; i < 4; ++i)
        p.axis[i] = {i * 2, 2048, 1024, 4095};
    check(p.valid(8) && !p.valid(6), "A channel disappeared");
    for (int reversed : {0, 1}) {
        auto a = p.axis[0];
        if (reversed)
            std::swap(a.minus, a.plus);
        check(a.normalize(a.center) == 0 && a.normalize(a.minus) == -1 && a.normalize(a.plus) == 1 &&
                  a.normalize(1536) == (reversed ? .5 : -.5) && a.normalize(-32768) == (reversed ? 1 : -1),
              "Partial travel, reversal and clipping");
    }
    auto invalid = p;
    invalid.axis[3] = p.axis[0];
    check(!invalid.valid(8), "Duplicate assignment");
    invalid = p;
    invalid.axis[0].center = 1050;
    check(!invalid.valid(8), "Almost zero travel");
    invalid = p;
    invalid.axis[1].minus = std::numeric_limits<int>::min();
    check(!invalid.valid(8), "Invalid SDL range");
    invalid = p;
    invalid.layout = 5;
    check(!invalid.valid(8), "Invalid layout");
    invalid = p;
    invalid.dead = std::numeric_limits<double>::quiet_NaN();
    check(!invalid.valid(8) && !rc::ready(p, {0, 0, invalid.dead, 0}), "Non-finite inputs");
    check(rc::profilePath("../other").empty() && rc::profilePath(std::string(32, 'd') + "/other").empty(),
          "Only device identifiers may be used for profile names");
    p.lowThrottle = true;
    check(!rc::ready(p, {}) && !rc::ready(p, {.6, 1, 0, 0}) && rc::ready(p, {0, 1, 0, 0}),
          "Throttle and three centered axes required");
}

// A change of physical sticks must never alter a saved Acro curve, an axis
// reversal or the commands that reach the 480 Hz flight model.
static void checkFpvProfiles() {
    const Axes canonical{.25, -.5, -.75, .125};
    const Axes sticks[]{{.25, .125, -.75, -.5}, canonical, {-.75, .125, .25, -.5}, {-.75, -.5, .25, .125}};
    AcroProfile user;
    user.tilt = 23;
    user.rate[1] = 540;
    user.expo[0] = 57;
    user.inverted[0] = true;
    Calibration cal;
    LaunchSettings s;
    s.fpvRollP = 135;
    s.fpvCurve = 2;
    for (int preset = LaunchSettings::Original; preset <= LaunchSettings::Expert; ++preset) {
        s.fpvProfile = preset;
        Flight flight;
        flight.freeFly = flight.unlimited = true;
        flight.launchAcro = launchFpv(s, flight.c);
        const auto acro = flight.pilotProfile(user);
        check(acro.tilt == 23 && acro.rate[1] == 540 && acro.expo[0] == 57 && acro.inverted[0],
              "User Acro choices take precedence");
        for (int layout = 1; layout <= 4; ++layout) {
            check(rc::physical(layout, canonical) == sticks[layout - 1], "HUD layout");
            Axes mapped{};
            for (int i = 0; i < 4; ++i)
                mapped[rc::slot(layout, i)] = sticks[layout - 1][i];
            for (auto mode : {GPS, ALT, ANGLE, ACRO, SPORT}) {
                flight.select(mode);
                auto commands = [&](const Axes &v) {
                    return mode == ACRO ? cal.acroSticks(v, acro) : cal.process(v);
                };
                const auto expected = commands(canonical), current = commands(mapped);
                check(current.yaw == expected.yaw && current.gas == expected.gas &&
                          current.roll == expected.roll && current.pitch == expected.pitch,
                      "Unchanged behavior for each flight mode");
            }
        }
    }
}

int main() {
    checkConnectionTypes();
    validation();
    checkFpvProfiles();
}
