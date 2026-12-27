#pragma once
#include <SDL3/SDL.h>
#include <filesystem>
#include <ostream>
#include <string>

namespace ik::gpu {
// This opt-in sequence starts after timing. Use the same event path as a
// player, but keep the final pose frozen, even when the map is closed.
template <class Game> void checkNavigationPad(Game &game, const std::string &id, std::ostream &report) {
    auto &p = game.pilot;
    auto &map = p.navigation;
    auto &radio = p.radio;
    const auto original = map.destination;
    const auto position = p.f.a.p;
    const auto time = p.f.flying;
    const auto file = id + "-pad-test.txt";
    if (std::filesystem::exists(file) || radio.dev)
        throw std::runtime_error("Profil du test manette non isolé");
    map.favorites.file = file;
    map.closeMap();
    p.paused = false;
    int steps = 0, target = -1;
    const char *status = "unavailable", *model = "none";
    const auto until = SDL_GetTicks() + 90000;
    auto show = [&](const std::string &message) {
        p.padGuide = message;
        if (!game.frame(true, {}, true))
            throw std::runtime_error("Affichage du guide interrompu");
        SDL_Delay(20);
    };
    if (SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        const auto connectUntil = SDL_GetTicks() + 12000;
        while (!radio.dev && SDL_GetTicks() < connectUntil) {
            SDL_PumpEvents();
            int count = 0;
            auto ids = SDL_GetGamepads(&count);
            for (bool preferSony : {true, false})
                for (int i = 0; i < count && !radio.dev; ++i) {
                    if (SDL_IsJoystickVirtual(ids[i]) ||
                        (preferSony && SDL_GetGamepadTypeForID(ids[i]) != SDL_GAMEPAD_TYPE_PS5))
                        continue;
                    radio.dev = SDL_OpenGamepad(ids[i]);
                }
            SDL_free(ids);
            if (!radio.dev)
                show("TEST MANETTE     Connecte la manette au ThinkPad");
        }
    }
    if (radio.dev) {
        const auto type = SDL_GetGamepadType(radio.dev);
        const bool ps = type == SDL_GAMEPAD_TYPE_PS5;
        model = ps                                                                     ? "DualSense"
                : type == SDL_GAMEPAD_TYPE_XBOXONE || type == SDL_GAMEPAD_TYPE_XBOX360 ? "Xbox"
                                                                                       : "Gamepad";
        status = "timeout";
        const char *chord = ps ? "Maintiens L1 et appuie sur Create (à gauche du pavé tactile)"
                               : "Maintiens LB et appuie sur Retour (View)";
        const char *instructions[] = {
            chord,
            ps ? "Carré   Ouvrir les destinations" : "X   Ouvrir les destinations",
            "Croix directionnelle vers le bas   Choisir un autre lieu",
            ps ? "Triangle   Ajouter aux favoris" : "Y   Ajouter aux favoris",
            ps ? "Carré   Afficher les favoris" : "X   Afficher les favoris",
            ps ? "Croix   Confirmer la destination" : "A   Confirmer la destination",
            ps ? "Triangle   Viser le départ" : "Y   Viser le départ",
            ps ? "Triangle   Retrouver la destination" : "Y   Retrouver la destination",
            ps ? "Rond   Fermer la carte" : "B   Fermer la carte",
            chord};
        constexpr SDL_GamepadButton sequence[] = {SDL_GAMEPAD_BUTTON_BACK,      SDL_GAMEPAD_BUTTON_WEST,
                                                  SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_NORTH,
                                                  SDL_GAMEPAD_BUTTON_WEST,      SDL_GAMEPAD_BUTTON_SOUTH,
                                                  SDL_GAMEPAD_BUTTON_NORTH,     SDL_GAMEPAD_BUTTON_NORTH,
                                                  SDL_GAMEPAD_BUTTON_EAST,      SDL_GAMEPAD_BUTTON_BACK};
        SDL_FlushEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN);
        while (steps < 10 && SDL_GetTicks() < until) {
            if (!SDL_GamepadConnected(radio.dev)) {
                status = "disconnected";
                break;
            }
            show("MANETTE    " + std::to_string(steps + 1) + "/10      " + instructions[steps] +
                 "      |      Échap   Passer");
            SDL_Event e;
            bool skip = false;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                    (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) ||
                    e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                    skip = true;
                    break;
                }
                if (e.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.gbutton.button != sequence[steps] ||
                    !radio.accepts(e.gbutton))
                    continue;
                if (sequence[steps] == SDL_GAMEPAD_BUTTON_BACK &&
                    !radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
                    continue;
                p.event(e);
                if (steps == 2)
                    target = map.selected();
                const bool valid[] = {map.expanded && p.paused,
                                      map.editing && map.selected() == original,
                                      target >= 0 && target != original && map.destination == original,
                                      map.favorites.contains(target) && !map.favoriteError,
                                      map.favoriteOnly && map.selected() == target,
                                      !map.editing && map.destination == target && p.paused,
                                      map.returning,
                                      !map.returning && map.destination == target,
                                      !map.expanded && !p.paused && !p.quit,
                                      map.expanded && p.paused && map.favorites.contains(target) &&
                                          map.destination == target};
                if (!valid[steps] || p.f.a.p != position || p.f.flying != time)
                    throw std::runtime_error("Échec du test manette à l'étape " + std::to_string(steps + 1));
                ++steps;
                break;
            }
            if (skip) {
                status = "skipped";
                break;
            }
        }
        if (steps == 10)
            status = "complete";
        SDL_CloseGamepad(radio.dev);
        radio.dev = nullptr;
    }
    std::filesystem::remove(file);
    show(steps == 10 ? "MANETTE    10/10    Destination et favoris validés    |    Fin du test"
                     : "TEST MANETTE     " + std::to_string(steps) + "/10    |    Vérification incomplète");
    report << "Pad type = " << model << "\nPad steps = " << steps << "\nPad status = " << status << '\n';
}
} // namespace ik::gpu
