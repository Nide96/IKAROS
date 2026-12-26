#include "menu/radio_setup.hpp"
#include "radio.hpp"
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

// Each run owns its own local/ including when called directly from the project directory.
struct Workspace {
    fs::path previous = fs::current_path();
    fs::path dir =
        fs::absolute(fs::temp_directory_path()) /
        ("ikaros-rc-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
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

SDL_JoystickID attach(bool gamepad = false) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.name = gamepad ? "IKAROS Test Pad" : "IKAROS Test Radio";
    desc.type = gamepad ? SDL_JOYSTICK_TYPE_GAMEPAD : SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    desc.vendor_id = 0xff01;
    desc.product_id = gamepad ? 2 : 1;
    desc.naxes = 8;
    desc.nbuttons = gamepad ? 16 : 4;
    auto id = SDL_AttachVirtualJoystick(&desc);
    require(id && SDL_IsGamepad(id) == gamepad, "Type de contrôleur virtuel SDL");
    return id;
}

// Physical stick order LX, LY, RX, RY with right/up positive. The two left axes have reversed
// polarity relative to SDL. The other four channels include an unrelated switch held high.
constexpr std::array<int, 4> channel{5, 2, 7, 0};
void move(SDL_Joystick *js, std::array<double, 4> sticks) {
    constexpr int travel[]{-23000, 27000, 29000, -25000};
    constexpr int trim[]{840, -700, 500, -1200};
    for (int i = 0; i < 4; ++i)
        require(SDL_SetJoystickVirtualAxis(js, channel[i], Sint16(trim[i] + travel[i] * sticks[i])),
                "Déplacement du manche");
    require(SDL_SetJoystickVirtualAxis(js, 3, 30000), "Interrupteur auxiliaire");
    SDL_UpdateJoysticks();
}

void calibrate(menu::RadioSetup &setup, SDL_Joystick *js) {
    std::array<double, 4> rest{};
    if (setup.lowThrottle)
        rest[1] = -1; // Mode 2
    auto accept = [&](std::array<double, 4> pos) {
        move(js, pos);
        setup.tick();
        setup.advance();
    };
    setup.advance();
    require(setup.step == 0, "Début de l'assistant");
    accept(rest);
    accept(rest);
    require(setup.step == 1, "Refus d'une butée sans mouvement");
    accept({1, rest[1], 0, 1});
    require(setup.step == 1, "Refus de deux voies simultanées");
    for (int i = 0; i < 4; ++i) {
        auto pos = rest;
        pos[i] = 1;
        accept(pos);
        require(setup.step == 2 + 2 * i, "Détection de la voie");
        if (i == 0) {
            accept(pos);
            require(setup.step == 2, "Refus d'une double butée identique");
        }
        pos[i] = -1;
        accept(pos);
        if (i == 0) {
            accept(pos);
            require(setup.step == 3, "Refus d'une voie déjà affectée");
        }
    }
    require(setup.step == -1 && setup.mapped, "Fin de l'étalonnage");
    for (int i = 0; i < 4; ++i)
        require(setup.axis(i) == channel[i] + 1 && setup.inverted(i) == (i < 2), "Voie et sens affichés");
}

void pick(menu::RadioSetup &setup, SDL_JoystickID id) {
    for (size_t n = 0; n <= setup.list.size(); ++n) {
        setup.cycle(1);
        setup.tick();
        if (setup.index >= 0 && setup.list[setup.index].id == id)
            return;
    }
    throw std::runtime_error("Périphérique absent de la liste");
}

void exercise(SDL_JoystickID pad) {
    auto id = attach();
    auto *js = SDL_OpenJoystick(id);
    require(js, "Ouverture de la radio virtuelle");
    menu::RadioSetup setup;
    setup.tick();
    require(setup.index == -1 && rc::selected().empty(), "Sélection automatique initiale");
    pick(setup, id);
    require(setup.layout == 2, "Disposition mode 2 par défaut");
    const auto device = setup.list[setup.index];
    if (!setup.lowThrottle)
        setup.toggleThrottle();
    setup.changeDead(1);
    const int dead = setup.dead;
    calibrate(setup, js);
    require(rc::selected().empty(), "Le brouillon n'active pas la radio");
    setup.save();
    require(setup.active && rc::selected() == device.key, "Activation du profil");
    setup.leave();

    menu::RadioSetup again;
    again.tick();
    require(again.active && again.mapped && again.lowThrottle && again.dead == dead, "Relecture du profil");
    auto auxiliary = [&](Sint16 value) {
        require(SDL_SetJoystickVirtualAxis(js, 3, value), "Interrupteur auxiliaire");
        SDL_UpdateJoysticks();
        again.tick();
    };
    again.listen(1);
    auxiliary(16500);
    require(again.listening == 1, "La sortie d'une butée ne doit pas apprendre la position de repos");
    auxiliary(-28000);
    require(again.bound(1) && again.pressed(1), "Apprentissage de la butée négative");
    again.listen(2);
    auxiliary(30000);
    require(!again.bound(2) && again.listening == 2, "Un seul usage par interrupteur");
    again.cancel();
    again.cancel();
    require(again.active && !again.bound(1), "Annulation sans modification du profil de vol");
    again.advance();
    auto otherPad = attach(true);
    again.tick();
    require(again.step == 0 && again.available(), "Ajout d'une manette sans interrompre l'assistant");
    require(SDL_DetachVirtualJoystick(otherPad), "Débranchement de la seconde manette");
    again.tick();
    again.cancel();
    require(again.step == -1 && rc::selected() == device.key, "Annulation sans perte du profil");
    again.changeDead(1);
    again.changeLayout(-1);
    require(!again.mapped && !again.active, "Déplacer les gaz bas impose un nouvel étalonnage");
    again.save();
    again.cancel();
    require(again.active && again.mapped && again.layout == 2 && again.dead == dead,
            "Restauration du dernier profil validé");
    again.leave();
    rc::Profile profile;
    Axes raw{};
    move(js, {1, 1, -1, -1});
    require(rc::load(device, profile) && rc::sample(js, profile, raw) && raw[0] > .99 && raw[1] < -.99 &&
                raw[2] < -.99 && raw[3] > .99,
            "Polarités normalisées des quatre voies");

    Radio radio;
    double now = 0;
    auto poll = [&](bool lost = false) {
        now += 1.1;
        require(radio.update(.016, now) == lost, "Signalement unique de la perte de la radio");
        return radio.sticks(.016, ACRO);
    };
    auto u = poll();
    require(radio.connected() && !radio.dev && radio.needCentre && !u.gas && !u.yaw && !u.roll && !u.pitch,
            "Protection au démarrage sans prise de contrôle par la manette");
    move(js, {});
    poll();
    require(radio.needCentre, "Gaz centrés insuffisants pour une radio à gaz bas");
    move(js, {0, -1, 0, 0});
    require(poll().gas < -.99 && !radio.needCentre, "Déverrouillage gaz en bas");
    move(js, {.005, 0, 0, 0});
    require(!poll().yaw && std::abs(radio.cal.dead - dead * .01) < .0001, "Zone morte du profil");
    for (int i = 0; i < 4; ++i)
        for (int sign : {-1, 1}) {
            Axes pos{};
            pos[i] = sign;
            move(js, pos);
            poll();
            for (auto mode : {GPS, ALT, ANGLE, ACRO, SPORT}) {
                u = radio.sticks(.016, mode);
                Axes commands{u.yaw, u.gas, u.roll, u.pitch};
                for (int j = 0; j < 4; ++j)
                    require(std::abs(commands[j] - pos[j]) < .01,
                            "Voies indépendantes dans chaque mode de vol");
            }
        }

    SDL_CloseJoystick(js);
    require(SDL_DetachVirtualJoystick(id), "Débranchement de la radio");
    SDL_UpdateJoysticks();
    u = poll(true);
    require(!u.gas && !u.yaw && !u.roll && !u.pitch, "Effacement immédiat des commandes");
    poll();
    require(radio.missing() && !radio.connected() && SDL_IsGamepad(pad),
            "Perte de la radio sans basculement vers la manette");
    id = attach();
    js = SDL_OpenJoystick(id);
    require(js && id != device.id, "Nouvelle instance SDL de la radio");
    move(js, {0, 1, 0, 0});
    auto twin = attach();
    poll();
    require(radio.missing() && !radio.connected(), "Pas de sélection entre deux radios indiscernables");
    require(SDL_DetachVirtualJoystick(twin), "Débranchement du doublon");
    SDL_UpdateJoysticks();
    require(poll().gas == 0 && radio.connected() && radio.needCentre, "Reconnexion verrouillée");
    move(js, {0, -1, 0, 0});
    require(poll().gas < -.99 && !radio.needCentre, "Profil retrouvé à la reconnexion");
    radio.close();

    menu::RadioSetup centered;
    centered.tick();
    require(centered.active && centered.lowThrottle && centered.layout == 2,
            "Profil chargé après reconnexion");
    centered.toggleThrottle();
    centered.changeLayout(-1);
    require(centered.layout == 1, "Disposition mode 1");
    calibrate(centered, js);
    for (int layout : {1, 4, 3}) {
        require(centered.layout == layout && centered.mapped, "Changement de disposition à gaz centrés");
        centered.save();
        move(js, {});
        poll();
        require(radio.connected() && !radio.needCentre && radio.layout() == layout, "Gaz centrés au repos");
        move(js, {1, 1, -1, -1});
        u = poll();
        const int gasSign = layout == 4 ? 1 : -1;
        const int yawSign = layout == 1 ? 1 : -1;
        require(u.gas * gasSign > .99 && u.pitch * gasSign < -.99 && u.yaw * yawSign > .99 &&
                    u.roll * yawSign < -.99,
                "Affectation des quatre commandes selon la disposition");
        radio.close();
        centered.changeLayout(-1);
    }
    centered.leave();
    std::ofstream(rc::profilePath(device.key)) << "truncated";
    require(!rc::load(device, profile), "Refus d'un profil tronqué");
    centered.tick();
    require(!centered.mapped && !centered.editing() && centered.available(),
            "Un profil illisible laisse le choix de quitter ou de recalibrer");
    centered.advance();
    require(centered.editing() && centered.step == 0, "Nouvel étalonnage disponible");
    centered.cancel();
    require(!centered.editing(), "Sortie de l'assistant avec un profil illisible");
    centered.leave();
    poll();
    require(radio.missing() && !radio.connected(), "Pas de repli automatique sur profil illisible");
    SDL_CloseJoystick(js);
    require(SDL_DetachVirtualJoystick(id), "Débranchement final de la radio");
}

void gamepadProfile(SDL_JoystickID pad) {
    auto *js = SDL_OpenJoystick(pad);
    require(js, "Ouverture de la manette");
    menu::RadioSetup setup;
    setup.tick();
    pick(setup, pad);
    if (setup.lowThrottle)
        setup.toggleThrottle();
    calibrate(setup, js);
    setup.save();
    setup.leave();

    Radio radio;
    radio.scan();
    move(js, {});
    radio.update(.016, 1.);
    require(radio.dev && radio.mapped() && !radio.needCentre && radio.acro().tilt == 17,
            "Profil Acro de la manette conservé après affectation des voies");
    // Physical axis 5 is also RT in SDL's default gamepad mapping. It must not brake the roll.
    require(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_SOUTH, true), "Bouton témoin");
    move(js, {-1, 0, 1, 0});
    radio.update(.016, 2.);
    auto u = radio.sticks(.016, SPORT);
    require(SDL_GetGamepadAxis(radio.dev, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 20000 && u.yaw < -.99 &&
                u.roll > .99 && radio.button(SDL_GAMEPAD_BUTTON_SOUTH),
            "Pas de double commande par la gâchette et boutons fonctionnels");
    radio.close();
    setup.tick();
    for (size_t n = 0; n < setup.list.size() && setup.index >= 0; ++n)
        setup.cycle(1);
    setup.save();
    require(setup.active && rc::selected().empty(), "Retour volontaire au mode automatique");
    setup.leave();
    SDL_CloseJoystick(js);
    require(SDL_DetachVirtualJoystick(pad), "Débranchement de la manette");
}
} // namespace

int main() try {
    Workspace work;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    require(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL");
    auto pad = attach(true);
    ik::Radio legacy;
    require(legacy.open(pad), "Manette avant personnalisation");
    legacy.acro().tilt = 17;
    require(legacy.saveAcro(), "Profil Acro existant");
    legacy.close();
    exercise(pad);
    gamepadProfile(pad);
    SDL_Quit();
    std::cout << "Radio SDL virtuelle • assistant, profils, commandes de vol et reconnexion OK\n";
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    SDL_Quit();
    return 1;
}
