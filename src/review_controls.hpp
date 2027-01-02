#pragma once
#include "i18n.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace ik::review_controls {
inline SDL_Keycode key(SDL_GamepadButton b) {
    switch (b) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return SDLK_UP;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return SDLK_LEFT;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return SDLK_RIGHT;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return SDLK_DOWN;
    default: return SDLK_UNKNOWN;
    }
}

// A step holds the chosen pose, even at the exact moment of contact.
// Times are relative on Vulkan and absolute in an OpenGL Blackbox.
inline bool move(SDL_Keycode k, double &time, double start, double end, bool &held) {
    if (k == SDLK_UP) {
        time = std::max(start, end - 1.);
        held = true;
    } else if (k == SDLK_DOWN) {
        time = std::clamp(time, start, end);
        held = !held;
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        time = std::clamp(std::clamp(time, start, end) + (k == SDLK_LEFT ? -.25 : .25), start, end);
        held = true;
    } else
        return false;
    return true;
}

inline const char *hint(bool held) {
    return held ? tr("Gauche / Droite   0,25 s     Bas   Reprendre", "Left / Right   0.25 s     Down   Resume")
                : tr("Gauche / Droite   0,25 s     Bas   Pause", "Left / Right   0.25 s     Down   Pause");
}
} // namespace ik::review_controls
