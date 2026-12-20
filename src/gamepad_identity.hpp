#pragma once
#include <SDL3/SDL.h>
#include <string_view>

namespace ik {
struct GamepadIdentity {
    bool dualSense, deckPad, xbox;
};

inline GamepadIdentity identifyGamepad(SDL_Gamepad *dev, bool deckHost) {
    if (!dev)
        return {};
    const auto type = SDL_GetGamepadType(dev);
    auto isXbox = [](SDL_GamepadType t) {
        return t == SDL_GAMEPAD_TYPE_XBOX360 || t == SDL_GAMEPAD_TYPE_XBOXONE;
    };
    const bool ps5 = type == SDL_GAMEPAD_TYPE_PS5;
    const bool dualSense = ps5 && SDL_GetGamepadVendor(dev) == 0x054c &&
                           (SDL_GetGamepadProduct(dev) == 0x0ce6 || SDL_GetGamepadProduct(dev) == 0x0df2);
    // Steam Input can expose the built-in pad as an Xbox or generic device.
    // Keep PlayStation prompts when an external Sony controller is paired.
    const auto *name = SDL_GetGamepadName(dev);
    const bool deckPad =
        !ps5 && ((name && std::string_view(name).find("Steam Deck") != std::string_view::npos) ||
                 (deckHost && (isXbox(type) || type == SDL_GAMEPAD_TYPE_STANDARD)));
    return {dualSense, deckPad,
            !dualSense && (deckPad || isXbox(SDL_GetRealGamepadType(dev)) || isXbox(type))};
}
} // namespace ik
