// CPU only. Synthetic C5 sysfs, DUML over a local socket pair, SDL virtual sticks.
#include "rcn3/serial.hpp"
#include <atomic>
#include <fstream>
#include <iostream>
#include <poll.h>
#include <set>
#include <stdexcept>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace fs = std::filesystem;
using namespace ik::rcn3;

static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}

struct Bus {
    fs::path root = fs::temp_directory_path() / ("ikaros-rc-nx-" + std::to_string(getpid()));
    fs::path tty = root / "tty";
    Bus() { check(fs::create_directory(root), "temporary sysfs"); }
    ~Bus() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    void radio(const fs::path &usb, int n) {
        fs::create_directories(usb);
        std::ofstream(usb / "idVendor") << "2ca3\n";
        std::ofstream(usb / "idProduct") << "1020\n";
        std::ofstream(usb / "product") << "C5\n";
        std::ofstream(usb / "bNumInterfaces") << " 6\n";
        for (int i = 0; i < 6; ++i) {
            const auto part = usb / ("if" + std::to_string(i));
            fs::create_directory(part);
            std::ofstream(part / "bInterfaceClass") << (i < 2 ? "ff" : (i % 2 ? "0a" : "02"));
            if (i == 2 || i == 4) {
                int port = i == 2 ? n : 3 - n;
                auto dev = tty / ("ttyACM" + std::to_string(port));
                fs::create_directories(dev);
                fs::create_directory_symlink(fs::absolute(part), dev / "device");
                std::ofstream(dev / "dev") << "166:" << port << '\n';
            }
        }
    }
};

static void identities() {
    Bus b;
    auto first = b.root / "a";
    b.radio(first, 0);
    auto ports = discover(b.tty);
    check(ports.size() == 2 && !ambiguous(ports), "C5 pair");
    std::ofstream(first / "bNumInterfaces") << "7\n";
    check(discover(b.tty).empty(), "incomplete enumeration");
    fs::create_directory(first / "hid");
    std::ofstream(first / "hid/bInterfaceClass") << "03\n";
    check(discover(b.tty).empty(), "FPV composite C5 must never receive DUML");
    std::ofstream(first / "hid/bInterfaceClass") << "ff\n";
    for (auto pid : {"0040", "1021", "ffff"}) {
        std::ofstream(first / "idProduct") << pid;
        check(discover(b.tty).empty(), "unexpected USB product ID");
    }
    std::ofstream(first / "idProduct") << "1020";
    b.radio(b.root / "b", 1);
    ports = discover(b.tty);
    check(ports.size() == 4 && ports.front().usb == ports.back().usb && ambiguous(ports),
          "interleaved ACM devices");
    std::cout << "USB • C5, incomplete enumeration, HID exclusion and interleaved radios OK\n";
}

enum class Keys { Full, None, Corrupt, Lost };
static Report exchange(Model selected, Keys keys) {
    int pair[2];
    check(socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK, 0, pair) == 0, "socketpair");
    Stats stats;
    Report result;
    std::atomic<bool> done{}, received{};
    std::jthread reader([&](std::stop_token stop) {
        session(
            pair[0], 2, stop,
            [&](const Report &r) {
                result = r;
                received = true;
            },
            stats, selected);
        done = true;
    });
    unsigned keyQueries = 0;
    auto end = Clock::now() + 2500ms;
    while (!done && Clock::now() < end && !(received && keys != Keys::Lost)) {
        pollfd p{pair[1], POLLIN, 0};
        if (poll(&p, 1, 10) < 1)
            continue;
        std::array<uint8_t, 16> request{};
        const auto count = read(pair[1], request.data(), request.size());
        check(count == 13 || count == 14, "request size");
        const auto cmd = Query(request[10]);
        if (cmd == Query::Simulator)
            continue;
        check(cmd == Query::Axes || cmd == Query::Keys, "unexpected request");
        const bool axes = cmd == Query::Axes;
        if (!axes) {
            ++keyQueries;
            if (keys == Keys::None || (keys == Keys::Lost && keyQueries > 1))
                continue;
        }
        // RC151 axes come from the radio module. Exercise the main-board address too.
        std::vector<uint8_t> b{0x55,
                               uint8_t(axes ? 38 : 58),
                               4,
                               0,
                               uint8_t(axes && selected != Model::N1 ? 14 : 6),
                               10,
                               request[6],
                               request[7],
                               0x80,
                               6,
                               request[10]};
        b.resize(b[1]);
        if (axes) {
            constexpr std::array channels{364, 1684, 364, 1684, 1684, 1024, 1024, 1024};
            for (size_t i = 0; i < channels.size(); i++) {
                b[13 + 3 * i] = uint8_t(channels[i]);
                b[14 + 3 * i] = uint8_t(channels[i] >> 8);
            }
        } else {
            b[28] = 0x20;
            b[29] = 0x60;
        }
        b[3] = header(b);
        auto sum = crc(Bytes(b).first(b.size() - 2));
        b[b.size() - 2] = uint8_t(sum);
        b.back() = uint8_t(sum >> 8) ^ uint8_t(!axes && keys == Keys::Corrupt);
        check(write(pair[1], b.data(), b.size()) == ssize_t(b.size()), "emulated response");
    }
    bool timedOut = !done && !(received && keys != Keys::Lost);
    reader.request_stop();
    reader.join();
    close(pair[0]);
    close(pair[1]);
    check(!timedOut && stats.axes && keyQueries, "serial activity");
    if (keys == Keys::Corrupt)
        check(stats.badCRC > 0 && !received, "bad key checksum must not enable reduced mode");
    if (keys == Keys::Lost)
        check(received && !result.axesOnly && stats.keys == 1 && !result.live(Clock::now()),
              "key timeout must disconnect");
    if (keys == Keys::None && selected == Model::N2)
        check(received && result.axesOnly && stats.axes >= 10 && keyQueries > 2 && !stats.keys &&
                  result.keys == Clock::time_point{},
              "N2 five axes");
    if (keys == Keys::None && selected != Model::N2)
        check(!received, "reduced mode requires explicit N2");
    if (keys == Keys::Full)
        check(received && !result.axesOnly && result.input.buttons[0], "six axes and keys");
    return result;
}

