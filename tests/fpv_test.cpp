// CPU test. Channel order, polarity and number of controls are synthetic.
#include "gpu/pilot.hpp"
#include "launch_gl.hpp"
#include "screens.hpp"
#include "menu/radio_setup.hpp"
#include "rcn3/fpv.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace ik;
using namespace ik::rcn3::fpv;
namespace fs = std::filesystem;
void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Workspace {
    fs::path old = fs::current_path();
    fs::path dir = fs::temp_directory_path() / ("ikaros-fpv-" + std::to_string(getpid()));
    Workspace() {
        check(fs::create_directory(dir), "test directory");
        fs::create_directory(dir / "local");
        fs::current_path(dir);
    }
    ~Workspace() {
        std::error_code ec;
        fs::current_path(old, ec);
        fs::remove_all(dir, ec);
    }
};

void identification() {
    check(classify(0x2ca3, 0x1020, "C5") == Model::Generic, "C5 is inconclusive");
    check(classify(0x2ca3, 0x1021, "DJI Technology Co., Ltd. DJI Virtual Joystick") == Model::Generic,
          "Linux product string");
    check(classify(0x2ca3, 0x1020, "DJI DJI C5", true) == Model::Unknown, "software C5");
    check(classify(0, 0, "DJI FPV Remote Controller 2 (USB)") == Model::RC2, "explicit name");
    check(classify(0, 0, "FPV Controller 2") == Model::Unknown, "unknown manufacturer");
    check(classify(0x1234, 0x1020, "DJI FPV Controller 2") == Model::Unknown, "conflicting vendor");
    for (auto raw : {"", "DJI", "DJI RC 2", "DJI RC-N3 (USB)", "DJI FPV RC 30", "DJI Motion Controller 3"})
        check(classify(0x2ca3, 0x1020, raw) == Model::Unknown, "product ID alone");
    check(identify(nullptr) == Model::Unknown, "null joystick");
}

void calibrate(Model model, bool low) {
    Workspace workspace;
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    desc.name = model == Model::RC2 ? "DJI FPV RC 2" : "DJI FPV Controller 3";
    desc.vendor_id = 0x2ca3;
    desc.product_id = model == Model::RC2 ? 0x1020 : 0x1021;
    desc.naxes = 5;
    desc.nbuttons = 12;
    const auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && identify(id) == model, "SDL enumeration");
    auto *js = SDL_OpenJoystick(id);
    check(js && identify(js) == model, "SDL identification");
    menu::RadioSetup panel;
    panel.tick();
    for (size_t i = 0; i < panel.list.size() && (panel.index < 0 || panel.list[panel.index].id != id); ++i)
        panel.cycle(1);
    check(panel.available() && panel.list[panel.index].id == id, "menu selection");
    const auto device = panel.list[panel.index];
    check(device.name == name(model) && device.key == rc::identity(js), "label and profile ID");
    if (low)
        panel.toggleThrottle();
    const int channel[] = {3, 0, 4, 1};
    const int sign[] = {-1, 1, 1, -1};
    auto move = [&](int stick, int position) {
        check(SDL_SetJoystickVirtualAxis(js, channel[stick], Sint16(position * sign[stick])), "movement");
        SDL_UpdateJoysticks();
        panel.tick();
    };
    move(1, low ? 30000 : 0);
    panel.advance();
    panel.advance();
    for (int i = 0; i < 4; ++i) {
        const int first = i % 2 ? -30000 : 30000;
        move(i, first);
        panel.advance();
        move(i, -first);
        panel.advance();
        move(i, low && i == 1 ? 30000 : 0);
    }
    check(panel.mapped && panel.liveInput(), "stick calibration");
    panel.listen(1);
    check(SDL_SetJoystickVirtualButton(js, 7, true), "button");
    SDL_UpdateJoysticks();
    panel.tick();
    check(panel.bound(1), "switch binding");
    panel.save();
    rc::Profile profile;
    check(rc::selected() == device.key && rc::load(device, profile), "reload");
    rc::Values values{};
    check(profile.lowThrottle == low && rc::sample(js, profile, values) && rc::ready(profile, values),
          "neutral");
    for (int i = 0; i < 4; ++i) {
        move(i, -15000);
        check(rc::sample(js, profile, values) && values[i] == -.5 && !rc::ready(profile, values),
              "channel and polarity");
        move(i, low && i == 1 ? 30000 : 0);
    }
    check(SDL_SetJoystickVirtualButton(js, 7, false), "button release");
    move(1, -30000);
    Session gl;
    gl.radio.scan();
    gpu::Pilot vk(false, 0, false, false, false, true);
    LaunchSettings settings;
    settings.map = 2;
    settings.mode = GPS;
    settings.wind = 0;
    vk.configure(settings);
    settings.renderer = settings.engine = LaunchSettings::gl;
    launchOpenGL(gl, settings);
    auto step = [&] {
        vk.advance(.03);
        gl.tick(.03, true);
    };
    step();
    check(gl.radio.mapped() && vk.radio.mapped() && gl.radio.needCentre && vk.radio.needCentre,
          "profile and start lock");
    move(1, low ? 30000 : 0);
    step();
    check(!gl.radio.needCentre && !vk.radio.needCentre, "neutral unlock");
    move(1, -30000);
    for (int i = 0; i < 12; ++i)
        step();
    check(gl.f.started && vk.f.started && gl.f.flying > 0 && vk.f.flying > 0, "takeoff");
    check(SDL_DetachVirtualJoystick(id), "disconnect");
    step();
    check(gl.page == Page::Pause && vk.paused && gl.radio.missing() && vk.radio.missing(),
          "pause after loss");
    panel.tick();
    check(!panel.available() && identify(js) == Model::Unknown && !rc::sample(js, profile, values),
          "loss of radio");
    SDL_CloseJoystick(js);
}
} // namespace

int main() try {
    identification();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    check(SDL_Init(SDL_INIT_GAMEPAD), "SDL");
    for (auto model : {Model::RC2, Model::RC3})
        for (bool low : {false, true})
            calibrate(model, low);
    SDL_Quit();
    std::cout << "FPV 2 / 3 • virtual SDL, menu, calibration, binding, profile, both flight loops, loss OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << " • " << SDL_GetError() << '\n';
    SDL_Quit();
    return 1;
}
