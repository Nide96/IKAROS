#include "bridge.hpp"

namespace ik::rcn3 {
bool Bridge::select(Model profile) {
    if (enabled && requested() && profile == model())
        return true;
    const char *key = nullptr;
    switch (profile) {
    case Model::Auto:
        key = "auto";
        break;
    case Model::N1:
        key = "n1";
        break;
    case Model::N2:
        key = "n2";
        break;
    case Model::N3:
        key = "n3";
        break;
    default:
        return false;
    }
    // Tear down the old joystick first. Changing its USB label changes the
    // profile identity and must never carry stick samples to another model.
    stop();
    if (!SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "IKAROS_RC_NX", key, true))
        return false;
    enabled = true;
    return true;
}

void Bridge::enable(bool value) {
    if (value == enabled)
        return;
    if (value) {
        select(Model::Auto);
        return;
    }
    stop();
    auto *env = SDL_GetEnvironment();
    SDL_UnsetEnvironmentVariable(env, "IKAROS_RC_NX");
    SDL_UnsetEnvironmentVariable(env, "IKAROS_RC_N3");
    enabled = false;
}
} // namespace ik::rcn3
