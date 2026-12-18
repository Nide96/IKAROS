#include "radio.hpp"
#include "sound.hpp"
using namespace ik;
int main() {
    int fails = 0;
    auto check = [&](bool ok, const char *msg) {
        std::cout << (ok ? "PASS " : "FAIL ") << msg << "\n";
        if (!ok)
            ++fails;
    };
    Calibration c;
    c.center[0] = .08;
    check(c.value(.11, 0) == 0 && c.value(-1, 0) == -1 && c.value(1, 0) == 1, "dead band and asymmetry");
    check(c.value(.45, 0) < .40, "exponential curve");
    c.hi[0] = .3;
    check(!c.valid(), "reject short excursion");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
    if (!SDL_Init(SDL_INIT_GAMEPAD)) {
        std::cerr << SDL_GetError();
        return 1;
    }
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.name = "IKAROS Test Pad";
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    Radio radio;
    radio.dev = SDL_OpenGamepad(id);
    if (!radio.dev) {
        std::cerr << SDL_GetError();
        return 1;
    }
    radio.path =
        "input-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cfg";
    radio.nextScan = 100;
    auto move = [&](int angle) {
        for (int j = 0; j < 4; j++)
            SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(radio.dev), j, (j % 2 ? -1 : 1) * angle);
        SDL_UpdateJoysticks();
        radio.update(.016, .016);
    };
    radio.begin();
    for (int i = 0; i < 42; i++)
        move(0);
    radio.confirm();
    check(radio.stage == 2, "centre");
    move(-32000);
    move(32000);
    radio.confirm();
    check(radio.stage == 0 && radio.cal.valid() && radio.needCentre, "save and neutral interlock");
    move(0);
    move(22000);
    auto u = radio.cal.process(radio.raw);
    check(!radio.needCentre && u.gas > .4 && u.pitch > .4 && u.yaw > .4 && u.roll > .4,
          "four Mode 2 axes via SDL virtual device");
    Calibration saved;
    saved.read(radio.path);
    check(abs(saved.hi[2] - 32000 / 32767.) < 1e-8, "profile round trip");
    SDL_DetachVirtualJoystick(id);
    SDL_UpdateJoysticks();
    check(!SDL_GamepadConnected(radio.dev), "detach");
    auto savedPath = radio.path;
    radio.close();
    int count;
    auto list = SDL_GetGamepads(&count);
    SDL_free(list);
    if (!count) {
        id = SDL_AttachVirtualJoystick(&desc);
        radio.scan();
        check(radio.dev && SDL_GetGamepadID(radio.dev) == id, "discover after reconnect");
        radio.close();
        SDL_DetachVirtualJoystick(id);
    }
    std::filesystem::remove(savedPath);
    SDL_Quit();
    Sound synth;
    Flight f;
    for (int j = 0; j < 480; j++)
        f.tick({.6});
    std::vector<float> output(96000);
    synth.synth(output.data(), 48000, f, true, true, .8, 0);
    double sum = 0, stereo = 0, peak = 0;
    for (int i = 0; i < 96000; i++) {
        sum += sq(output[i]);
        peak = max(peak, abs(double(output[i])));
        if (i % 2)
            stereo += abs(output[i] - output[i - 1]);
    }
    std::cout << "motor signal rms=" << sqrt(sum / 96000) << " peak=" << peak << "\n";
    check(sum > 1 && peak < .999 && stereo > 0 && std::isfinite(sum), "finite stereo signal");
    return fails > 0;
}
