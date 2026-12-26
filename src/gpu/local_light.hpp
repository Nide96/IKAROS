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

    // Camera fade is a rendering parameter, independent of the IKZ1 data.
    float reach = 56.f;
    float normalBias() const { return (pitch.x + pitch.y + pitch.z) * (.95f / 3.f); }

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
    // Only the lower volumes need sub-metre samples. The camera binds a
    // single nearby texture. No additional light loop in the fragment shader.
    {"bretagne", 1, {5301.613f, 11.84f, -642.820f}, {.79060495f, .61232655f},
     {.50f, .45f, .50f}, 57, 15, 25, revisions[0]},
    {"thorigny", 1, {5328.455f, 12.22f, -263.363f}, {.67590820f, -.73698582f},
     {.54f, .47f, .52f}, 33, 17, 37, revisions[0]},
    {"sevigne", 1, {5347.334f, 10.77f, 17.085f}, {.43748177f, -.89922728f},
     {.55f, .44f, .46f}, 37, 19, 57, revisions[0]},
    {"rosiers", 1, {5056.17f, 10.65f, -29.42f}, {.7875050f, .6163091f},
     {.49f, .44f, .46f}, 159, 17, 25, revisions[0]},
    {"sully", 1, {5419.033f, 10.18f, 297.539f}, {.90644818f, .42231706f},
     {.485f, .44f, .46f}, 29, 17, 125, revisions[0]},
    // The four Village porches share a single rotated grid. Keep the
    // short camera fades of its two close neighbours separate, even at
    // the most oblique approach. Other fields retain their 56 m range.
    {"sens", 1, {5074.350f, 10.57f, 421.750f}, {0.95414677f, 0.29933918f},
     {0.46f, 0.435f, 0.46f}, 55, 17, 27, revisions[0], 21.f},
    {"beauvais", 1, {5021.497f, 12.05f, 211.201f}, {0.99290668f, 0.11889628f},
     {0.5f, 0.455f, 0.52f}, 29, 21, 63, revisions[0]},
    {"village", 1, {5207.496f, 9.46f, 440.881f}, {0.49496654f, -0.86891203f},
     {0.55f, 0.46f, 0.54f}, 89, 15, 125, revisions[0], 21.f},
    {"eginhard", 1, {5282.089f, 9.87f, 363.234f}, {-0.91107520f, -0.41224019f},
     {0.48f, 0.425f, 0.43f}, 51, 15, 21, revisions[0], 21.f},
    {"morland", 1, {5330.428f, 10.36f, 843.327f}, {0.63638009f, 0.77137564f},
     {0.56f, 0.52f, 0.63f}, 23, 17, 201, revisions[0]},
    {"megisserie", 1, {4052.604f, 10.50f, -79.558f}, {0.92414683f, 0.38203747f},
     {0.545f, 0.446f, 0.452f}, 75, 15, 21, revisions[0]},
    // Seven recessed bays and the lower arcade. The Halles volume above covers the
    // terrace near the Bourse de commerce, outside this field's reach.
    {"forum", 1, {4200.518f, 3.10f, -519.736f}, {.94215286f, .33518351f},
     {.32f, .36f, .40f}, 59, 17, 109, revisions[0]},
    // A single field avoids switching between arcades in rue Saint-Denis.
    {"galeries", 1, {4397.34f, 12.85f, -840.39f}, {0.96084813f, 0.27707557f},
     {.55f, .55f, .49f}, 353, 25, 29, revisions[0]},
    {"louvre", 1, {3918.f, 5.95f, -583.f}, {1.f, 0.f},
     {.88f, .65f, .68f}, 49, 17, 31, revisions[0], 21.f},
    // One oriented lattice covers the two bends without changing fields in flight.
    {"boulevards", 1, {3834.265f, 13.9f, -1662.95f}, {.19286458f, -.98122538f},
     {.57f, .55f, .50f}, 701, 33, 39, revisions[0]},
    // The pair of galleries, including the Banque branch and Colbert rotunda.
    {"vivienne", 1, {3649.f, 14.8f, -1066.f}, {.329904f, -.944014f},
     {.68f, .68f, .67f}, 175, 23, 137, revisions[0], 21.f},
    // Continuous field through the western nave, ending at boulevard de Strasbourg.
    {"brady", 1, {4746.074f, 11.55f, -1582.992f}, {.9295052f, .3688090f},
     {.50f, .48f, .48f}, 245, 23, 31, revisions[0]},
    {"vendomecour", 1, {5449.5f, 15.65f, -1011.8f}, {.922964f, -.384886f},
     {.51f, .62f, .48f}, 153, 27, 35, revisions[0]},
    // Cover the complete triangle and all six portals in one field.
    {"caire", 1, {4435.12f, 13.9f, -1202.0f}, {.93792673f, .34683347f},
     {.72f, .64f, .72f}, 319, 21, 97, revisions[0]},
    {"vero", 1, {3694.16f, 12.02f, -634.35f}, {.87756462f, .47945838f},
     {.50f, .48f, .48f}, 191, 21, 25, revisions[0]},
    // One field in the local axes of both branches, without a seam over the turn.
    {"prado", 1, {4663.78f, 12.11f, -1418.31f}, {.944718f, .327884f},
     {.71f, .52f, .71f}, 111, 21, 101, revisions[0]},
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
