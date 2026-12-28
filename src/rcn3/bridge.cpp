#include "serial.hpp"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <mutex>
#include <poll.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <termios.h>
#include <sstream>
#include <iomanip>
#include <thread>
#include <unistd.h>

namespace ik::rcn3 {
namespace fs = std::filesystem;
static std::string field(const fs::path &path) {
    std::ifstream in(path);
    std::string value;
    std::getline(in, value);
    return value;
}

// FPV transmitters can share C5 and the VID:PID. Wait for all interfaces to
// appear before accepting an ACM port, even when the HID sibling appears last.
static bool serialRadio(const fs::path &usb) {
    if (field(usb / "idVendor") != "2ca3" || field(usb / "idProduct") != "1020" ||
        field(usb / "product") != "C5")
        return false;
    unsigned expected = 0, found = 0;
    if (!(std::ifstream(usb / "bNumInterfaces") >> expected) || !expected)
        return false;
    std::error_code ec;
    for (fs::directory_iterator it(usb, ec), end; !ec && it != end; it.increment(ec)) {
        if (!fs::is_directory(it->symlink_status(ec)))
            continue;
        const auto type = field(it->path() / "bInterfaceClass");
        if (type == "03")
            return false;
        if (!type.empty())
            ++found;
    }
    return !ec && found == expected;
}

std::vector<Port> discover(const fs::path &root) {
    std::vector<Port> result;
    std::error_code ec;
    for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        const auto &tty = it->path();
        auto name = tty.filename().string();
        if (!name.starts_with("ttyACM") || name.size() <= 6 ||
            name.find_first_not_of("0123456789", 6) != std::string::npos)
            continue;
        std::error_code gone;
        auto interface = fs::canonical(tty / "device", gone);
        if (gone || field(interface / "bInterfaceClass") != "02")
            continue;
        const auto usb = interface.parent_path();
        if (!serialRadio(usb))
            continue;
        auto number = field(tty / "dev");
        if (!number.empty())
            result.push_back({fs::path("/dev") / name, usb, number});
    }
    std::sort(result.begin(), result.end(), [](auto &a, auto &b) { return a.device < b.device; });
    return result;
}

bool ambiguous(std::span<const Port> ports) {
    return std::any_of(ports.begin(), ports.end(), [&](const Port &p) { return p.usb != ports.front().usb; });
}

static void trace(const std::string &message) {
    if (std::getenv("IKAROS_RC_N3_DIAG"))
        std::cerr << "RC-N • " << message << std::endl;
}
class Serial {
    int fd = -1;
    termios saved{};
    bool changed = false;
    std::string name;

  public:
    Serial() = default;
    Serial(const Serial &) = delete;
    ~Serial() {
        if (fd < 0)
            return;
        if (changed) {
            // A silent CDC endpoint can hold pending transfers until Linux's
            // close timeout. Our own simulator polls need no delivery on exit.
            int pending = 0;
            ioctl(fd, TIOCOUTQ, &pending);
            trace(name + " • fin de lecture, file de sortie " + std::to_string(pending));
            tcflush(fd, TCOFLUSH);
            tcsetattr(fd, TCSANOW, &saved);
        }
        close(fd);
        trace(name + " • fermé");
    }
    int connect(const Port &p) {
        name = p.device.string();
        trace(name + " • ouverture");
        fd = open(p.device.c_str(), O_RDWR | O_NONBLOCK | O_NOCTTY | O_CLOEXEC | O_NOFOLLOW);
        if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB) < 0)
            return -1;
        struct stat st{};
        if (fstat(fd, &st) < 0 || !S_ISCHR(st.st_mode) ||
            std::to_string(major(st.st_rdev)) + ":" + std::to_string(minor(st.st_rdev)) != p.number) {
            errno = ENODEV;
            return -1;
        }
        // Recheck identity after open, in case the tty number was reused.
        auto current = discover();
        if (ambiguous(current)) {
            errno = EBUSY;
            return -1;
        }
        if (std::none_of(current.begin(), current.end(), [&](const Port &q) {
                return q.device == p.device && q.usb == p.usb && q.number == p.number;
            })) {
            errno = ENODEV;
            return -1;
        }
        trace(name + " • identité USB et accès confirmés");
        if (tcgetattr(fd, &saved) < 0)
            return -1;
        auto cfg = saved;
        cfmakeraw(&cfg);
        cfg.c_cflag &= ~(CRTSCTS | CSTOPB);
        cfg.c_cflag |= CLOCAL | CREAD;
        cfsetspeed(&cfg, B115200);
        if (tcsetattr(fd, TCSANOW, &cfg) < 0)
            return -1;
        trace(name + " • 115200 8N1");
        changed = true;
        return fd;
    }
};

