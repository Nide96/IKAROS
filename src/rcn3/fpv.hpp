#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <string_view>

namespace ik::rcn3::fpv {
// Identify an SDL joystick, never a serial port. A generic product string
// (C5 / DJI Virtual Joystick) does not identify a generation.
enum class Model { Unknown, RC2, RC3, Generic };

inline Model classify(Uint16 vendor, Uint16 product, std::string_view productName, bool simulated = false) {
    if (vendor && vendor != 0x2ca3)
        return Model::Unknown;
    std::string key;
    for (unsigned char c : productName) {
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            key += char(c);
    }
    std::string_view model = key;
    if (!vendor && !model.starts_with("dji"))
        return Model::Unknown;
    // The host may prepend a manufacturer to an already branded product.
    for (std::string_view prefix : {"dji", "technologycoltd", "dji"})
        if (model.starts_with(prefix))
            model.remove_prefix(prefix.size());
    if (model.ends_with("usb"))
        model.remove_suffix(3);
    if (model == "fpvremotecontroller2" || model == "fpvcontroller2" || model == "fpvrc2")
        return Model::RC2;
    if (model == "fpvremotecontroller3" || model == "fpvcontroller3" || model == "fpvrc3")
        return Model::RC3;
    if (!simulated && vendor == 0x2ca3 && (product == 0x1020 || product == 0x1021) &&
        (model == "c5" || model == "virtualjoystick"))
        return Model::Generic;
    return Model::Unknown;
}

inline Model identify(SDL_JoystickID id) {
    if (!id)
        return Model::Unknown;
    const auto *raw = SDL_GetJoystickNameForID(id);
    return classify(SDL_GetJoystickVendorForID(id), SDL_GetJoystickProductForID(id), raw ? raw : "",
                    SDL_IsJoystickVirtual(id));
}
inline Model identify(SDL_Joystick *js) {
    if (!js || !SDL_JoystickConnected(js) || SDL_GetNumJoystickAxes(js) < 4)
        return Model::Unknown;
    return identify(SDL_GetJoystickID(js));
}
inline const char *name(Model m) {
    switch (m) {
    case Model::RC2:
        return "DJI FPV Remote Controller 2";
    case Model::RC3:
        return "DJI FPV Remote Controller 3";
    case Model::Generic:
        return "DJI HID";
    default:
        return "";
    }
}
inline const char *hint(Model m, bool english) {
    if (m == Model::Unknown)
        return "";
    return english ? "Spring throttle? Self-centering. Otherwise rest at bottom."
                   : "Gaz à ressort ? Retour au centre. Sinon, repos en bas.";
}
} // namespace ik::rcn3::fpv
