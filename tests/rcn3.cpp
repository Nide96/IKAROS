// CPU only. Exercise a serial pair, SDL, real menu calibration and both flight loops.
#include "gpu/pilot.hpp"
#include "launch_gl.hpp"
#include "screens.hpp"
#include "menu/radio_setup.hpp"
#include "rcn3/serial.hpp"
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <thread>
#include <atomic>

using namespace ik;
using namespace ik::rcn3;
namespace fs = std::filesystem;
static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Workspace {
    fs::path old = fs::current_path();
    fs::path dir = fs::temp_directory_path() / ("ikaros-rcn3-" + std::to_string(getpid()));
    Workspace() {
        check(fs::create_directory(dir), "temp");
        fs::current_path(dir);
        fs::create_directory("local");
    }
    ~Workspace() {
        std::error_code ec;
        fs::current_path(old, ec);
        fs::remove_all(dir, ec);
    }
};
using Packet = std::vector<uint8_t>;
void finishPacket(Packet &b) {
    b[3] = header(b);
    auto c = crc(Bytes(b).first(b.size() - 2));
    b[b.size() - 2] = uint8_t(c);
    b.back() = uint8_t(c >> 8);
}
Packet reply(Query q, uint16_t seq, std::array<uint16_t, 5> axes = {1024, 1024, 1024, 1024, 1024}) {
    Packet b{
        0x55,      uint8_t(q == Query::Axes ? 38 : 58), 4, 0, 6, 10, uint8_t(seq), uint8_t(seq >> 8), 0x80, 6,
        uint8_t(q)};
    b.resize(b[1]);
    if (q == Query::Axes) {
        for (int i = 0; i < 5; i++) {
            b[13 + 3 * i] = uint8_t(axes[i]);
            b[14 + 3 * i] = uint8_t(axes[i] >> 8);
        }
    } else {
        b[28] = 0x20;
        b[29] = 0x81;
    }
    if (q == Query::Axes)
        b[4] = 0x0e;
    finishPacket(b);
    return b;
}
void protocol() {
    auto hex = [](const Request &request) {
        std::string s;
        const char *digits = "0123456789abcdef";
        for (auto byte : request.bytes()) {
            s += digits[byte >> 4];
            s += digits[byte & 15];
        }
        return s;
    };
    check(hex({Query::Axes, 0x34eb}) == "550d04330a06eb344006017424" &&
              hex({Query::Simulator, 0x34eb}) == "550e04660a06eb3440062401d9ec" &&
              hex({Query::Keys, 0x34eb}) == "550d04330a06eb344006274060",
          "DUML requests");
    Parser parser;
    int hits = 0;
    Input input;
    auto receive = [&](Bytes b) {
        check(input.decode(b), "valid frame");
        ++hits;
    };
    auto axes = reply(Query::Axes, 0x55, {364, 1684, 364, 1684, 1024});
    auto keys = reply(Query::Keys, 0);
    for (auto offset : {0, 1, 2, 3, 4, 8, 10, 16, 36, 37}) {
        auto bad = axes;
        bad[offset] ^= 0x40;
        parser.feed(bad, receive);
    }
    auto wrong = keys;
    wrong[4] = 0x0e;
    finishPacket(wrong);
    parser.feed(wrong, receive);
    auto observed = reply(Query::Axes, 0x34ec);
    constexpr std::array<uint8_t, 11> real = {0x55, 0x26, 4, 0xd1, 0x0e, 0x0a, 0xec, 0x34, 0x80, 6, 1};
    check(std::equal(real.begin(), real.end(), observed.begin()), "C5 axis header on ttyACM0");
    auto bad = axes;
    bad[5] = 12;
    finishPacket(bad);
    parser.feed(bad, receive);
    check(!hits, "damaged/unrelated packets accepted");
    Packet mixed{0x46, 0x55, 0x55};
    mixed.insert(mixed.end(), keys.begin(), keys.begin() + 13);
    mixed.insert(mixed.end(), axes.begin(), axes.end());
    mixed.insert(mixed.end(), keys.begin(), keys.end());
    for (auto &byte : mixed)
        parser.feed({&byte, 1}, receive);
    check(hits == 2 && input.axes == std::array<int16_t, 6>{32767, 32767, -32767, -32767, 0, 32767} &&
              input.buttons[2],
          "fragmented packets and axis order");
    for (int pos : {0, 16, 32})
        for (int code : {1, 0x80, 0x81, 2, 4, 0x60}) {
            keys[28] = pos;
            keys[29] = code;
            finishPacket(keys);
            parser.feed(keys, receive);
            check(input.buttons[code == 0x60 ? 0
                                : code == 2  ? 3
                                : code == 4  ? 1
                                             : 2] &&
                      std::count(input.buttons.begin(), input.buttons.end(), true) == 1,
                  "switch and button independence");
        }
    auto last = input.axes;
    check(!input.decode(reply(Query::Axes, 22, {1024, 0, 364, 1684, 1024})) && input.axes == last,
          "invalid value");
    std::cout << "DUML • checksums, fragmentation, resynchronisation, five axes and buttons OK\n";
}
void discovery() {
    fs::create_directories("usb/if");
    fs::create_directories("tty/ttyACM13");
    fs::create_directory_symlink(fs::absolute("usb/if"), "tty/ttyACM13/device");
    std::ofstream("tty/ttyACM13/dev") << "166:13\n";
    std::ofstream("usb/if/bInterfaceClass") << "02\n";
    std::ofstream("usb/bNumInterfaces") << "1\n";
    std::ofstream("usb/idVendor") << "2ca3\n";
    std::ofstream("usb/idProduct") << "1020\n";
    std::ofstream("usb/product") << "not a remote\n";
    check(discover("tty").empty(), "other USB product");
    std::ofstream("usb/product") << "C5\n";
    auto ports = discover("tty");
    check(ports.size() == 1 && ports[0].device == "/dev/ttyACM13", "USB enumeration");
    std::ofstream("usb/idVendor") << "ffff\n";
    check(discover("tty").empty(), "other USB vendor");
}
void serial() {
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    check(master >= 0 && !grantpt(master) && !unlockpt(master), "PTY");
    int slave = open(ptsname(master), O_RDWR | O_NOCTTY | O_NONBLOCK);
    termios cfg{};
    check(slave >= 0 && !tcgetattr(slave, &cfg), "termios");
    cfmakeraw(&cfg);
    check(!tcsetattr(slave, TCSANOW, &cfg), "raw");
    Stats stats;
    std::atomic<int> reports{};
    std::jthread worker([&](std::stop_token stop) {
        session(
            slave, 5, stop,
            [&](const Report &r) {
                if (r.generation == 5 && r.input.axes[4] == 32767 && r.input.buttons[2])
                    ++reports;
            },
            stats);
    });
    Packet queue;
    int enabled = 0;
    auto end = Clock::now() + 2s;
    while (reports < 5 && Clock::now() < end) {
        pollfd p{master, POLLIN, 0};
        if (poll(&p, 1, 20) < 1)
            continue;
        uint8_t bytes[64];
        auto n = read(master, bytes, sizeof bytes);
        if (n <= 0)
            continue;
        queue.insert(queue.end(), bytes, bytes + n);
        while (queue.size() >= 2 && queue.size() >= queue[1]) {
            auto size = queue[1];
            check(size == 13 || size == 14, "request length");
            auto q = Query(queue[10]);
            check(enabled || q == Query::Simulator, "initialization before polling");
            auto seq = le(queue, 6);
            check(q == Query::Axes || q == Query::Keys || q == Query::Simulator, "unexpected command");
            if (q == Query::Simulator) {
                check(queue[11] == 1, "simulator enable");
                ++enabled;
            } else {
                auto b = reply(q, seq, {1024, 1024, 1024, 1024, 1684});
                check(write(master, b.data(), 3) == 3, "write header");
                check(write(master, b.data() + 3, b.size() - 3) == ssize_t(b.size() - 3), "write body");
            }
            queue.erase(queue.begin(), queue.begin() + size);
        }
    }
    worker.request_stop();
    worker.join();
    close(slave);
    close(master);
    check(enabled == 1 && reports >= 5 && stats.axes && stats.keys && stats.received && !stats.invalid,
          "serial roundtrip");
    std::cout << "Linux • USB filters and PTY round trip OK\n";
}
// New installation. The flight loop can start before the first serial reply.
void firstFlight(const char *modelName, bool reduced = false) {
    check(SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "IKAROS_RC_NX", modelName, true), "model");
    check(!fs::exists(rc::selector), "unexpected saved device");
    menu::RadioSetup panel;
    panel.tick();
    Session gl;
    gl.radio.scan();
    gpu::Pilot vk(false, 0, false, false, false, true);
    LaunchSettings settings;
    settings.map = 2;
    settings.site = 0;
    settings.mode = GPS;
    settings.wind = 0;
    vk.configure(settings);
    settings.renderer = settings.engine = LaunchSettings::gl;
    launchOpenGL(gl, settings);
    VirtualRadio wire;
    Report r;
    r.generation = 1;
    r.axesOnly = reduced;
    auto push = [&](uint16_t throttle) {
        check(r.input.decode(reply(Query::Axes, 1, {1024, 1024, throttle, 1024, 1024})), "throttle");
        r.axes = r.keys = Clock::now();
        check(wire.present(r, r.axes), "new radio");
    };
    auto step = [&] {
        vk.advance(.03);
        gl.tick(.03, true);
    };
    push(1684);
    gl.radio.scan();
    vk.radio.scan();
    step();
    check(gl.radio.mapped() && vk.radio.mapped(), "fresh RC-N ignored in flight");
    check(gl.radio.needCentre && vk.radio.needCentre && !gl.f.started && !vk.f.started, "unsafe start");
    panel.tick();
    check(panel.available() && panel.active && panel.automaticRCN && panel.mapped && panel.liveInput() &&
              panel.layout == 2 && !panel.lowThrottle && panel.raw[1] < -.95,
          "default controls in launcher");
    const auto key = panel.list[panel.index].key;
    panel.leave();
    push(1024);
    step();
    check(!gl.radio.needCentre && !vk.radio.needCentre, "initial centering");
    push(1684);
    for (int i = 0; i < 12; ++i)
        step();
    check(gl.f.started && vk.f.started && gl.f.flying > 0 && vk.f.flying > 0, "GPS takeoff without setup");
    wire.detach();
    step();
    check(gl.page == Page::Pause && vk.paused && gl.radio.missing() && vk.radio.missing(), "link loss");
    check(!fs::exists(rc::selector) && !fs::exists(rc::profilePath(key)), "unexpected profile write");
    ++r.generation;
    push(1684);
    gl.radio.scan();
    vk.radio.scan();
    step();
    check(gl.radio.needCentre && vk.radio.needCentre && gl.page == Page::Pause && vk.paused, "hotplug");
    gl.radio.close();
    check(rc::selectDevice(""), "override with gamepads");
    Radio gamepads;
    gamepads.scan();
    check(!gamepads.mapped() && !gamepads.missing(), "explicit gamepad preference lost");
    gamepads.close();
    fs::remove(rc::selector);
    check(rc::writeConfig(rc::profilePath(key), "truncated"), "write bad calibration");
    Radio broken;
    broken.scan();
    check(broken.missing() && !broken.mapped(), "damaged calibration silently bypassed");
    fs::remove(rc::profilePath(key));
    check(SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), "IKAROS_RC_NX"), "disable RC-N");
    panel.tick();
    check(panel.index == -1 && !panel.missing && !panel.automaticRCN, "disabled serial selected");
    std::cout << modelLabel(model(), reduced) << " • GPS from new install, both flight loops OK\n";
}
void flight(const char *profile, bool reduced = false) {
    check(SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "IKAROS_RC_NX", profile, true), "profile");
    // Reopen with no saved device and exercise the manual calibration path.
    fs::remove(rc::selector);
    VirtualRadio wire;
    menu::RadioSetup panel;
    Report r;
    r.generation = 1;
    r.axesOnly = reduced;
    auto push = [&](std::array<uint16_t, 5> raw) {
        check(r.input.decode(reply(Query::Axes, 1, raw)), "channel update");
        r.axes = Clock::now();
        if (!reduced)
            r.keys = r.axes;
        check(wire.present(r, r.axes), "virtual input");
    };
    constexpr std::array<uint16_t, 5> neutral{1024, 1024, 1024, 1024, 1024};
    push(neutral);
    panel.tick();
    auto id = wire.device();
    check(!SDL_IsGamepad(id), "must use radio path");
    for (size_t i = 0; i < panel.list.size() && (panel.index < 0 || panel.list[panel.index].id != id); i++)
        panel.cycle(1);
    check(panel.available() && panel.connection() == "USB / DUML", "menu selection");
    panel.advance();
    panel.advance();
    for (int channel : {3, 2, 0, 1})
        for (int value : {1684, 364}) {
            auto raw = neutral;
            raw[channel] = value;
            push(raw);
            panel.tick();
            panel.advance();
        }
    push(neutral);
    panel.tick();
    check(panel.mapped && panel.liveInput(), "calibration");
    if (reduced) {
        const auto &device = panel.list[panel.index];
        check(device.axes == 5 && device.buttons == 0, "no synthetic switch or buttons");
    } else {
        panel.listen(2);
        r.input.buttons[3] = true;
        push(neutral);
        panel.tick();
        check(panel.bound(2), "Fn binding");
        r.input.buttons[3] = false;
        push(neutral);
        panel.tick();
    }
    panel.save();
    check(panel.active && rc::selected() == panel.list[panel.index].key, "save");
    panel.leave();
    wire.detach();
    r.generation++;
    auto raised = neutral;
    raised[2] = 1684;
    push(raised);
    check(wire.device() != id, "reopen SDL");
    Session gl;
    gl.radio.scan();
    gpu::Pilot vk(false, 0, false, false, false, true);
    LaunchSettings settings;
    settings.map = 2;
    settings.mode = GPS;
    settings.wind = 0;
    vk.configure(settings);
    settings.renderer = settings.engine = LaunchSettings::gl;
    launchOpenGL(gl, settings);
    auto step = [&] {
        vk.advance(.03);
        gl.tick(.03, true);
    };
    step();
    check(gl.radio.mapped() && vk.radio.mapped() && gl.radio.needCentre && vk.radio.needCentre,
          "profile and start lock");
    push(neutral);
    step();
    check(!gl.radio.needCentre && !vk.radio.needCentre, "spring throttle");
    raised[4] = 1684;
    push(raised);
    for (int i = 0; i < 12; i++)
        step();
    check(gl.f.started && vk.f.started && gl.f.flying > 0 && vk.f.flying > 0, "takeoff");
    check(gl.radio.head.y > .01 && vk.radio.head.y > .01, "camera wheel");
    check(!wire.present(r, r.axes + stale), "stale input must detach");
    step();
    check(gl.page == Page::Pause && vk.paused && gl.radio.missing() && vk.radio.missing(),
          "pause after loss");
    ++r.generation;
    push(raised);
    gl.radio.scan();
    vk.radio.scan();
    step();
    check(gl.page == Page::Pause && vk.paused && gl.radio.needCentre && vk.radio.needCentre, "restart lock");
    push(neutral);
    step();
    check(!gl.radio.needCentre && !vk.radio.needCentre && gl.page == Page::Pause && vk.paused,
          "no automatic resume");
    gl.radio.close();
    std::cout << modelLabel(model(), reduced)
              << " • SDL, calibration, both flight loops, wheel, loss and reconnection OK\n";
}
int main() try {
    Workspace sandbox;
    protocol();
    discovery();
    serial();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    check(SDL_Init(SDL_INIT_GAMEPAD), "SDL");
    for (auto *profile : {"n3", "auto", "n1", "n2"})
        firstFlight(profile);
    firstFlight("n2", true);
    for (auto *profile : {"auto", "n1", "n2", "n3"})
        flight(profile);
    flight("n2", true);
    SDL_Quit();
} catch (const std::exception &e) {
    std::cerr << e.what() << " • " << SDL_GetError() << '\n';
    SDL_Quit();
    return 1;
}