std::string Stats::summary() const {
    std::ostringstream s;
    s << sent << " requêtes, " << received << " octets reçus, axes " << axes << ", boutons " << keys
      << ", séquences écartées " << unmatched << ", valeurs écartées " << invalid << ", erreurs CRC "
      << badCRC;
    if (!firstAxis.empty())
        s << " • en-tête 38 " << firstAxis;
    if (!firstButtons.empty())
        s << " • en-tête 58 " << firstButtons;
    return s.str();
}
static std::string metadata(Bytes b) {
    if (!b[0])
        return {};
    std::ostringstream s;
    for (auto byte : b)
        s << std::hex << std::setfill('0') << std::setw(2) << unsigned(byte);
    return s.str();
}
// One outstanding poll. Only a reply to this request can refresh the watchdog.
// Keep simulator mode explicit and never forward arbitrary payloads to the remote.
void session(int fd, uint64_t generation, std::stop_token stop,
             const std::function<void(const Report &)> &publish, Stats &stats, Model selected) {
    Parser parser;
    Report current{};
    current.generation = generation;
    uint16_t sequence = 0x34eb;
    auto send = [&](Query command) {
        Request req(command, sequence++);
        auto bytes = req.bytes();
        if (write(fd, bytes.data(), bytes.size()) != ssize_t(bytes.size()))
            return false;
        ++stats.sent;
        return true;
    };
    auto started = Clock::now();
    // A cold C5 can stay silent until the simulator request. Never send
    // this command outside an explicitly enabled, verified USB serial session.
    if (stop.stop_requested() || !send(Query::Simulator))
        return;
    auto nextKeys = started + 25ms;
    bool lastKeys = false, published = false;
    Clock::time_point firstAxes{};
    while (!stop.stop_requested()) {
        const auto now = Clock::now();
        if (!current.live(now) && (published || now - started > 1200ms))
            return;
        const auto command = !current.axesOnly && !lastKeys && now >= nextKeys ? Query::Keys : Query::Axes;
        lastKeys = command == Query::Keys;
        if (command == Query::Keys)
            nextKeys = now + 25ms;
        const uint16_t expected = sequence;
        if (!send(command))
            return;
        bool answered = false;
        while (!answered && !stop.stop_requested() && Clock::now() - now < 35ms) {
            pollfd port{fd, POLLIN, 0};
            int ready = poll(&port, 1, 6);
            if (ready < 0 && errno == EINTR)
                continue;
            if (ready < 0 || (port.revents & (POLLERR | POLLNVAL | POLLHUP)))
                return;
            if (!ready)
                continue;
            uint8_t bytes[256];
            ssize_t n = read(fd, bytes, sizeof bytes);
            if (n < 0 && (errno == EAGAIN || errno == EINTR))
                continue;
            if (n <= 0)
                return;
            stats.received += unsigned(n);
            parser.feed({bytes, size_t(n)}, [&](Bytes b) {
                if (answered || b[10] != uint8_t(command) || le(b, 6) != expected) {
                    ++stats.unmatched;
                    return;
                }
                if (!current.input.decode(b)) {
                    ++stats.invalid;
                    return;
                }
                if (command == Query::Axes)
                    ++stats.axes;
                else
                    ++stats.keys;
                answered = true;
                if (command == Query::Axes) {
                    current.axes = Clock::now();
                    if (++current.samples == 1)
                        firstAxes = current.axes;
                } else
                    current.keys = Clock::now();
            });
            stats.badCRC = parser.badCRC;
            if (stats.firstAxis.empty() && parser.firstAxis[0])
                stats.firstAxis = metadata(parser.firstAxis);
            if (stats.firstButtons.empty() && parser.firstButtons[0])
                stats.firstButtons = metadata(parser.firstButtons);
        }
        if (!answered)
            continue;
        // Only a manually selected N2 may start with five axes. Never mask
        // corrupted key replies, downgrade a live session or fabricate keys.
        if (selected == Model::N2 && !published && !parser.firstButtons[0] && current.samples >= 10 &&
            current.axes - firstAxes >= 500ms)
            current.axesOnly = true;
        if (current.live(Clock::now())) {
            publish(current);
            published = true;
        }
        std::this_thread::sleep_until(now + 3ms);
    }
}

