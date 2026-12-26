// CPU only. Drive both live input loops with the same eight-channel SDL
// transmitter. No window, graphics context, controller hardware or player files.
#include "gpu/pilot.hpp"
#include "launch_gl.hpp"
#include "screens.hpp"
#include <chrono>
#include <filesystem>
#include <stdexcept>

namespace {
using namespace ik;
namespace fs = std::filesystem;

void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

struct Workspace {
    fs::path previous = fs::current_path();
    fs::path dir =
        fs::absolute(fs::temp_directory_path()) /
        ("ikaros-rc-flight-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Workspace() {
        require(fs::create_directory(dir), "Dossier temporaire");
        fs::create_directory(dir / "local");
        fs::current_path(dir);
    }
    ~Workspace() {
        std::error_code ec;
        fs::current_path(previous, ec);
        fs::remove_all(dir, ec);
    }
};

void exercise() {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.name = "IKAROS Test Flight Radio";
    desc.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    desc.vendor_id = 0xff01;
    desc.product_id = 3;
    desc.naxes = 8;
    SDL_JoystickID id{};
    SDL_Joystick *js{};
    auto attach = [&] {
        id = SDL_AttachVirtualJoystick(&desc);
        js = SDL_OpenJoystick(id);
        require(js && !SDL_IsGamepad(id), "Radio virtuelle sans mappage Gamepad");
    };
    auto detach = [&] {
        SDL_CloseJoystick(js);
        require(SDL_DetachVirtualJoystick(id), "Déconnexion de la radio");
        SDL_UpdateJoysticks();
    };
    attach();
    const auto device = rc::devices({id}).at(0);
    rc::Profile profile;
    profile.layout = 1;
    profile.lowThrottle = true;
    for (int i = 0; i < 4; ++i)
        profile.axis[i].channel = i + 2;
    require(rc::save(device, profile) && rc::selectDevice(device.key), "Profil radio de test");
    auto throttle = [&](Sint16 value) {
        // Mode 1 maps throttle to the right vertical stick, physical channel 5.
        for (int i = 2; i <= 5; ++i)
            require(SDL_SetJoystickVirtualAxis(js, i, i == 5 ? value : 0), "Commande virtuelle");
        SDL_UpdateJoysticks();
    };
    throttle(-32768);
    Session session;
    session.radio.scan();
    require(session.radio.mapped(), "Sélection de la radio");
    session.radio.acro().expo[2] = 25;
    require(session.radio.saveAcro(), "Préférence Acro de la radio");
    LaunchSettings settings;
    settings.map = 2;
    settings.mode = ACRO;
    settings.fpvProfile = LaunchSettings::Expert;
    settings.fpvMotor = 80;
    settings.wind = 0;
    gpu::Pilot pilot(false, 0, false, false, false, true);
    pilot.configure(settings);
    settings.renderer = settings.engine = LaunchSettings::gl;
    launchOpenGL(session, settings);
    auto advance = [&] {
        pilot.advance(.05);
        session.tick(.05, true);
    };
    auto checkAcro = [&] {
        for (auto *f : {&session.f, &pilot.f})
            require(f->mode == ACRO && f->acro.expo[2] == 25 &&
                        f->controller().motorTau == f->c.motorTau * .8,
                    "Profil de la radio et réglage moteur du lanceur conservés ensemble");
    };
    advance();
    checkAcro();
    require(session.radio.needCentre && pilot.radio.needCentre && session.f.grounded && pilot.f.grounded,
            "Départ gaz hauts bloqué dans les deux moteurs");
    throttle(32767);
    advance();
    require(!session.radio.needCentre && !pilot.radio.needCentre && session.f.grounded && pilot.f.grounded,
            "Gaz bas au repos");
    throttle(-32768);
    advance();
    require(session.f.started && pilot.f.started && session.u.gas == 1, "Décollage dans les deux moteurs");

    // Vulkan receives the event. The classic pilot must also detect a missed
    // removal while polling, before either simulation can advance another tick.
    const auto glTime = session.f.flying, vkTime = pilot.f.flying;
    detach();
    SDL_Event event{};
    event.type = SDL_EVENT_JOYSTICK_REMOVED;
    event.jdevice.which = id;
    pilot.event(event);
    require(pilot.paused && pilot.radio.missing(), "Pause immédiate sur événement SDL");
    advance();
    require(session.page == Page::Pause && session.radio.missing() && session.u.gas == 0 &&
                session.f.flying == glTime && pilot.f.flying == vkTime,
            "Pause et remise à zéro même en l'absence de l'événement");
    attach();
    throttle(-32768);
    event.type = SDL_EVENT_JOYSTICK_ADDED;
    event.jdevice.which = id;
    pilot.event(event);
    session.radio.deviceEvent(event, false);
    advance();
    require(pilot.paused && session.page == Page::Pause && session.radio.needCentre && pilot.radio.needCentre,
            "La reconnexion ne relance pas le vol");
    throttle(32767);
    advance();
    require(!session.radio.needCentre && !pilot.radio.needCentre, "Gaz abaissés pendant la pause");
    throttle(-32768);
    SDL_Event unpause{};
    unpause.type = SDL_EVENT_KEY_DOWN;
    unpause.key.key = SDLK_P;
    pilot.event(unpause);
    session.key(SDLK_ESCAPE);
    advance();
    require(!pilot.paused && session.page == Page::Fly && session.radio.needCentre &&
                pilot.radio.needCentre && session.u.gas == 0,
            "Nouvelle protection à la reprise");
    checkAcro();
    session.radio.close();
    detach();
}
} // namespace

int main() try {
    Workspace work;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    require(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL");
    exercise();
    SDL_Quit();
    std::cout << "Radio virtuelle • départ, déconnexion et reprise dans les deux moteurs sur CPU OK\n";
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    SDL_Quit();
    return 1;
}
