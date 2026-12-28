#pragma once
#include "radio_setup.hpp"
#include "rcn3/fpv.hpp"

namespace ik::menu {
// Diagnostic taps the same input as the game, before calibration. Its device,
// extrema and button history are transient and independent of the pilot's draft.
struct RadioMonitor {
    struct Axis {
        int value = 0, low = 101, high = -101;
    };
    struct Button {
        bool held = false, seen = false;
    };
    static constexpr int axesPerPage = 6, buttonsPerPage = 8;
    std::vector<Axis> axes;
    std::vector<Button> buttons;
    std::string name;
    int index = -1, page = 0;
    bool serial = false;
    rcn3::fpv::Model fpv = rcn3::fpv::Model::Unknown;

    int pages() const {
        return std::max({1, (int(axes.size()) + axesPerPage - 1) / axesPerPage,
                        (int(buttons.size()) + buttonsPerPage - 1) / buttonsPerPage});
    }
    void clear() {
        for (auto &a : axes)
            a.low = a.high = a.value;
        for (auto &b : buttons)
            b.seen = b.held;
    }
    void cycle(const std::vector<rc::Device> &list, int direction) {
        const int n = int(list.size()) + 1;
        const int next = (indexOf(list, requested) + 1 + direction + n) % n - 1;
        requested = next < 0 ? 0 : list[next].id;
        select(list);
    }
    bool automatic() const { return !requested; }
    bool testing(SDL_JoystickID id) const { return js && SDL_GetJoystickID(js.get()) == id; }
    void select(const std::vector<rc::Device> &list) {
        index = indexOf(list, requested);
        if (index < 0) {
            requested = 0;
            // Do not mistake a second, ordinary gamepad for the radio.
            int best = 0;
            for (int i = 0; i < int(list.size()); ++i) {
                const auto id = list[i].id;
                const int rank = rcn3::ours(SDL_GetJoystickFromID(id)) ? 3 :
                                 rcn3::fpv::identify(id) != rcn3::fpv::Model::Unknown ? 2 : !list[i].gamepad;
                if (rank > best) {
                    index = i;
                    best = rank;
                }
            }
        }
        const auto id = index < 0 ? 0 : list[index].id;
        if (js && id == SDL_GetJoystickID(js.get()) && SDL_JoystickConnected(js.get()))
            return;
        js.reset(id ? SDL_OpenJoystick(id) : nullptr);
        if (!js)
            index = -1;
        page = 0;
        axes.assign(js ? list[index].axes : 0, {});
        buttons.assign(js ? list[index].buttons : 0, {});
        serial = rcn3::ours(js.get());
        fpv = rcn3::fpv::identify(js.get());
        name = !js ? "" : fpv != rcn3::fpv::Model::Unknown ? rcn3::fpv::name(fpv) : list[index].name;
        sample();
    }
    // Preserve taps shorter than one refresh.
    bool press(const SDL_JoyButtonEvent &e) {
        if (e.type != SDL_EVENT_JOYSTICK_BUTTON_DOWN || !js || e.which != SDL_GetJoystickID(js.get()) ||
            e.button >= buttons.size() || buttons[e.button].seen)
            return false;
        buttons[e.button].seen = true;
        return true;
    }
    bool sample() {
        if (!js || !SDL_JoystickConnected(js.get()))
            return false;
        bool changed = false;
        for (int i = 0; i < int(axes.size()); ++i) {
            auto &a = axes[i];
            const int v = int(std::lround(SDL_GetJoystickAxis(js.get(), i) * 100. / 32767));
            changed |= a.value != v;
            a.value = v;
            a.low = std::min(v, a.low);
            a.high = std::max(v, a.high);
        }
        for (int i = 0; i < int(buttons.size()); ++i) {
            auto &b = buttons[i];
            const bool down = SDL_GetJoystickButton(js.get(), i);
            changed |= down != b.held;
            b.held = down;
            b.seen |= down;
        }
        return changed;
    }

  private:
    SDL_JoystickID requested = 0;
    std::unique_ptr<SDL_Joystick, decltype(&SDL_CloseJoystick)> js{nullptr, SDL_CloseJoystick};
    static int indexOf(const std::vector<rc::Device> &list, SDL_JoystickID id) {
        for (int i = 0; i < int(list.size()); ++i)
            if (list[i].id == id)
                return i;
        return -1;
    }
};
} // namespace ik::menu