struct Bridge::Reader {
    mutable std::mutex guard;
    Report last;
    std::string message;
    State phase = State::Searching;
    const Model selected = model();
    std::jthread worker;
    void status(State next, std::string text) {
        std::lock_guard lock(guard);
        phase = next;
        if (text != message) {
            message = std::move(text);
            std::cerr << "IKAROS • RC-N • " << message << '\n';
        }
    }
    void run(std::stop_token stop) {
        uint64_t generation = 0;
        while (!stop.stop_requested()) {
            auto ports = discover();
            if (ambiguous(ports))
                status(State::Ambiguous, "Plusieurs radios DJI présentes, garde une seule RC-N.");
            else if (ports.empty())
                status(State::Absent, "Aucune RC-N C5 détectée sur USB CDC.");
            else {
                std::string error;
                State failure = State::NoReply;
                // Defer close of the silent sibling until BOTH ports have
                // been examined. Closing the first ACM can block for 30 s.
                std::vector<std::unique_ptr<Serial>> probes;
                for (auto &port : ports) {
                    if (stop.stop_requested())
                        return;
                    auto &serial = probes.emplace_back(std::make_unique<Serial>());
                    int fd = serial->connect(port);
                    if (fd < 0) {
                        const int code = errno;
                        trace(port.device.string() + " • " + std::strerror(code));
                        error +=
                            (error.empty() ? "" : " | ") + port.device.string() + " • " + std::strerror(code);
                        if (code == EWOULDBLOCK || code == EBUSY) {
                            failure = State::Busy;
                            break;
                        }
                        if (code == EACCES || code == EPERM)
                            failure = State::Permission;
                        continue;
                    }
                    bool seen = false;
                    Stats stats;
                    session(
                        fd, ++generation, stop,
                        [&](const Report &r) {
                            {
                                std::lock_guard lock(guard);
                                last = r;
                            }
                            if (!seen)
                                status(State::Live, "Lecture active sur " + port.device.string() +
                                                        (r.axesOnly ? " • 5 axes seuls" : ""));
                            seen = true;
                        },
                        stats, selected);
                    trace(port.device.string() + " • " + stats.summary());
                    if (!seen)
                        error +=
                            (error.empty() ? "" : " | ") + port.device.string() + " • " + stats.summary();
                    if (seen) {
                        std::lock_guard lock(guard);
                        last = {};
                        failure = State::Lost;
                        error = "Flux interrompu, attente de reconnexion.";
                        break;
                    }
                }
                if (!stop.stop_requested())
                    status(failure, error.empty() ? "Aucune réponse DUML valide." : error);
            }
            for (int i = 0; i < 30 && !stop.stop_requested(); i++)
                std::this_thread::sleep_for(25ms);
        }
    }
    Reader() : worker([this](std::stop_token stop) { run(stop); }) {}
};

void VirtualRadio::detach() {
    if (!id)
        return;
    SDL_CloseJoystick(js);
    SDL_DetachVirtualJoystick(id);
    js = nullptr;
    id = 0;
}
bool VirtualRadio::present(const Report &r, Clock::time_point now) {
    if (!r.live(now) || (id && generation != r.generation)) {
        detach();
        return false;
    }
    if (!id) {
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
        desc.name = modelLabel(model(), r.axesOnly);
        desc.vendor_id = 0x2ca3;
        desc.product_id = 0x1020;
        desc.naxes = r.axesOnly ? 5 : 6;
        desc.nbuttons = r.axesOnly ? 0 : 4;
        id = SDL_AttachVirtualJoystick(&desc);
        if (!id)
            return false;
        js = SDL_OpenJoystick(id);
        if (!js) {
            SDL_DetachVirtualJoystick(id);
            id = 0;
            return false;
        }
        generation = r.generation;
    }
    for (size_t i = 0; i < (r.axesOnly ? 5 : r.input.axes.size()); i++)
        if (!SDL_SetJoystickVirtualAxis(js, int(i), r.input.axes[i])) {
            detach();
            return false;
        }
    for (size_t i = 0; !r.axesOnly && i < r.input.buttons.size(); i++)
        if (!SDL_SetJoystickVirtualButton(js, int(i), r.input.buttons[i])) {
            detach();
            return false;
        }
    SDL_UpdateJoysticks();
    return true;
}
Model model() {
    const char *selected = SDL_getenv("IKAROS_RC_NX");
    return selected ? parseModel(selected).value_or(Model::Auto) : Model::N3;
}
Bridge::Bridge(bool enable) : enabled(enable) {}
Bridge::~Bridge() {
    stop();
}
void Bridge::stop() {
    reader.reset();
    radio.detach();
}
Report Bridge::report() const {
    if (!reader)
        return {};
    std::lock_guard lock(reader->guard);
    return reader->last;
}
std::string Bridge::status() const {
    if (!reader)
        return {};
    std::lock_guard lock(reader->guard);
    return reader->message;
}
State Bridge::state() const {
    if (!enabled)
        return State::Disabled;
    if (!reader)
        return State::Searching;
    std::lock_guard lock(reader->guard);
    if (reader->phase == State::Live && !reader->last.live(Clock::now()))
        return State::Lost;
    return reader->phase;
}
bool Bridge::tick() {
    if (!enabled || !SDL_WasInit(SDL_INIT_JOYSTICK))
        return false;
    if (!reader)
        reader = std::make_unique<Reader>();
    const auto sample = report();
    return radio.present(sample, Clock::now());
}
} // namespace ik::rcn3
