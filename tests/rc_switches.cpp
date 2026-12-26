// CPU only. Exercise the live input loops with the same virtual transmitter.
// No window, graphics context, controller hardware or player files.
#include "gpu/pilot.hpp"
#include "launch_gl.hpp"
#include "screens.hpp"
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
    std::string dir = (fs::absolute(fs::temp_directory_path()) / "ikaros-switches-XXXXXX").string();
    Workspace() {
        require(mkdtemp(dir.data()), "Dossier temporaire");
        fs::current_path(dir);
        fs::create_directory("local");
    }
    ~Workspace() {
        std::error_code ec;
        fs::current_path(previous, ec);
        fs::remove_all(dir, ec);
    }
};

struct Transmitter {
    SDL_JoystickID id{};
    SDL_Joystick *js{};
    explicit Transmitter(bool gamepad = false) { attach(gamepad); }
    ~Transmitter() {
        if (js)
            SDL_CloseJoystick(js);
        if (id)
            SDL_DetachVirtualJoystick(id);
    }
    void attach(bool gamepad = false) {
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.name = gamepad ? "IKAROS Test Switch Pad" : "IKAROS Test Switch Radio";
        desc.type = gamepad ? SDL_JOYSTICK_TYPE_GAMEPAD : SDL_JOYSTICK_TYPE_FLIGHT_STICK;
        desc.vendor_id = 0xff01;
        desc.product_id = gamepad ? 5 : 4;
        desc.naxes = 8;
        desc.nbuttons = 16;
        id = SDL_AttachVirtualJoystick(&desc);
        js = SDL_OpenJoystick(id);
        require(js && SDL_IsGamepad(id) == gamepad, "Périphérique virtuel SDL");
    }
    void detach() {
        SDL_CloseJoystick(js);
        js = nullptr;
        require(SDL_DetachVirtualJoystick(id), "Déconnexion");
        id = 0;
        SDL_UpdateJoysticks();
    }
    void axis(int index, Sint16 value) {
        require(SDL_SetJoystickVirtualAxis(js, index, value), "Position de l'axe");
    }
    void button(int index, bool value) {
        require(SDL_SetJoystickVirtualButton(js, index, value), "Position du bouton");
    }
};

rc::Profile bindings() {
    rc::Profile p;
    for (int i = 0; i < 4; ++i)
        p.axis[i].channel = i;
    p.layout = 3; // Right-hand throttle.
    p.lowThrottle = true;
    p.switches[0] = {rc::Source::Button, 0};
    p.switches[1] = {rc::Source::AxisHigh, 6};
    p.switches[2] = {rc::Source::Button, 1};
    return p;
}

