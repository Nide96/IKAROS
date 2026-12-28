#pragma once
#include "i18n.hpp"
#include "rcn3/bridge.hpp"
#include "rcn3/fpv.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>

namespace ik::rc {
using Values = std::array<double, 4>;
// Physical LX, LY, RX, RY -> the simulator's historic yaw, throttle, roll, pitch.
// Keep SDL signs here (right/down positive). Radio applies the flight signs once.
inline int slot(int layout, int physicalAxis) {
    constexpr int mapping[][4] = {{0, 3, 2, 1}, {0, 1, 2, 3}, {2, 3, 0, 1}, {2, 1, 0, 3}};
    return mapping[layout >= 1 && layout <= 4 ? layout - 1 : 1][physicalAxis];
}
inline Values physical(int layout, const Values &canonical) {
    Values result{};
    for (int i = 0; i < 4; ++i)
        result[i] = canonical[slot(layout, i)];
    return result;
}

enum class Link { Unknown, Usb, UsbReceiver, Bluetooth, Wired, Wireless, Virtual };
// SDL3 stores the 16-bit hardware bus in the first two GUID bytes, little endian.
// The PC may see only the USB side of a receiver. Do not infer the air protocol.
inline Link linkType(SDL_GUID guid, SDL_JoystickConnectionState state, bool virtualDevice) {
    if (virtualDevice)
        return Link::Virtual;
    const unsigned bus = guid.data[0] | (guid.data[1] << 8);
    if (bus == 0x05 && state != SDL_JOYSTICK_CONNECTION_WIRED)
        return Link::Bluetooth;
    if (bus == 0x03)
        return state == SDL_JOYSTICK_CONNECTION_WIRELESS ? Link::UsbReceiver : Link::Usb;
    if (state == SDL_JOYSTICK_CONNECTION_WIRED)
        return Link::Wired;
    return state == SDL_JOYSTICK_CONNECTION_WIRELESS ? Link::Wireless : Link::Unknown;
}
inline Link connection(SDL_Joystick *js) {
    return linkType(SDL_GetJoystickGUID(js), SDL_GetJoystickConnectionState(js),
                    SDL_IsJoystickVirtual(SDL_GetJoystickID(js)));
}
inline const char *linkName(Link type) {
    switch (type) {
    case Link::Usb:
        return "USB";
    case Link::UsbReceiver:
        return tr("Sans fil · USB", "Wireless · USB");
    case Link::Bluetooth:
        return "Bluetooth";
    case Link::Wired:
        return tr("Filaire", "Wired");
    case Link::Wireless:
        return tr("Sans fil", "Wireless");
    case Link::Virtual:
        return tr("Virtuelle", "Virtual");
    default:
        return tr("Indéterminée", "Unknown");
    }
}
struct Device {
    SDL_JoystickID id{};
    std::string key, name;
    int axes{};
    bool ambiguous{};
    int buttons{};
    Link link{};
    bool gamepad{};
};
inline std::vector<SDL_JoystickID> ids() {
    std::vector<SDL_JoystickID> result;
    if (SDL_WasInit(SDL_INIT_JOYSTICK)) {
        int count = 0;
        if (auto *all = SDL_GetJoysticks(&count)) {
            result.assign(all, all + count);
            SDL_free(all);
        }
    }
    return result;
}
inline std::string identity(SDL_Joystick *js) {
    char guid[33]{};
    SDL_GUIDToString(SDL_GetJoystickGUID(js), guid, sizeof(guid));
    std::string key = guid;
    // Keep distinct units apart without persisting USB serials or transient SDL IDs.
    if (const char *serial = SDL_GetJoystickSerial(js); serial && *serial) {
        uint64_t hash = 14695981039346656037ull;
        while (*serial)
            hash = (hash ^ static_cast<unsigned char>(*serial++)) * 1099511628211ull;
        key += '-';
        for (int i = 60; i >= 0; i -= 4)
            key += "0123456789abcdef"[(hash >> i) & 15];
    }
    return key;
}
inline std::vector<Device> devices(const std::vector<SDL_JoystickID> &connected = ids()) {
    std::vector<Device> result;
    for (auto id : connected) {
        auto *js = SDL_OpenJoystick(id);
        if (!js)
            continue;
        int n = SDL_GetNumJoystickAxes(js);
        if (n >= 4) {
            const char *name = SDL_GetJoystickName(js);
            Device device{id, identity(js), name && *name ? name : "Joystick", n};
            const auto model = rcn3::fpv::identify(js);
            if (model == rcn3::fpv::Model::Generic)
                device.name = std::string(rcn3::fpv::name(model)) + " / " + device.name;
            else if (model != rcn3::fpv::Model::Unknown)
                device.name = rcn3::fpv::name(model);
            device.buttons = std::max(0, SDL_GetNumJoystickButtons(js));
            device.link = connection(js);
            device.gamepad = SDL_IsGamepad(id);
            for (auto &other : result)
                if (other.key == device.key)
                    other.ambiguous = device.ambiguous = true;
            result.push_back(device);
        }
        SDL_CloseJoystick(js);
    }
    return result;
}

struct Axis {
    int channel = -1, center = 0, minus = -32768, plus = 32767;
    bool valid(int count) const {
        return channel >= 0 && channel < count && std::min(minus, plus) >= -32768 &&
               std::max(minus, plus) <= 32767 && center >= std::min(minus, plus) + 512 &&
               center <= std::max(minus, plus) - 512;
    }
    double normalize(int value) const {
        const int offset = value - center;
        if ((offset > 0) == (plus > center))
            return std::min(1., double(offset) / (plus - center));
        return -std::min(1., double(offset) / (minus - center));
    }
};
enum class Action { Arm, Mode, Reset, None };
enum class Source { None, Button, AxisHigh, AxisLow };
struct Binding {
    static constexpr int activation = 16000, release = 9000;
    Source source = Source::None;
    int channel = -1;
    bool axis() const { return source == Source::AxisHigh || source == Source::AxisLow; }
    bool assigned() const { return source != Source::None; }
    bool conflicts(Binding b) const {
        return assigned() && b.assigned() && channel == b.channel && axis() == b.axis();
    }
    bool pressed(SDL_Joystick *js, bool held = false) const {
        if (source == Source::Button)
            return SDL_GetJoystickButton(js, channel);
        if (!axis())
            return false;
        // Separate thresholds avoid retriggering on noisy auxiliary channels.
        const int value = SDL_GetJoystickAxis(js, channel);
        return (source == Source::AxisHigh ? value : -value) >= (held ? release : activation);
    }
};
using Switches = std::array<Binding, 3>;
struct Profile {
    int layout = 2;
    bool lowThrottle = false;
    double dead = .05;
    std::array<Axis, 4> axis{};
    Switches switches{};
    bool stick(int channel) const {
        return std::any_of(axis.begin(), axis.end(), [&](auto &a) { return a.channel == channel; });
    }
    bool reserved(const SDL_GamepadBinding &b) const {
        if (b.input_type == SDL_GAMEPAD_BINDTYPE_AXIS)
            return stick(b.input.axis.axis) || std::any_of(switches.begin(), switches.end(), [&](auto s) {
                       return s.axis() && s.channel == b.input.axis.axis;
                   });
        return b.input_type == SDL_GAMEPAD_BINDTYPE_BUTTON &&
               std::any_of(switches.begin(), switches.end(),
                           [&](auto s) { return s.source == Source::Button && s.channel == b.input.button; });
    }
    bool validSwitches(const Device &d) const {
        for (size_t i = 0; i < switches.size(); ++i) {
            const auto &s = switches[i];
            if (!s.assigned()) {
                if (s.channel != -1)
                    return false;
                continue;
            }
            if (s.channel < 0 || (s.axis() ? s.channel >= d.axes || stick(s.channel)
                                           : s.source != Source::Button || s.channel >= d.buttons))
                return false;
            for (size_t j = 0; j < i; ++j)
                if (s.conflicts(switches[j]))
                    return false;
        }
        return true;
    }
    bool valid(int count) const {
        if (layout < 1 || layout > 4 || !(dead >= .01 && dead <= .30))
            return false;
        for (int i = 0; i < 4; ++i) {
            if (!axis[i].valid(count))
                return false;
            for (int j = 0; j < i; ++j)
                if (axis[i].channel == axis[j].channel)
                    return false;
        }
        return true;
    }
};
inline bool reservesButton(SDL_Gamepad *pad, SDL_GamepadButton button, const Profile &p) {
    int count = 0;
    auto bindings = SDL_GetGamepadBindings(pad, &count);
    bool reserved = false;
    for (int i = 0; i < count; ++i) {
        const auto &b = *bindings[i];
        if (b.output_type == SDL_GAMEPAD_BINDTYPE_BUTTON && b.output.button == button && p.reserved(b)) {
            reserved = true;
            break;
        }
    }
    SDL_free(bindings);
    return reserved;
}
inline bool sample(SDL_Joystick *js, const Profile &p, Values &raw) {
    raw = {};
    if (!js || !SDL_JoystickConnected(js) || !p.valid(SDL_GetNumJoystickAxes(js)))
        return false;
    Values next{};
    for (int i = 0; i < 4; ++i) {
        const auto &a = p.axis[i];
        Sint16 initial;
        if (!SDL_GetJoystickAxisInitialState(js, a.channel, &initial))
            return false;
        next[slot(p.layout, i)] = a.normalize(SDL_GetJoystickAxis(js, a.channel));
    }
    raw = next;
    return true;
}
inline bool ready(const Profile &p, const Values &raw) {
    for (int i = 0; i < 4; ++i) {
        if (!std::isfinite(raw[i]))
            return false;
        if (i == 1 && p.lowThrottle) {
            if (raw[i] < .90)
                return false;
        } else if (std::abs(raw[i]) > std::clamp(p.dead, .05, .12))
            return false;
    }
    return true;
}

inline bool validKey(const std::string &key) {
    constexpr auto digits = "0123456789abcdef";
    if (key.size() == 32)
        return key.find_first_not_of(digits) == std::string::npos;
    return key.size() == 49 && key[32] == '-' && key.find_first_not_of(digits) == 32 &&
           key.find_first_not_of(digits, 33) == std::string::npos;
}
inline std::string profilePath(const std::string &key) {
    return validKey(key) ? "local/rc-" + key + ".cfg" : "";
}
inline constexpr auto selector = "local/rc-selected.cfg";
inline std::string selected(const char *fallback = "") {
    std::ifstream in(selector);
    if (!in) {
        std::error_code ec;
        return std::filesystem::exists(selector, ec) || ec ? "invalid" : fallback;
    }
    std::string key, extra;
    if (!(in >> key) || in >> extra)
        return "invalid";
    return key == "auto" ? "" : validKey(key) ? key : "invalid";
}
inline bool load(const Device &d, Profile &profile) {
    if (d.ambiguous || !validKey(d.key))
        return false;
    std::ifstream in(profilePath(d.key));
    Profile p;
    std::string version, extra;
    int count, percent;
    if (!(in >> version >> count >> p.layout >> p.lowThrottle >> percent) ||
        (version != "IKAROS-RC-1" && version != "IKAROS-RC-2") || count != d.axes)
        return false;
    p.dead = percent / 100.;
    for (auto &a : p.axis)
        if (!(in >> a.channel >> a.center >> a.minus >> a.plus))
            return false;
    if (version == "IKAROS-RC-2")
        for (auto &s : p.switches) {
            int kind;
            if (!(in >> kind >> s.channel) || kind < 0 || kind > int(Source::AxisLow))
                return false;
            s.source = Source(kind);
        }
    if (in >> extra || !p.valid(count) || !p.validSwitches(d))
        return false;
    profile = p;
    return true;
}
// Only a fresh installation with an explicitly enabled RC-N may use the
// bridge by default. A saved "auto" still means ordinary SDL gamepads.
inline constexpr auto pendingRCN = "pending-rc-n";
inline std::string flightChoice() {
    return selected(rcn3::Bridge::requested() ? pendingRCN : "");
}
inline std::string resolve(const std::string &key, const std::vector<Device> &devices) {
    if (key != pendingRCN)
        return key;
    const Device *match = nullptr;
    for (const auto &d : devices) {
        if (!rcn3::ours(SDL_GetJoystickFromID(d.id)))
            continue;
        if (match || d.ambiguous)
            return pendingRCN;
        match = &d;
    }
    return match ? match->key : pendingRCN;
}
inline bool flightProfile(const Device &d, Profile &profile) {
    if (load(d, profile))
        return true;
    if (d.ambiguous || !validKey(d.key) || !rcn3::ours(SDL_GetJoystickFromID(d.id)) ||
        flightChoice() != pendingRCN)
        return false;
    std::error_code ec;
    if (std::filesystem::exists(profilePath(d.key), ec) || ec)
        return false; // Never silently replace a broken calibration or arming switch.
    // The bridge already normalizes LX, LY, RX, RY with SDL signs. Use
    // spring-centred Mode 2 in memory, without writing any pilot preferences.
    Profile defaults;
    for (int i = 0; i < 4; ++i)
        defaults.axis[i].channel = i;
    profile = defaults;
    return true;
}
inline bool writeConfig(const std::string &path, const std::string &data) {
    std::error_code ec;
    std::filesystem::create_directories("local", ec);
    if (ec)
        return false;
    const auto temp = path + ".tmp." + std::to_string(getpid());
    std::ofstream out(temp, std::ios::trunc);
    out << data;
    out.close();
    if (out)
        std::filesystem::rename(temp, path, ec);
    if (out && !ec)
        return true;
    std::filesystem::remove(temp, ec);
    return false;
}
inline bool selectDevice(const std::string &key) {
    return (key.empty() || validKey(key)) && writeConfig(selector, key.empty() ? "auto\n" : key + '\n');
}
inline bool save(const Device &d, const Profile &p) {
    if (d.ambiguous || !validKey(d.key) || !p.valid(d.axes) || !p.validSwitches(d))
        return false;
    std::ostringstream data;
    data << "IKAROS-RC-2 " << d.axes << ' ' << p.layout << ' ' << p.lowThrottle << ' '
         << std::lround(100 * p.dead) << '\n';
    for (auto &a : p.axis)
        data << a.channel << ' ' << a.center << ' ' << a.minus << ' ' << a.plus << '\n';
    for (auto &s : p.switches)
        data << int(s.source) << ' ' << s.channel << '\n';
    return writeConfig(profilePath(d.key), data.str());
}
} // namespace ik::rc
