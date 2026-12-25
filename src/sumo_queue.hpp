#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <vector>
#include <zlib.h>

// Optional IKQ1 data. SUMO drives the local approach and platoon kinematics.
// Distances stay in seconds of free travel on the original curved IKT1 route.
namespace ik::traffic::sumo {
struct Sample {
    double distance, rate;
};

template <size_t N> struct Wave {
    static constexpr unsigned scale = 10000;
    static constexpr double length = (N - 1) * .1;
    std::array<uint16_t, N> rate{};
    // Twice the trapezoidal sum, so there is no cumulative floating drift.
    std::array<uint32_t, N> total{};
    bool init(const std::array<uint16_t, N> &input, int sign) {
        rate = input;
        for (size_t i = 1; i < N; ++i) {
            if (rate[i] > scale || (int(rate[i]) - int(rate[i - 1])) * sign < 0)
                return false;
            total[i] = total[i - 1] + rate[i - 1] + rate[i];
        }
        return rate.front() <= scale;
    }
    double advance() const { return total.back() / (20. * scale); }
    Sample at(double time) const {
        if (time <= 0.)
            return {0., rate.front() / double(scale)};
        if (time >= length)
            return {advance(), rate.back() / double(scale)};
        const double u = time * 10.;
        const size_t i = std::min(size_t(u), N - 2);
        const double f = u - i;
        const double v = std::lerp(double(rate[i]), double(rate[i + 1]), f);
        return {(total[i] + f * (rate[i] + v)) / (20. * scale), v / scale};
    }
};

struct Packet {
    uint16_t route, stop, site, wait;
    std::array<uint16_t, 25> braking;
    std::array<uint16_t, 33> launch;
    std::array<uint16_t, 151> follower;
};
static_assert(sizeof(Packet) == 426);
struct Pair {
    uint16_t site = 0, waitMs = 0;
    Wave<25> braking;
    Wave<33> launch;
    Wave<151> follower;
    bool init(const Packet &p) {
        site = p.site;
        waitMs = p.wait;
        return p.wait >= 2000 && p.wait <= 6000 && p.braking.front() == 10000 && !p.braking.back() &&
               !p.launch.front() && p.launch.back() == 10000 && p.follower.front() == 10000 &&
               p.follower.back() == 10000 && braking.init(p.braking, -1) && launch.init(p.launch, 1) &&
               follower.init(p.follower, 0) && braking.length - braking.advance() < .001 * p.wait - .61 &&
               launch.length - launch.advance() + .001 * p.wait < 8. && launch.at(1.).rate > .30 &&
               launch.at(1.).distance < .95 && follower.length - follower.advance() < 3.;
    }
};

class Cache {
    using Key = std::pair<unsigned, unsigned>;
    std::map<Key, std::shared_ptr<const Pair>> table;
    uint32_t roadCRC = 0, signalCRC = 0;

    static bool matches(const std::filesystem::path &path, uint32_t expected) {
        std::ifstream input(path, std::ios::binary);
        std::array<unsigned char, 65536> bytes;
        uint32_t crc = 0;
        while (input) {
            input.read(reinterpret_cast<char *>(bytes.data()), bytes.size());
            crc = uint32_t(crc32(crc, bytes.data(), unsigned(input.gcount())));
        }
        return !input.bad() && input.eof() && crc == expected;
    }

  public:
    // The local and connected profiles share the same two source files.
    // Reuse the verified identifiers instead of rereading the whole city.
    bool covers(uint32_t road, uint32_t signals) const {
        return !table.empty() && road == roadCRC && signals == signalCRC;
    }
    bool load(const std::filesystem::path &file, const std::filesystem::path &roads,
              const std::filesystem::path &signals) {
        table.clear();
        if (file.empty() || std::endian::native != std::endian::little)
            return false;
        std::ifstream in(file, std::ios::binary);
        std::array<uint32_t, 5> head{};
        if (!in.read(reinterpret_cast<char *>(head.data()), sizeof head) || head[0] != 0x31514b49 ||
            !head[1] || head[1] > 8192)
            return false;
        std::vector<Packet> data(head[1]);
        size_t bytes = data.size() * sizeof(Packet);
        if (!in.read(reinterpret_cast<char *>(data.data()), bytes) || in.peek() != EOF || in.bad() ||
            crc32(0, reinterpret_cast<const Bytef *>(data.data()), unsigned(bytes)) != head[4] ||
            !matches(roads, head[2]) || !matches(signals, head[3]))
            return false;
        decltype(table) checked;
        for (auto &p : data) {
            auto pair = std::make_shared<Pair>();
            if (!pair->init(p) || !checked.emplace(Key{p.route, p.stop}, std::move(pair)).second)
                return false;
        }
        table.swap(checked);
        roadCRC = head[2];
        signalCRC = head[3];
        return true;
    }
    std::shared_ptr<const Pair> get(unsigned route, unsigned stop, size_t site, double wait) const {
        auto it = table.find({route, stop});
        // The archive stores milliseconds, IKJ1 computes the pedestrian
        // clearance from float coordinates. Allow for both roundings.
        if (it == table.end() || it->second->site != site ||
            std::abs(.001 * it->second->waitMs - wait) > .001)
            return {};
        return it->second;
    }
    size_t size() const { return table.size(); }
};
} // namespace ik::traffic::sumo
