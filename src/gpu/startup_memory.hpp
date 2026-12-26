#pragma once

// Linux startup benchmark only. No device handle, system-wide counters or other
// processes. A DRM client can be referenced by several file descriptors.
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>

namespace ik::gpu::startup_test {
using Counters = std::map<std::string, long long>;
using Clients = std::set<std::pair<std::string, std::string>>;

inline void readClient(std::istream &file, Clients &clients, Counters &totals) {
    std::string line, driver, pci, id;
    Counters values;
    while (std::getline(file, line)) {
        if (!line.starts_with("drm-"))
            continue;
        std::istringstream row(line);
        std::string key, unit;
        row >> key;
        if (key == "drm-driver:")
            row >> driver;
        else if (key == "drm-pdev:")
            row >> pci;
        else if (key == "drm-client-id:")
            row >> id;
        else if (key.starts_with("drm-memory-") || key.starts_with("drm-resident-") ||
                 key.starts_with("drm-total-") || key.starts_with("drm-shared-")) {
            long long n;
            if (row >> n >> unit && n >= 0 && (unit == "KiB" || unit == "MiB" || unit == "bytes"))
                values[key.substr(4, key.size() - 5)] =
                    unit == "MiB" ? n * 1024 : unit == "bytes" ? n / 1024 : n;
        }
    }
    if (driver != "amdgpu" || pci.empty() || id.empty() || !clients.emplace(pci, id).second)
        return;
    for (const auto &[name, value] : values)
        totals[name] += value;
}

inline Counters memoryNow() {
    Counters totals;
#ifdef __linux__
    std::ifstream status("/proc/self/status");
    std::string line;
    while (std::getline(status, line)) {
        if (!line.starts_with("VmRSS:") && !line.starts_with("VmHWM:") && !line.starts_with("RssAnon:"))
            continue;
        std::istringstream row(line);
        std::string name, unit;
        long long value;
        if (row >> name >> value >> unit && unit == "kB")
            totals[name.substr(0, name.size() - 1)] = value;
    }
    Clients clients;
    std::error_code ec;
    for (std::filesystem::directory_iterator it("/proc/self/fdinfo", ec), end; !ec && it != end;
         it.increment(ec)) {
        std::ifstream info(it->path());
        readClient(info, clients, totals);
    }
    // Never attribute an aggregate of several AMD devices to one renderer.
    if (ec || (!clients.empty() && clients.begin()->first != clients.rbegin()->first))
        std::erase_if(totals, [](const auto &item) { return item.first.find('-') != std::string::npos; });
#endif
    return totals;
}

class StartupMemory {
    std::mutex guard;
    Counters peak, first, last;
    int samples = 0;
    std::jthread worker;

    Counters sample(std::stop_token stop = {}) {
        std::lock_guard lock(guard);
        if (stop.stop_requested())
            return {};
        auto now = memoryNow();
        for (const auto &[key, n] : now)
            peak[key] = std::max(peak[key], n);
        ++samples;
        return now;
    }

  public:
    void start() {
#ifdef __linux__
        worker = std::jthread([this](std::stop_token stop) {
            while (!stop.stop_requested()) {
                sample(stop);
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
#endif
    }

    void firstFrame() {
        worker.request_stop();
        first = sample();
    }

    void finish() {
        if (worker.joinable())
            worker.join();
        last = memoryNow();
    }

    void write(std::ostream &out) const {
        out << "Memory samples to first = " << samples << '\n';
        auto emit = [&](const char *phase, const Counters &data) {
            for (const auto &[key, n] : data)
                out << "Memory " << phase << ' ' << key << " KiB = " << n << '\n';
        };
        emit("peak", peak);
        emit("first", first);
        emit("frame64", last);
    }
};
} // namespace ik::gpu::startup_test
