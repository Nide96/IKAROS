#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <zlib.h>

namespace ik::gpu::rivoli {
// IKM1. The three surface slices contain relative luminance, tangent X,
// tangent Y and roughness. The three window slices contain premultiplied
// RGBA display artwork with a separate shelf and sign in the same UV space.
inline constexpr unsigned side = 1024, materials = 3, shops = 3, layers = materials + shops,
                          levels = std::bit_width(side);
inline constexpr uint32_t offset(unsigned level) {
    uint32_t bytes = 0;
    for (unsigned i = 0; i < level; ++i)
        bytes += 4 * (side >> i) * (side >> i);
    return bytes;
}
inline constexpr unsigned stride = offset(levels), size = stride * layers;
using Header = std::array<uint32_t, 6>;
inline Header header(std::span<const uint8_t> data) {
    return {0x314d4b49, side, layers, levels, size, uint32_t(crc32(0, data.data(), unsigned(data.size())))};
}
inline bool read(std::istream &in, std::span<uint8_t> dest) {
    Header h{};
    return dest.size() == size && in.read(reinterpret_cast<char *>(h.data()), sizeof h) &&
           h[0] == 0x314d4b49 && h[1] == side && h[2] == layers && h[3] == levels && h[4] == size &&
           in.read(reinterpret_cast<char *>(dest.data()), size) && in.peek() == EOF && !in.bad() &&
           h == header(dest);
}
inline bool load(const std::filesystem::path &path, std::span<uint8_t> dest) {
    std::ifstream in(path, std::ios::binary);
    return read(in, dest);
}
} // namespace ik::gpu::rivoli
