#pragma once
#include "world.hpp"
#include <bit>
#include <stdexcept>
#include <zlib.h>

namespace ik::gpu::local {
// Six world-space cosine lobes (+X, -X, +Y, -Y, +Z, -Z). The horizontal
// rotation affects probe positions only. Each slab stores RGBA8 in [y][z][x]
// order, RGB for a single diffuse bounce and A for direct sky visibility.
struct Volume {
    const char *name;
    uint32_t map;
    F center;
    F2 axis;
    F pitch;
    uint32_t nx, ny, nz;
    uint32_t revision = 1; // bump when the source geometry or the bake changes

    F dimensions() const { return F(nx, ny, nz); }
    F halfSize() const { return (dimensions() - 1.f) * pitch * .5f; }
    F point(unsigned x, unsigned y, unsigned z) const {
        F d = F(x, y, z) * pitch - halfSize();
        return center + F(axis.x * d.x - axis.y * d.z, d.y, axis.y * d.x + axis.x * d.z);
    }
    F coordinates(F p) const {
        F d = p - center;
        return {axis.x * d.x + axis.y * d.z, d.y, axis.x * d.z - axis.y * d.x};
    }
    size_t index(unsigned face, unsigned x, unsigned y, unsigned z) const {
        return (((size_t(face) * ny + y) * nz + z) * nx + x) * 4;
    }
    size_t bytes() const { return index(6, 0, 0, 0); }
};

// CMake fingerprints the map and its geometry sources once. A standalone
// development bake uses a distinct revision from any distributed game.
#ifdef IKAROS_LIGHT_REVISIONS
inline constexpr uint32_t revisions[3]{IKAROS_LIGHT_REVISIONS};
#else
inline constexpr uint32_t revisions[3]{1, 1, 1};
#endif
inline constexpr Volume volumes[] = {
    {"rivoli",
     1,
     {2830.10f, 9.7f, -889.06f},
     {.89396337f, .44814004f},
     {.42f, .4f, .35f},
     401,
     25,
     33,
     revisions[0]},
    {"halles",
     1,
     {4026.64f, 11.4f, -445.38f},
     {.98103458f, .19383282f},
     {.4f, .4f, .4f},
     65,
     21,
     57,
     revisions[0]},
    {"quay", 2, {65, 4, -84}, {1, 0}, {.5f, .4f, .5f}, 149, 27, 73, revisions[1]},
    {"chalet", 3, {20, 4, -91}, {1, 0}, {.35f, .35f, .35f}, 111, 29, 95, revisions[2]},
};

inline std::array<uint32_t, 15> header(const Volume &v) {
    auto bits = [](float f) { return std::bit_cast<uint32_t>(f); };
    return {0x315a4b49u,
            v.map,
            v.revision,
            v.nx,
            v.ny,
            v.nz, // IKZ1
            bits(v.center.x),
            bits(v.center.y),
            bits(v.center.z),
            bits(v.axis.x),
            bits(v.axis.y),
            bits(v.pitch.x),
            bits(v.pitch.y),
            bits(v.pitch.z),
            uint32_t(crc32(0, reinterpret_cast<const Bytef *>(v.name), std::strlen(v.name)))};
}

// This is an optional cache. Never trust a size from disk. A stale signature,
// incomplete or damaged zlib stream, or trailing data disables only this zone.
inline std::vector<uint8_t> read(const std::filesystem::path &file, const Volume &v) {
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    auto h = header(v);
    auto end = in.tellg();
    if (end <= std::streamoff(sizeof h) || end > std::streamoff(sizeof h + compressBound(v.bytes())))
        return {};
    uLong length = size_t(end) - sizeof h;
    in.seekg(0);
    if (!in.read(reinterpret_cast<char *>(h.data()), sizeof h) || h != header(v))
        return {};
    std::vector<uint8_t> compressed(length);
    if (!in.read(reinterpret_cast<char *>(compressed.data()), length))
        return {};
    uLongf size = v.bytes();
    std::vector<uint8_t> data(size);
    if (uncompress2(data.data(), &size, compressed.data(), &length) != Z_OK || size != data.size() ||
        length != compressed.size())
        return {};
    return data;
}

inline void write(const std::filesystem::path &file, const Volume &v, const std::vector<uint8_t> &data) {
    if (data.size() != v.bytes())
        throw std::invalid_argument("Local light volume size");
    uLongf size = compressBound(data.size());
    std::vector<uint8_t> compressed(size);
    if (compress2(compressed.data(), &size, data.data(), data.size(), Z_BEST_COMPRESSION) != Z_OK)
        throw std::runtime_error("Local light compression");
    auto h = header(v);
    auto tmp = file;
    tmp += ".tmp";
    std::ofstream out(tmp, std::ios::binary);
    out.write(reinterpret_cast<const char *>(h.data()), sizeof h);
    out.write(reinterpret_cast<const char *>(compressed.data()), size);
    out.close();
    if (!out || read(tmp, v) != data)
        throw std::runtime_error("Cannot verify " + tmp.string());
    std::filesystem::rename(tmp, file);
}
} // namespace ik::gpu::local
