#pragma once
#include <SDL3/SDL.h>
#include <memory>
#include <string>

namespace ik::menu {
// Only this small helper knows the udev rule. Neither the launcher nor
// Python is elevated. The command line never contains a device or user name.
struct UsbAccess {
    enum class State {
        Idle,
        Checking,
        Ready,
        Installing,
        Installed,
        Conflict,
        Unavailable,
        Invalid,
        Cancelled,
        Denied,
        Failed
    };
    using Start = SDL_Process *(*)(bool);
    State state = State::Idle;
    bool open = false;

    explicit UsbAccess(Start start = runHelper) : start(start) {}
    bool busy() const { return bool(job); }
    bool canInstall() const {
        return state == State::Ready || state == State::Cancelled || state == State::Denied;
    }
    void check() { begin(false); }
    void install() {
        if (open && canInstall())
            begin(true);
    }
    bool poll() {
        int code = -1;
        if (!job || !SDL_WaitProcess(job.get(), false, &code))
            return false;
        job.reset();
        // Keep these codes in sync with Status in docs/rc-n3/usb.py.
        // Never count a successful spawn or an empty script as installation.
        switch (code) {
        case 10:
            state = state == State::Checking ? State::Ready : State::Failed;
            break;
        case 11:
            state = State::Installed;
            break;
        case 12:
            state = State::Conflict;
            break;
        case 13:
            state = State::Unavailable;
            break;
        case 14:
            state = State::Invalid;
            break;
        case 126:
            state = State::Cancelled;
            break;
        case 127:
            state = State::Denied;
            break;
        default:
            state = State::Failed;
        }
        return true;
    }

  private:
    Start start;
    std::unique_ptr<SDL_Process, decltype(&SDL_DestroyProcess)> job{nullptr, SDL_DestroyProcess};
    static SDL_Process *runHelper(bool install) {
        const auto *base = SDL_GetBasePath();
        if (!base)
            return nullptr;
        const auto path = std::string(base) + "../docs/rc-n3/usb.py";
        const char *args[]{"/usr/bin/python3",
                           "-I",
                           "-B",
                           "-S",
                           path.c_str(),
                           install ? "--menu-install" : "--menu-check",
                           nullptr};
        return SDL_CreateProcess(args, false);
    }
    void begin(bool install) {
        if (job)
            return;
        job.reset(start(install));
        state = !job ? State::Failed : install ? State::Installing : State::Checking;
    }
};
} // namespace ik::menu
