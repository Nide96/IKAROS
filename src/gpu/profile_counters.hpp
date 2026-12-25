#pragma once
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>

// Optional Linux counters for IKAROS's own DRM clients. Never choose a
// device from this data. The SDL Vulkan context is verified independently.
namespace ik::gpu::profiles {
struct Counter {
    uint64_t gfx = 0, capacity = 1;
    std::string device, id;
    static std::optional<Counter> read(std::istream &input) {
        Counter c;
        std::string line, driver;
        bool present = false;
        while (std::getline(input, line)) {
            std::istringstream s(line);
            std::string field;
            if (!(s >> field))
                continue;
            if (field == "drm-driver:")
                s >> driver;
            else if (field == "drm-pdev:")
                s >> c.device;
            else if (field == "drm-client-id:")
                s >> c.id;
            else if (field == "drm-engine-capacity-gfx:")
                s >> c.capacity;
            else if (field == "drm-engine-gfx:") {
                std::string units;
                present = (s >> c.gfx >> units) && units == "ns";
            }
        }
        if (!present || !c.capacity || driver != "amdgpu" || c.device.empty() || c.id.empty())
            return std::nullopt;
        return c;
    }
};
struct Counters {
    std::map<std::string, Counter> clients;
    static Counters snapshot() {
        Counters result;
#ifdef __linux__
        std::error_code error;
        std::filesystem::directory_iterator it("/proc/self/fdinfo", error), end;
        for (; !error && it != end; it.increment(error)) {
            std::ifstream input(it->path());
            if (auto c = Counter::read(input)) {
                // Duplicate descriptors can refer to the same DRM client.
                auto &cur = result.clients[c->device + "/" + c->id];
                if (cur.gfx <= c->gfx)
                    cur = *c;
            }
        }
        if (error)
            result.clients.clear();
#endif
        return result;
    }
    // Time on the graphics queue only. Ambiguous devices, non-monotonic
    // values or multiple busy clients must not turn into a utilisation.
    std::optional<uint64_t> elapsed(const Counters &before) const {
        std::optional<uint64_t> delta;
        for (auto &[key, c] : clients) {
            auto found = before.clients.find(key);
            if (found == before.clients.end() || c.gfx < found->second.gfx)
                return {};
            if (c.gfx == found->second.gfx)
                continue;
            if (delta || c.capacity != 1 || found->second.capacity != c.capacity)
                return {};
            delta = c.gfx - found->second.gfx;
        }
        return delta;
    }
};
} // namespace ik::gpu::profiles
