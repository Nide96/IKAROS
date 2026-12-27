#pragma once
#include "application.hpp"

namespace ik::menu {
// Use the launcher's actual button handler and never launch a child or save a profile.
struct StreetGuide {
    int step = 0;
    street_launch::Request start;
    int id;
    explicit StreetGuide(Model &m, bool resume = false) : start(m.street.point), id(m.street.id) {
        if (resume) {
            // Resume at the approved six-metre draft, without sending or
            // counting any synthetic input for the first five actions.
            m.street.point.height = 6.;
            m.street.check();
            step = 5;
        }
    }
    static constexpr SDL_GamepadButton sequence[] = {
        SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_WEST,
        SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_START};
    const char *prompt(bool ps) const {
        constexpr const char *sony[]{"Enfonce le stick gauche jusqu’au clic, sans l’incliner", "Rond   Reviens à la rue", "Croix directionnelle droite   Décale de 1 m",
            "Croix directionnelle gauche   Reviens au point", "Triangle   Monte à 6 m", "Carré   Bouton de gauche parmi les 4 symboles, retour à 5 m",
            "R1   Bouton du dessus à droite, tourne de 5°", "L1   Bouton du dessus à gauche, rétablis le cap", "Croix   Bouton du bas parmi les 4 symboles, prépare le vol", "Options   Petit bouton à droite du pavé tactile"};
        constexpr const char *other[]{"Clic stick gauche   Ouvre la recherche", "B   Reviens à la rue", "Croix directionnelle droite   Décale de 1 m",
            "Croix directionnelle gauche   Reviens au point", "Y   Monte à 6 m", "X   Reviens à 5 m",
            "RB   Tourne le cap de 5°", "LB   Rétablis le cap", "A   Prépare le vol", "Menu   Confirme le départ"};
        return ps ? sony[step] : other[step];
    }
    bool advance(const Controls &app) {
        const auto &m = app.m;
        const auto &p = m.street.point;
        const bool atOrigin = p.x == start.x && p.z == start.z;
        const bool accepted = !m.street.open() && m.s.streetLaunch() && m.s.streetId == id &&
            m.s.streetHeading == start.heading && m.s.streetHeight == start.height &&
            m.s.streetX == std::lround(10 * start.x) && m.s.streetZ == std::lround(10 * start.z);
        const bool ok[] = {m.editingDestination && m.street.open(), !m.editingDestination && m.street.open(),
            std::abs(p.x-start.x-1.) < .001 && p.z == start.z, atOrigin, p.height == 6., p.height == 5.,
            p.heading == std::fmod(start.heading + 5.,360.), p.heading == start.heading && m.street.validation.ok,
            accepted && app.result == Stay, accepted && app.result == Launch};
        if (step < 0 || step >= 10 || !ok[step])
            return false;
        ++step;
        return true;
    }
};

inline int runStreetGuide(bool resume) {
#if SDL_VERSION_ATLEAST(3,4,0)
    SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "gpu", SDL_HINT_OVERRIDE);
    SDL_SetHintWithPriority(SDL_HINT_GPU_DRIVER, "vulkan", SDL_HINT_OVERRIDE);
    Settings s;
    selectStreet(s);
    s.fullscreen = 1;
    s.language = 0;
    Window app(s, true);
    auto device = SDL_GetGPURendererDevice(app.renderer);
    if (!device || std::string_view(SDL_GetGPUDeviceDriver(device)) != "vulkan")
        throw std::runtime_error("Lanceur sans contexte GPU Vulkan");
    const std::string gpu = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device), SDL_PROP_GPU_DEVICE_NAME_STRING,"");
    std::ifstream pin("local/benchmark-gpu.txt");
    std::string wanted;
    if (!std::getline(pin,wanted) || wanted.empty() || !gpu.starts_with(wanted))
        throw std::runtime_error("Périphérique du lanceur inattendu");
    std::cout << "Menu Vulkan = " << gpu << std::endl;
    app.m.startStreet(true);
    if (!app.m.street.open() || !app.m.street.validation.ok)
        throw std::runtime_error("Rue de référence indisponible");
    StreetGuide guide(app.m, resume);
    const int first = guide.step;
    auto show = [&](const std::string &text) {
        app.guide = text;
        app.paint();
    };
    SDL_RaiseWindow(app.window);
    auto until = SDL_GetTicks() + 60000;
    std::string kind = "none", status = "unavailable";
    SDL_JoystickID pad = 0;
    bool ps = false;
    show("MA RUE     Connecte la manette     |     Échap pour passer");
    while (guide.step < 10 && SDL_GetTicks() < until) {
        SDL_Event e{};
        if (!SDL_WaitEventTimeout(&e, 80))
            e.type = 0;
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
            (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)) {
            status = "skipped";
            break;
        }
        if (!pad) {
            app.findPad();
            if (!app.controller || SDL_IsJoystickVirtual(SDL_GetGamepadID(app.controller)))
                continue;
            pad = SDL_GetGamepadID(app.controller);
            auto type = SDL_GetGamepadType(app.controller);
            ps = type == SDL_GAMEPAD_TYPE_PS5;
            kind = ps ? "DualSense" : app.identity.xbox ? "Xbox" : "Gamepad";
            status = "timeout";
            until = SDL_GetTicks() + 120000;
            app.dirty = true;
        }
        if (!SDL_GamepadConnected(app.controller)) {
            status = "disconnected";
            break;
        }
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.which == pad &&
            e.gbutton.button == StreetGuide::sequence[guide.step] && SDL_GetKeyboardFocus() == app.window) {
            app.event(e);
            if (!guide.advance(app))
                throw std::runtime_error("Commande Ma rue incorrecte " + std::to_string(guide.step+1));
            until = SDL_GetTicks() + 120000;
            if (guide.step == 10) {
                status = "complete";
                break;
            }
            app.dirty = true;
        }
        if (app.dirty || e.type == SDL_EVENT_WINDOW_EXPOSED || e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
            show("MA RUE    " + std::to_string(guide.step+1) + "/10      " + guide.prompt(ps));
    }
    const auto done = std::to_string(guide.step-first) + "/" + std::to_string(10-first);
    show("MA RUE    " + done + (resume ? " commandes validées     |     Fin du test"
                                        : "     |     Vol automatique, relâche les commandes"));
    if (resume) {
        const auto deviceName = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device), SDL_PROP_GPU_DEVICE_NAME_STRING,"");
        if (gpu != deviceName || !(SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN))
            throw std::runtime_error("Contexte du lanceur modifié");
        std::cout << "Menu final = " << gpu << std::endl;
    }
    std::cout << "Pad type = " << kind << "\nPad steps = " << (guide.step-first) << "\nPad status = " << status << std::endl;
    SDL_Delay(2000);
    return 0;
#else
    throw std::runtime_error("SDL 3.4 requis pour vérifier le GPU du lanceur");
#endif
}
} // namespace ik::menu
