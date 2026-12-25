#pragma once
#include <cstdint>
#ifdef __linux__
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace ik::startup {
// Each event describes actual work in the game. Only the first submitted
// frame can complete the flight handoff.
enum class Stage : std::uint8_t { Launch, Device, Map, Pipelines, Textures, Terrain, Frame, Ready };

#ifdef __linux__
// The menu owns an anonymous, fixed-size memory file. One byte per milestone
// lets parallel jobs finish in any order, with no locks or disk writes.
inline constexpr char variable[] = "IKAROS_STARTUP_FD";
inline constexpr char signature[] = "IKAROS/launch/1";
inline constexpr int seals = F_SEAL_GROW | F_SEAL_SHRINK | F_SEAL_SEAL;
inline constexpr int count = int(Stage::Ready) + 1;

inline int channel() {
    struct Sender {
        int fd = -1;
        Sender() {
            const char *name = std::getenv(variable);
            if (!name || !*name)
                return;
            int number = -1;
            const auto *end = name + std::strlen(name);
            const auto parsed = std::from_chars(name, end, number);
            if (parsed.ec != std::errc{} || parsed.ptr != end || number < 0)
                return;
            char path[80];
            std::snprintf(path, sizeof path, "/proc/%d/fd/%d", getppid(), number);
            int handle = open(path, O_RDWR | O_CLOEXEC | O_NONBLOCK);
            if (handle < 0)
                return;
            char tag[sizeof signature];
            if (fcntl(handle, F_GET_SEALS) == seals && pread(handle, tag, sizeof tag, 0) == sizeof tag &&
                !std::memcmp(tag, signature, sizeof tag))
                fd = handle;
            else
                close(handle);
        }
        ~Sender() {
            if (fd >= 0)
                close(fd);
        }
    };
    static const Sender sender;
    return sender.fd;
}
inline bool active() {
    return channel() >= 0;
}
inline void signal(Stage stage) {
    if (active() && stage > Stage::Launch && stage <= Stage::Ready) {
        const auto written = pwrite(channel(), &stage, sizeof stage, sizeof signature + int(stage));
        (void)written; // Progress is optional. It must never interrupt a flight.
    }
}
#else
inline bool active() {
    return false;
}
inline void signal(Stage) {}
#endif
} // namespace ik::startup
