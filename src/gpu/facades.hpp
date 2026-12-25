#pragma once
#include "perth_materials.hpp"
#include <bit>
#include <span>

namespace ik::gpu::facades {
// IKF1 remains authoritative. This optional, build-time cache contains the
// colour photographs only. All detail maps stay in their original format.
inline constexpr unsigned side = FacadeArchive::side, layers = 72, levels = std::bit_width(side);
inline constexpr unsigned pixels(unsigned mip) {
    return side >> mip;
}
inline constexpr unsigned blocks(unsigned mip) {
    return (pixels(mip) + 3) / 4;
}
inline constexpr uint32_t offset(unsigned mip) {
    uint32_t bytes = 0;
    for (unsigned i = 0; i < mip; ++i)
        bytes += 16 * blocks(i) * blocks(i);
    return bytes;
}
inline constexpr uint32_t stride = offset(levels), size = stride * layers;
inline constexpr uint32_t rgbaBytes(unsigned count) {
    uint32_t bytes = 0;
    for (unsigned i = 0; i < levels; ++i)
        bytes += 4 * pixels(i) * pixels(i);
    return count * bytes;
}

using Header = std::array<uint32_t, 7>;
inline constexpr Header header(uint32_t source, uint32_t payload) {
    return {0x31433749, side, layers, levels, size, source, payload}; // I7C1
}
inline uint32_t checksum(std::span<const uint8_t> data) {
    return uint32_t(crc32(0, data.data(), unsigned(data.size())));
}
inline uint32_t sourceCRC() {
    std::ifstream in(resource("assets/paris/facades.ikf"), std::ios::binary);
    std::array<uint8_t, 65536> part;
    uint32_t crc = 0;
    while (in.read(reinterpret_cast<char *>(part.data()), part.size()) || in.gcount())
        crc = uint32_t(crc32(crc, part.data(), unsigned(in.gcount())));
    if (!in.eof() || in.bad())
        throw std::runtime_error("Paris • lecture des façades impossible");
    return crc;
}
// Reject a stale cache even for locally regenerated archives of the same size.
// Never expose any part of an invalid cache to a GPU upload.
inline bool load(const std::filesystem::path &path, std::span<uint8_t> dest) {
    std::ifstream in(path, std::ios::binary);
    Header h{};
    return dest.size() == size && in.read(reinterpret_cast<char *>(h.data()), sizeof h) &&
           h == header(sourceCRC(), h[6]) && in.read(reinterpret_cast<char *>(dest.data()), size) &&
           in.peek() == EOF && !in.bad() && checksum(dest) == h[6];
}
} // namespace ik::gpu::facades
