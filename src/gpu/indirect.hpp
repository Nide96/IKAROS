#pragma once
#include "world.hpp"
#include <memory>
#include <stdexcept>
#include <zlib.h>

namespace ik::gpu::indirect {
// XZ coordinates in the same metre frame as the meshes. The inner field
// retains street-scale changes; the outer field reaches the flight boundary.
struct Domain {
    const char *name;
    uint32_t id;
    F2 center;
    float inner, outer, heightStep;
};
inline constexpr Domain paris{"paris", 1, {2048, 0}, 4096, 12288, 1};
inline constexpr Domain perth{"perth", 2, {0, 0}, 2560, 12288, 1};
inline constexpr Domain lake{"alpine", 3, {0, -111}, 512, 4608, 3};
inline constexpr int side = 1024;
inline constexpr size_t plane = size_t(side) * side * 4;
inline std::array<uint32_t, 4> header(const Domain &d) {
    return {0x31424b49u, d.id, side, 2}; // IKB1, map, edge, layers
}
inline std::vector<uint8_t> read(const std::filesystem::path &path, const Domain &d) {
    std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(path.c_str(), "rb"), gzclose);
    std::array<uint32_t, 4> h{};
    std::vector<uint8_t> rgba(2 * plane);
    if (!f || gzread(f.get(), h.data(), sizeof h) != int(sizeof h) || h != header(d) ||
        gzread(f.get(), rgba.data(), rgba.size()) != int(rgba.size()) || gzgetc(f.get()) != -1 ||
        !gzeof(f.get()))
        throw std::runtime_error("Éclairage indirect absent ou invalide • " + path.string());
    return rgba;
}
} // namespace ik::gpu::indirect
