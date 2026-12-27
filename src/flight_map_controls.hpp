#pragma once
#include <SDL3/SDL.h>

namespace ik::nav {
// Both renderers feed the same keys to the paused map. The secondary
// functions of X and Y are only active while choosing a destination.
inline SDL_Keycode mapKey(SDL_GamepadButton b, bool editing) {
    switch (b) {
    case SDL_GAMEPAD_BUTTON_BACK:
    case SDL_GAMEPAD_BUTTON_START:
    case SDL_GAMEPAD_BUTTON_EAST:
        return SDLK_ESCAPE;
    case SDL_GAMEPAD_BUTTON_NORTH:
        return editing ? SDLK_F2 : SDLK_HOME;
    case SDL_GAMEPAD_BUTTON_WEST:
        return editing ? SDLK_TAB : SDLK_N;
    case SDL_GAMEPAD_BUTTON_SOUTH:
        return editing ? SDLK_RETURN : SDLK_UNKNOWN;
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
        return editing ? SDLK_DELETE : SDLK_UNKNOWN;
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        return SDLK_UP;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        return SDLK_DOWN;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        return SDLK_LEFT;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        return SDLK_RIGHT;
    default:
        return SDLK_UNKNOWN;
    }
}

inline void mapTextInput(SDL_Window *window, bool editing) {
    if (editing == SDL_TextInputActive(window))
        return;
    if (editing)
        SDL_StartTextInput(window);
    else
        SDL_StopTextInput(window);
}
} // namespace ik::nav