void legacyAndGamepad() {
    Transmitter tx(true);
    const auto device = rc::devices({tx.id}).at(0);
    require(rc::selectDevice(device.key), "Sélection de la manette");
    // The original file format has no switches. Its throttle must keep working.
    std::ofstream legacy(rc::profilePath(device.key));
    legacy << "IKAROS-RC-1 8 2 0 5\n";
    for (int i = 0; i < 4; ++i)
        legacy << i << " 0 -32768 32767\n";
    legacy.close();
    Radio r;
    r.scan();
    require(r.mapped() && !r.armRequired(), "Profil antérieur sans armement obligatoire");
    for (int i = 0; i < 4; ++i)
        tx.axis(i, 0);
    SDL_UpdateJoysticks();
    r.update(.02, 1.);
    tx.axis(1, -32768);
    SDL_UpdateJoysticks();
    r.update(.02, 2.);
    require(r.sticks(.02, ACRO).gas > .99, "Gaz sans interrupteur d'armement");
    r.close();

    auto p = bindings();
    p.switches[1] = {rc::Source::AxisLow, 0};
    require(!rc::save(device, p), "Aucun interrupteur sur un axe de vol");
    p.switches[1] = p.switches[2];
    require(!rc::save(device, p), "Pas de double affectation");
    p.switches[1] = {rc::Source::Button, 16};
    require(!rc::save(device, p), "Bouton absent");
    p.switches[1] = {rc::Source::AxisHigh, 5};
    require(rc::save(device, p), "Affectation de la gâchette et des boutons");
    r.scan();
    require(r.armRequired() && !r.accepts(SDL_GAMEPAD_BUTTON_SOUTH) && !r.accepts(SDL_GAMEPAD_BUTTON_EAST) &&
                r.accepts(SDL_GAMEPAD_BUTTON_NORTH),
            "Boutons réservés sans neutraliser les autres raccourcis");
    tx.axis(5, 32767);
    SDL_UpdateJoysticks();
    require(SDL_GetGamepadAxis(r.dev, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 25000 &&
                r.trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) == 0,
            "La gâchette affectée au mode ne freine plus");
    r.close();

    // Reassign the camera button to Mode and remove Arm. SDL emits both a
    // joystick and a gamepad event for this one physical press.
    p.switches[0] = {};
    p.switches[1] = {rc::Source::Button, SDL_GAMEPAD_BUTTON_NORTH};
    require(rc::save(device, p), "Suppression de l'armement");
    tx.axis(1, 0);
    tx.axis(3, 32767);
    tx.axis(5, -32768);
    SDL_UpdateJoysticks();
    gpu::Pilot pilot(false, 0, false, false, false, true);
    pilot.advance(.025);
    require(!pilot.radio.armRequired() && pilot.radio.accepts(SDL_GAMEPAD_BUTTON_SOUTH) &&
                pilot.f.mode == GPS,
            "La commande d'origine redevient disponible");
    const int camera = pilot.camera;
    SDL_FlushEvents(SDL_EVENT_JOYSTICK_BUTTON_DOWN, SDL_EVENT_JOYSTICK_BUTTON_UP);
    SDL_FlushEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN);
    tx.button(SDL_GAMEPAD_BUTTON_NORTH, true);
    SDL_UpdateJoysticks();
    SDL_Event e{};
    bool gamepadEvent = false;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.which == tx.id &&
            e.gbutton.button == SDL_GAMEPAD_BUTTON_NORTH)
            gamepadEvent = true;
        if (e.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
            pilot.event(e);
    }
    pilot.advance(.025);
    require(gamepadEvent && pilot.camera == camera && pilot.f.mode == ALT,
            "Le bouton réaffecté change de mode sans changer la caméra");
    tx.axis(3, -32768);
    SDL_UpdateJoysticks();
    pilot.advance(.025);
    require(pilot.f.started && pilot.f.mode == ALT, "Décollage sans armement après suppression");
}