static std::string guid(SDL_JoystickID id) {
    char text[64]{};
    SDL_GUIDToString(SDL_GetJoystickGUIDForID(id), text, sizeof(text));
    return text;
}

static void profiles() {
    auto *env = SDL_GetEnvironment();
    SDL_UnsetEnvironmentVariable(env, "IKAROS_RC_NX");
    SDL_UnsetEnvironmentVariable(env, "IKAROS_RC_N3");
    check(!Bridge::requested() && Bridge(false).state() == State::Disabled &&
              Bridge(true).state() == State::Searching,
          "explicit activation");
    SDL_SetEnvironmentVariable(env, "IKAROS_RC_N3", "1", true);
    check(Bridge::requested() && model() == Model::N3, "legacy opt-in");
    SDL_SetEnvironmentVariable(env, "IKAROS_RC_NX", "unknown", true);
    check(!Bridge::requested(), "reject invalid profile even with legacy option");

    SDL_VirtualJoystickDesc legacy;
    SDL_INIT_INTERFACE(&legacy);
    legacy.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    legacy.name = "DJI RC-N3 (USB)";
    legacy.vendor_id = 0x2ca3;
    legacy.product_id = 0x1020;
    legacy.naxes = 6;
    legacy.nbuttons = 4;
    auto oldId = SDL_AttachVirtualJoystick(&legacy);
    check(oldId, "legacy device");
    const auto oldGuid = guid(oldId);
    SDL_DetachVirtualJoystick(oldId);

    std::set<std::string> ids;
    for (auto name : {"auto", "n1", "n2", "n3"}) {
        SDL_SetEnvironmentVariable(env, "IKAROS_RC_NX", name, true);
        check(Bridge::requested() && model() == parseModel(name), "profile selection");
        for (auto keys : {Keys::Full, Keys::None}) {
            if (keys == Keys::None && model() == Model::N1)
                continue;
            const auto report = exchange(model(), keys);
            if (!report.generation)
                continue;
            VirtualRadio radio;
            check(radio.present(report, report.axes), "virtual device");
            auto id = radio.device();
            auto *stick = SDL_GetJoystickFromID(id);
            check(ours(stick) && ids.insert(guid(id)).second, "distinct SDL identity");
            if (model() == Model::N3)
                check(guid(id) == oldGuid, "retain N3 calibration");
            check(SDL_GetJoystickAxis(stick, 0) == 32767 && SDL_GetJoystickAxis(stick, 2) == -32767 &&
                      SDL_GetJoystickAxis(stick, 4) == 32767,
                  "stick and dial order");
            check(!radio.present(report, report.axes + stale), "watchdog");
        }
    }
    check(ids.size() == 5, "profile count");
    exchange(Model::N2, Keys::Corrupt);
    exchange(Model::N2, Keys::Lost);
    std::cout << "RC-N • five virtual profiles, DUML, button loss, N3 GUID " << oldGuid << " OK\n";
}

int main() try {
    identities();
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    check(SDL_Init(SDL_INIT_JOYSTICK), "SDL");
    profiles();
    SDL_Quit();
} catch (const std::exception &e) {
    std::cerr << e.what() << " • " << SDL_GetError() << '\n';
    SDL_Quit();
    return 1;
}
