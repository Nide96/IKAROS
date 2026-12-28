#pragma once
#include "protocol.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <memory>
#include <string>

namespace ik::rcn3 {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
inline constexpr auto stale = 200ms;
inline bool ourName(std::string_view name) {
    return name == modelLabel(Model::Auto) || name == modelLabel(Model::N1) ||
           name == modelLabel(Model::N2) || name == modelLabel(Model::N3) ||
           name == modelLabel(Model::N2, true);
}
inline bool ours(SDL_Joystick *js) {
    if (!js || !SDL_IsJoystickVirtual(SDL_GetJoystickID(js)) || SDL_GetJoystickVendor(js) != 0x2ca3 ||
        SDL_GetJoystickProduct(js) != 0x1020)
        return false;
    const auto *name = SDL_GetJoystickName(js);
    if (!name || !ourName(name))
        return false;
    const bool reduced = std::string_view(name) == modelLabel(Model::N2, true);
    return SDL_GetNumJoystickAxes(js) == (reduced ? 5 : 6) &&
           SDL_GetNumJoystickButtons(js) == (reduced ? 0 : 4);
}
struct Report {
    Input input;
    Clock::time_point axes{}, keys{};
    uint64_t generation = 0, samples = 0;
    bool axesOnly = false;
    bool live(Clock::time_point now) const {
        return generation && axes != Clock::time_point{} && now - axes < stale &&
               (axesOnly || (keys != Clock::time_point{} && now - keys < stale));
    }
};

// Owned by the main thread. The serial reader never calls SDL.
class VirtualRadio {
    SDL_JoystickID id = 0;
    SDL_Joystick *js = nullptr;
    uint64_t generation = 0;

  public:
    VirtualRadio() = default;
    VirtualRadio(const VirtualRadio &) = delete;
    ~VirtualRadio() { detach(); }
    void detach();
    bool present(const Report &report, Clock::time_point now);
    SDL_JoystickID device() const { return id; }
};

enum class State { Disabled, Searching, Absent, Permission, Busy, Ambiguous, NoReply, Live, Lost };

class Bridge {
    struct Reader;
    std::unique_ptr<Reader> reader;
    VirtualRadio radio;
    bool enabled;

  public:
    explicit Bridge(bool enable);
    ~Bridge();
    static bool requested() {
        if (const char *selected = SDL_getenv("IKAROS_RC_NX"))
            return parseModel(selected).has_value();
        const char *legacy = SDL_getenv("IKAROS_RC_N3");
        return legacy && std::string_view(legacy) == "1";
    }
    State state() const;
    bool select(Model profile);
    void enable(bool value);
    void stop();
    bool tick();
    Report report() const;
    std::string status() const;
};
} // namespace ik::rcn3
