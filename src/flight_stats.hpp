#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <string>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace ik::flight_stats {
struct Stats {
    std::uint64_t flights = 0;
    double seconds = 0., meters = 0., peakSpeed = 0.;
};

inline constexpr char path[] = "local/flight-stats.txt";

inline bool valid(const Stats &s) {
    return std::isfinite(s.seconds) && s.seconds >= 0. && std::isfinite(s.meters) && s.meters >= 0. &&
           std::isfinite(s.peakSpeed) && s.peakSpeed >= 0.;
}
inline bool readTotals(Stats &out) {
    std::ifstream in(path);
    if (!in) {
        std::error_code ec;
        return !std::filesystem::exists(path, ec) && !ec;
    }
    in.imbue(std::locale::classic());
    std::string version;
    Stats s;
    if (!(in >> version >> std::ws) || version != "IKAROS-FLIGHT-1" || in.peek() == '-' ||
        !(in >> s.flights >> s.seconds >> s.meters >> s.peakSpeed) || !valid(s) || !(in >> std::ws).eof())
        return false;
    out = s;
    return true;
}
inline Stats load() {
    Stats s;
    readTotals(s);
    return s;
}

// Two simultaneously open games must add their deltas, not overwrite the other flight.
inline bool append(const Stats &delta) {
    std::error_code ec;
    std::filesystem::create_directories("local", ec);
    if (ec || !valid(delta))
        return false;
    struct Lock {
        int fd = ::open("local/flight-stats.lock", O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        ~Lock() { if (fd >= 0) ::close(fd); }
    } lock;
    if (lock.fd < 0 || ::flock(lock.fd, LOCK_EX) != 0)
        return false;
    Stats s;
    if (!readTotals(s) || s.flights > std::numeric_limits<std::uint64_t>::max() - delta.flights)
        return false;
    s.flights += delta.flights;
    s.seconds += delta.seconds;
    s.meters += delta.meters;
    s.peakSpeed = std::max(s.peakSpeed, delta.peakSpeed);
    if (!valid(s))
        return false;
    constexpr char tmp[] = "local/flight-stats.tmp";
    std::ofstream out(tmp);
    out.imbue(std::locale::classic());
    out << std::setprecision(17) << "IKAROS-FLIGHT-1 " << s.flights << ' ' << s.seconds << ' ' << s.meters
        << ' ' << s.peakSpeed << '\n';
    out.close();
    if (out && std::rename(tmp, path) == 0)
        return true;
    std::remove(tmp);
    return false;
}

struct Recorder {
    Stats pending;
    bool counted = false;
    double inheritedPeak = 0.;
    void flush() {
        if (pending.seconds > 0.) {
            if (append(pending))
                pending = {};
            else
                std::fputs("IKAROS • Sauvegarde des statistiques de vol impossible\n", stderr);
        }
    }

    // Only Flight::tick advances these counters. Never measure a segment between two
    // world positions: a respawn, sector restart or replay could cross the whole map.
    struct Counters {
        double seconds, meters, peak;
        bool grounded;
        explicit Counters(const auto &f)
            : seconds(f.flying), meters(f.dist), peak(f.maxSpeed), grounded(f.grounded) {}
    };
    void observe(Counters before, const auto &f) {
        const double dt = f.flying - before.seconds, distance = f.dist - before.meters;
        if (before.grounded || before.seconds == 0. || dt < 0.)
            counted = false;
        if (dt > 0. && dt <= 1. && distance >= 0. && distance <= 200. * dt + .5 &&
            std::isfinite(f.maxSpeed) && f.maxSpeed >= 0.) {
            if (!counted) {
                ++pending.flights;
                inheritedPeak = before.peak;
                counted = true;
            }
            pending.seconds += dt;
            pending.meters += distance;
            // Taking control during a demonstration must not import its speed record.
            const auto v = f.a.v;
            const double peak = f.maxSpeed > inheritedPeak ? f.maxSpeed : std::hypot(v.x, v.y, v.z);
            if (std::isfinite(peak))
                pending.peakSpeed = std::max(pending.peakSpeed, peak);
        }
        if (counted && (f.grounded || f.crashed || f.done || f.drillMiss)) {
            counted = false;
            flush();
        }
    }
};
} // namespace ik::flight_stats
