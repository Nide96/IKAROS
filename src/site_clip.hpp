#pragma once
#include "resources.hpp"
#include <array>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

// Short, silent, independently decodable JPEGs. Use the same decoder as
// the menu artwork. A partial installation must still allow taking off.
namespace ik::clip {
constexpr unsigned width = 480, height = 300, hz = 20, frames = 3 * hz, limit = width * height * 2;
constexpr std::array<const char *, 3> names{"paris", "perth", "lac"};
struct Key {
    int map = -1, site = -1;
    bool operator==(const Key &) const = default;
    bool valid() const { return map >= 0 && map < int(names.size()) && site >= 0 && site < 255; }
    std::string file() const {
        return std::string(names.at(map)) + "-" + (site < 9 ? "0" : "") + std::to_string(site + 1) +
               ".ikclip";
    }
    std::filesystem::path path() const { return resource("assets/previews") / file(); }
    auto header() const {
        return std::array<uint8_t, 16>{'I',
                                       'K',
                                       'C',
                                       'L',
                                       1,
                                       uint8_t(map),
                                       uint8_t(site),
                                       frames,
                                       hz,
                                       width & 255,
                                       width >> 8,
                                       height & 255,
                                       height >> 8,
                                       0,
                                       0,
                                       0};
    }
    void start(std::ostream &out) const {
        const auto h = header();
        out.write(reinterpret_cast<const char *>(h.data()), h.size());
    }
    bool check(std::istream &in) const {
        std::array<uint8_t, 16> b{};
        return valid() && in.read(reinterpret_cast<char *>(b.data()), b.size()) && b == header();
    }
};
inline bool write(std::ostream &out, const unsigned char *data, unsigned long length) {
    if (length < 4 || length > limit)
        return false;
    for (unsigned i = 0; i < 4; i++)
        out.put(char((length >> (8 * i)) & 255));
    return bool(out.write(reinterpret_cast<const char *>(data), length));
}
inline bool read(std::istream &in, std::vector<uint8_t> &jpeg) {
    std::array<uint8_t, 4> b{};
    if (!in.read(reinterpret_cast<char *>(b.data()), b.size()))
        return false;
    uint32_t length = 0;
    for (unsigned i = 0; i < 4; i++)
        length |= uint32_t(b[i]) << (8 * i);
    if (length < 4 || length > limit)
        return false;
    jpeg.resize(length);
    return in.read(reinterpret_cast<char *>(jpeg.data()), length) && jpeg[0] == 255 && jpeg[1] == 216 &&
           jpeg[length - 2] == 255 && jpeg[length - 1] == 217;
}
} // namespace ik::clip
