#include "screens.hpp"
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void controls(Session &g) {
    auto &r = g.radio;
    auto *js = SDL_GetGamepadJoystick(r.dev);
    auto axis = [&](SDL_GamepadAxis a, Sint16 value) {
        require(SDL_SetJoystickVirtualAxis(js, a, value), "Axe virtuel indisponible");
    };
    auto read = [&]() {
        SDL_UpdateJoysticks();
        r.update(.016, .016);
        return r.sticks(.016, SPORT);
    };
    auto button = [&](SDL_GamepadButton b, bool down) {
        require(SDL_SetJoystickVirtualButton(js, b, down), "Bouton virtuel indisponible");
        SDL_UpdateJoysticks();
        require(r.button(b) == down, "Mappage SDL du bouton");
        if (down)
            g.padKey(b);
    };
    auto tap = [&](SDL_GamepadButton b) {
        button(b, true);
        button(b, false);
    };

    axis(SDL_GAMEPAD_AXIS_LEFTX, 23000);
    axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    auto u = read();
    require(r.needCentre && u.yaw == 0 && u.gas == 0, "Protection au branchement, LT comprise");
    axis(SDL_GAMEPAD_AXIS_LEFTX, 0);
    require(read().gas == 0 && r.needCentre, "LT maintenue au retour des sticks au neutre");
    axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    read();
    require(r.needCentre, "RT maintenue au retour des sticks au neutre");
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    read();
    require(!r.needCentre, "Déverrouillage au neutre");
    axis(SDL_GAMEPAD_AXIS_LEFTX, -32768);
    axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    axis(SDL_GAMEPAD_AXIS_RIGHTX, 22000);
    axis(SDL_GAMEPAD_AXIS_RIGHTY, 17000);
    u = read();
    require(u.gas == 1 && u.yaw == -1 && u.roll > .4 && u.roll < .8 && u.pitch < -.2 && -u.pitch < u.roll,
            "Mode 2 Xbox");
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    u = read();
    require(!u.roll && !u.pitch && u.gas == 1 && u.yaw == -1, "RT freine uniquement la translation");
    for (auto a :
         {SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY})
        axis(a, 0);
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    require(abs(read().gas + .255) < .001, "Descente fine par LT");
    axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    read();

    g.chosen = 2;
    tap(SDL_GAMEPAD_BUTTON_SOUTH);
    require(g.page == Page::Fly && g.autoFly, "A lance la démonstration");
    g.checkButton(false);
    tap(SDL_GAMEPAD_BUTTON_SOUTH);
    require(!g.autoFly && g.manual, "A prend les commandes");
    tap(SDL_GAMEPAD_BUTTON_NORTH);
    require(g.camera == 1, "Y active la FPV");
    button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    bool fps = g.showFps;
    tap(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    require(g.sound.track.music == Music::Off && g.showFps == fps && !g.muted, "Musique sur LB + RS");
    tap(SDL_GAMEPAD_BUTTON_LEFT_STICK);
    require(g.note == "Musique coupée" && g.sound.track.music == Music::Off, "LB + LS avec la musique coupée");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    tap(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    require(g.sound.track.music == Music::Auto, "Retour de la musique adaptative");
    tap(SDL_GAMEPAD_BUTTON_DPAD_UP);
    button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
    require(g.f.mode == SPORT, "LB + Haut active le mode Sport");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.page == Page::Photo, "RB ouvre la photo en vol");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.page == Page::Fly, "RB ferme la photo");
    tap(SDL_GAMEPAD_BUTTON_BACK);
    require(g.page == Page::Help, "Affichage ouvre le guide");
    tap(SDL_GAMEPAD_BUTTON_EAST);
    require(g.page == Page::Pause, "B revient à la pause");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.page == Page::Config, "RB ouvre les réglages en pause");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.acroTab, "RB ouvre le profil Acro");
    tap(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    tap(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    tap(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    tap(SDL_GAMEPAD_BUTTON_NORTH);
    require(r.acro().rate[0] > 0 && r.acro().inverted[0] && r.acro().rate[1] == 0, "Roulis personnalisé");
    tap(SDL_GAMEPAD_BUTTON_EAST);
    require(g.page == Page::Config && !g.acroTab, "B revient aux réglages");
    tap(SDL_GAMEPAD_BUTTON_EAST);
    tap(SDL_GAMEPAD_BUTTON_START);
    require(g.page == Page::Fly, "Menu reprend le vol");

    g.log.push(g.f, {}, true);
    g.f.flying += .02;
    g.f.a.v = -5. * up;
    g.f.solidHit("Ponton", up);
    g.log.push(g.f, {}, true);
    g.saved = true;
    g.finishFlight();
    require(g.page == Page::Impact, "Séquence de collision");
    r.effects(g.f, false, 1., true);
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.page == Page::Photo, "RB ouvre la photo pendant le choc");
    tap(SDL_GAMEPAD_BUTTON_EAST);
    tap(SDL_GAMEPAD_BUTTON_BACK);
    require(g.page == Page::Replay, "Affichage ouvre la relecture depuis le choc");
    tap(SDL_GAMEPAD_BUTTON_SOUTH);
    require(g.page == Page::Replay && g.rate == 0, "A suspend la relecture");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.page == Page::Photo, "RB ouvre la photo en relecture");
    tap(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    require(g.page == Page::Replay && g.rate == 0, "RB préserve la pause en relecture");
    tap(SDL_GAMEPAD_BUTTON_SOUTH);
    require(g.page == Page::Replay && g.rate > 0, "A reprend la relecture");
    tap(SDL_GAMEPAD_BUTTON_EAST);
    require(g.page == Page::Result, "B ferme la relecture");
    tap(SDL_GAMEPAD_BUTTON_WEST);
    require(g.page == Page::Fly && !g.f.crashed && g.log.frames.empty(), "X relance le vol");
    g.home();
    g.chosen = 8;
    tap(SDL_GAMEPAD_BUTTON_WEST);
    require(g.f.rush.active && g.f.mode == SPORT && g.camera == 1, "X lance les arcades");
    button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    tap(SDL_GAMEPAD_BUTTON_WEST);
    require(g.f.paris && !g.f.rush.active && g.f.departure == 16, "LB + X revient à Rivoli");
    const std::string first = g.sound.track.trackName();
    tap(SDL_GAMEPAD_BUTTON_LEFT_STICK);
    require(g.page == Page::Fly && g.f.freeFly && g.f.departure == 16 && g.sound.track.music == Music::Auto &&
                first != g.sound.track.trackName() && g.note.ends_with(g.sound.track.trackName()),
            "LB + LS doit changer de morceau sans terminer le vol libre");
    tap(SDL_GAMEPAD_BUTTON_WEST);
    require(g.f.rush.active, "LB + X relance le défi");
    for (int i = 1; i <= 4; ++i) {
        tap(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        require(g.r.weather == i % 4 && g.f.rush.active && g.f.mode == SPORT, "LB + Bas change la météo");
    }
    button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
}
void exercise(Uint16 product, bool deck = false) {
    bool vibrated = false;
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.name = "IKAROS Test Pad";
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.vendor_id = product ? 0x045e : 0;
    desc.product_id = product;
    desc.naxes = 6;
    desc.nbuttons = 16;
    desc.userdata = &vibrated;
    desc.Rumble = [](void *data, Uint16 low, Uint16 high) {
        *static_cast<bool *>(data) = low && high;
        return true;
    };
    auto id = SDL_AttachVirtualJoystick(&desc);
    Session g;
    auto &r = g.radio;
    r.deckHost = deck;
    require(id && r.open(id) && SDL_GetGamepadID(r.dev) == id, "Ouverture de la manette virtuelle");
    require(r.deckPad == deck, "Identification de la manette Steam Input");
    r.nextScan = 100;
    require(r.xbox == bool(product) && !r.sony && !r.adaptive && !r.resistance(42), "Identification Xbox");
    constexpr auto prompt = "Croix Rond Carré Triangle L1 R1 L2 R2 Options Create Pavé tactile";
    require(r.labels(prompt) == (product ? "A B X Y LB RB LT RT Menu Affichage RB" : prompt),
            "Libellés propres à la manette");
    if (product) {
        std::filesystem::remove(r.acroPath());
        r.readAcro();
        controls(g);
        require(vibrated, "Deux moteurs de vibration virtuels");
        auto saved = r.acro();
        r.close();
        require(r.acro() == AcroProfile{}, "Le clavier garde son profil");
        require(r.open(id) && r.needCentre && r.acro() == saved && saved.inverted[0],
                "Profil chargé à la reconnexion, sticks verrouillés");
        std::filesystem::remove(r.acroPath());
    }
    require(SDL_DetachVirtualJoystick(id), "Débranchement virtuel");
    SDL_UpdateJoysticks();
    require(!SDL_GamepadConnected(r.dev), "Manette encore connectée");
    r.close();
    require(!r.dev && !r.xbox && !r.sony && !r.deckPad, "Retour au clavier");
}
} // namespace
int main(int argc, char **argv) {
    (void)perthMap(true);
    (void)parisTraffic();
    std::filesystem::path work = argc > 1 ? argv[1] : ".work/xbox-test";
    std::filesystem::create_directories(work / "local");
    std::filesystem::current_path(work);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    require(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL");
    for (auto product : {0x028e, 0x02ea, 0x0b13, 0}) // Xbox 360, One, Series and generic control
        exercise(product);
    exercise(0x02ea, true);
    SDL_Quit();
    std::cout << "Xbox virtuelle • 360, One, Series, commandes, photo, relecture et vibrations OK\n";
}