void exercise() {
    Transmitter tx;
    const auto device = rc::devices({tx.id}).at(0);
    require(rc::save(device, bindings()) && rc::selectDevice(device.key), "Enregistrement de la radio");
    auto held = [&] {
        for (int i = 0; i < 4; ++i)
            tx.axis(i, i == 3 ? 32767 : 0);
        tx.axis(6, 32767);
        tx.button(0, true);
        SDL_UpdateJoysticks();
    };
    held();
    Session gl;
    gl.radio.scan();
    gl.radio.acro().expo[1] = 37;
    require(gl.radio.saveAcro(), "Profil Acro de la radio");
    gpu::Pilot vk(false, 0, false, false, false, true);
    LaunchSettings settings;
    settings.map = 2;
    settings.mode = ACRO;
    settings.wind = 0;
    settings.fpvProfile = LaunchSettings::Expert;
    settings.fpvMotor = 80;
    vk.configure(settings);
    settings.renderer = settings.engine = LaunchSettings::gl;
    launchOpenGL(gl, settings);
    auto advance = [&](double dt = .025) {
        SDL_UpdateJoysticks();
        vk.advance(dt);
        gl.tick(dt, true);
    };
    auto button = [&](int i, bool pressed) {
        tx.button(i, pressed);
        advance();
    };
    // Both SDL events may arrive between two polls, when the button itself
    // already reads "released". A tap from another controller must be ignored.
    auto tap = [&](SDL_JoystickID deviceId) {
        for (auto type : {SDL_EVENT_JOYSTICK_BUTTON_DOWN, SDL_EVENT_JOYSTICK_BUTTON_UP}) {
            SDL_Event e{};
            e.jbutton.type = type;
            e.jbutton.which = deviceId;
            e.jbutton.button = 0;
            e.jbutton.down = type == SDL_EVENT_JOYSTICK_BUTTON_DOWN;
            vk.event(e);
            gl.radio.switchButton(e.jbutton);
        }
        advance();
    };
    auto axis = [&](int i, Sint16 value) {
        tx.axis(i, value);
        advance();
    };
    auto armed = [&](bool expected) { return vk.radio.armed == expected && gl.radio.armed == expected; };
    auto mode = [&](Mode m) { return vk.f.mode == m && gl.f.mode == m; };
    auto checkAcro = [&] {
        for (auto *f : {&gl.f, &vk.f})
            require(f->mode == ACRO && f->acro.expo[1] == 37 &&
                        f->controller().motorTau == f->c.motorTau * .8,
                    "Réglages pilote et moteur Acro conservés");
    };
    advance();
    advance();
    require(armed(false) && mode(ACRO), "Aucun déclenchement au branchement");
    checkAcro();
    button(0, false);
    axis(6, -32768);
    axis(3, -32768);
    button(0, true);
    axis(3, 32767);
    require(armed(false) && !gl.f.started && !vk.f.started,
            "Armement refusé à gaz hauts, sans effet différé");
    button(0, false);
    button(0, true);
    advance();
    require(armed(true), "Une impulsion arme, le maintien ne désarme pas");
    button(0, false);
    button(0, true);
    require(armed(false), "Seconde impulsion au sol");
    button(0, false);
    tap(tx.id + 1);
    require(armed(false), "Impulsion d'une autre radio ignorée");
    tap(tx.id);
    require(armed(true), "Impulsion brève entre deux images");
    for (Mode next : {SPORT, GPS, ALT, ANGLE, ACRO}) {
        axis(6, 32767);
        axis(6, 13000);
        axis(6, 18000);
        axis(6, -32768);
        require(mode(next) && armed(true), "Une seule transition par activation de l'axe");
    }
    checkAcro();
    axis(3, -32768);
    require(gl.f.started && vk.f.started, "Décollage autorisé après armement");
    button(0, true);
    require(armed(true) && !gl.f.grounded && !vk.f.grounded, "Pas de coupure des moteurs en vol");
    button(1, true);
    axis(3, 32767);
    advance();
    require(!gl.f.started && !vk.f.started && armed(false), "Réinitialisation et désarmement");
    checkAcro();
    button(0, false);
    button(0, true);
    advance();
    require(armed(true), "Maintenir le reset ne relance pas le vol en boucle");
    button(1, false);
    tx.detach();
    advance();
    require(gl.page == Page::Pause && vk.paused && armed(false), "Déconnexion, pause et désarmement");
    tx.attach();
    held();
    SDL_Event e{};
    e.type = SDL_EVENT_JOYSTICK_ADDED;
    e.jdevice.which = tx.id;
    vk.event(e);
    gl.radio.deviceEvent(e, false);
    advance();
    button(0, false);
    button(0, true);
    require(gl.page == Page::Pause && vk.paused && armed(false), "Pas d'armement pendant la pause");
    e = {};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = SDLK_ESCAPE;
    gl.key(SDLK_ESCAPE);
    vk.event(e);
    advance();
    require(gl.page == Page::Fly && !vk.paused && armed(false) && mode(ACRO),
            "Les interrupteurs restés enclenchés à la reconnexion sont ignorés");
    checkAcro();
    button(0, false);
    button(0, true);
    require(armed(true), "Nouvelle impulsion après reconnexion");
    e.key.key = SDLK_R;
    vk.event(e);
    gl.key(SDLK_R);
    advance();
    require(armed(false), "La touche R réinitialise également l'armement");

    // Emulate the in-air Sport trial state without loading a 3D city. Poll
    // controls with no elapsed physics time so no map queries are needed.
    for (auto *f : {&gl.f, &vk.f}) {
        f->rush.begin(0);
        f->started = true;
        f->grounded = false;
        f->select(SPORT);
    }
    gl.f.perth = true;
    tx.axis(6, -32768);
    advance(0.);
    tx.axis(6, 32767);
    tx.axis(3, -32768);
    advance(0.);
    require(mode(SPORT) && gl.u.gas > .99 && vk.radio.sticks(.025, SPORT).gas > .99,
            "Mode Sport imposé et commandes disponibles pour un défi commencé en vol");
    gl.radio.close();
}
} // namespace

int main() try {
    Workspace workspace;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    require(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL");
    legacyAndGamepad();
    exercise();
    SDL_Quit();
    std::cout << "Interrupteurs radio et commandes de vol sur CPU OK\n";
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    SDL_Quit();
    return 1;
}
