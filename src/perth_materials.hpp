#pragma once
#include "resources.hpp"
#include <array>
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <png.h>
#include <turbojpeg.h>
#include <stdexcept>
#include <vector>
#include <zlib.h>

namespace ik {
// Both city archives use the same seekable 32x32 grid. The road masks
// are zlib RGBA, the high-resolution aerial images are individual JPEGs.
template <bool photo> struct TileMap {
    static constexpr int side = photo ? 512 : 256, pitch = 32, count = pitch * pitch,
                         bytes = side * side * (photo ? 3 : 4);
    static constexpr float metres = 15600.f / pitch;
    std::ifstream file;
    std::array<unsigned, count + 1> offsets{};
    std::vector<uint8_t> buffer, packed;
    void open(const char *path = "assets/perth/streets.iks") {
        file.open(resource(path), std::ios::binary);
        char magic[4];
        if (!file.read(magic, 4) || std::memcmp(magic, photo ? "IKJ1" : "IKR1", 4))
            throw std::runtime_error("Carte • archive invalide");
        offsets[0] = 4 + 4 * count;
        for (int i = 0; i < count; ++i) {
            uint32_t size;
            if (!file.read(reinterpret_cast<char *>(&size), 4) || !size || size > compressBound(bytes))
                throw std::runtime_error("Carte • index des surfaces invalide");
            offsets[i + 1] = offsets[i] + size;
        }
        file.seekg(0, std::ios::end);
        if (file.tellg() != std::streamoff(offsets.back()))
            throw std::runtime_error("Carte • archive tronquée");
        buffer.resize(bytes);
    }
    const uint8_t *read(int x, int z) {
        if (x < 0 || z < 0 || x >= pitch || z >= pitch)
            throw std::out_of_range("Carte • secteur hors carte");
        int id = z * pitch + x;
        packed.resize(offsets[id + 1] - offsets[id]);
        file.seekg(offsets[id]);
        if (!file.read(reinterpret_cast<char *>(packed.data()), packed.size()))
            throw std::runtime_error("Carte • secteur tronqué");
        if constexpr (photo) {
            tjhandle decoder = tjInitDecompress();
            int w, h, sampling;
            bool ok = decoder &&
                      tjDecompressHeader2(decoder, packed.data(), packed.size(), &w, &h, &sampling) == 0 &&
                      w == side && h == side &&
                      tjDecompress2(decoder, packed.data(), packed.size(), buffer.data(), side, 0, side,
                                    TJPF_RGB, TJFLAG_FASTDCT) == 0;
            if (decoder)
                tjDestroy(decoder);
            if (!ok)
                throw std::runtime_error("Paris • dalle aérienne illisible");
        } else {
            uLongf length = bytes;
            if (uncompress(buffer.data(), &length, packed.data(), packed.size()) != Z_OK || length != bytes)
                throw std::runtime_error("Carte • secteur illisible");
        }
        return buffer.data();
    }
};

using StreetMap = TileMap<false>;
using AerialMap = TileMap<true>;

// CPU and GPU validation share the same bounded decoder. IKF1 stores
// independent, perspective-correct, square elevations with a top-left origin.
struct FacadeArchive {
    static constexpr int side = 768;
    std::ifstream file;
    unsigned count = 0, next = 0;
    std::vector<uint8_t> rgb, packed;
    explicit FacadeArchive(const char *path = "assets/paris/facades.ikf") : file(resource(path), std::ios::binary) {
        char magic[4];
        uint32_t size;
        if (!file.read(magic, 4) || std::memcmp(magic, "IKF1", 4) ||
            !file.read(reinterpret_cast<char *>(&count), 4) || count == 0 || count > 256 ||
            !file.read(reinterpret_cast<char *>(&size), 4) || size != side)
            throw std::runtime_error("Paris • archive de façades invalide");
    }
    const uint8_t *read(int resolution = side) {
        uint32_t bytes;
        if ((resolution != side && resolution != side / 2 && resolution != side / 4) || next >= count ||
            !file.read(reinterpret_cast<char *>(&bytes), 4) || bytes < 4 || bytes > 4 * side * side)
            throw std::runtime_error("Paris • index de façade invalide");
        packed.resize(bytes);
        if (!file.read(reinterpret_cast<char *>(packed.data()), bytes))
            throw std::runtime_error("Paris • façade tronquée");
        rgb.resize(resolution * resolution * 3);
        tjhandle decoder = tjInitDecompress();
        int w, h, sampling;
        bool ok = decoder &&
                  tjDecompressHeader2(decoder, packed.data(), packed.size(), &w, &h, &sampling) == 0 &&
                  w == side && h == side &&
                  tjDecompress2(decoder, packed.data(), packed.size(), rgb.data(), resolution, 0, resolution,
                                TJPF_RGB, TJFLAG_ACCURATEDCT) == 0;
        if (decoder)
            tjDestroy(decoder);
        if (!ok)
            throw std::runtime_error("Paris • texture de façade illisible");
        ++next;
        return rgb.data();
    }
};

// Both source sheets are kept intact. Pack each quadrant in a separate layer so
// even the coarsest mip level can never bleed into a different material.
struct SurfaceMaps {
    static constexpr int side = 608, pixels = side * side, layers = 8;
    std::vector<uint8_t> data;
    void load(int sheet, const char *path) {
        png_image image{};
        image.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&image, resource(path).c_str()))
            throw std::runtime_error(std::string("Perth • texture introuvable ") + path);
        if (image.width != 1254 || image.height != 1254) {
            png_image_free(&image);
            throw std::runtime_error("Perth • dimensions de texture invalides");
        }
        image.format = PNG_FORMAT_RGB;
        std::vector<uint8_t> raw(PNG_IMAGE_SIZE(image));
        if (!png_image_finish_read(&image, nullptr, raw.data(), 0, nullptr))
            throw std::runtime_error("Perth • erreur de lecture des textures");
        for (int i = 0; i < 4; i++) {
            int id = sheet * 4 + i;
            auto dest = data.data() + id * pixels * 4;
            int start = 1254 * (4 + (i / 2) * 627) + 4 + (i % 2) * 627;
            // Blend a narrow overlap across the wrapping edges and retain luminance
            // in alpha for the bump gradient and foliage coverage.
            for (int y = 0; y < side; y++)
                for (int x = 0; x < side; x++) {
                    int a = std::max(0, 10 - x), b = std::max(0, 10 - y);
                    const auto p = raw.data() + 3 * (start + y * 1254 + x);
                    auto q = dest + 4 * (y * side + x);
                    for (int k = 0; k < 3; k++) {
                        auto row = [&](int dy) {
                            const auto t = p + dy * 3 * 1254 + k;
                            return t[0] * (10 - a) + (a ? t[3 * side] * a : 0);
                        };
                        q[k] = uint8_t((row(0) * (10 - b) + (b ? row(side) * b : 0) + 50) / 100);
                    }
                    q[3] = (q[0] + 2 * q[1] + q[2]) / 4;
                }
            // Central differences in texture space. Store signed slope separately
            // so that the mip chain converges to a smooth surface at long range.
            for (int y = 0; y < side; y++)
                for (int x = 0; x < side; x++) {
                    auto height = [&](int u, int v) {
                        return int(dest[4 * (((v + side) % side) * side + (u + side) % side) + 3]);
                    };
                    auto q = dest + 4 * (layers * pixels + y * side + x);
                    q[0] = std::clamp(128 + height(x - 1, y) - height(x + 1, y), 0, 255);
                    q[1] = std::clamp(128 + height(x, y - 1) - height(x, y + 1), 0, 255);
                    q[2] = 0;
                    q[3] = 255;
                }
        }
    }
    SurfaceMaps() : data(pixels * layers * 8) {
        load(0, "assets/perth/materials/ground.png");
        load(1, "assets/perth/materials/structures.png");
    }
};
} // namespace ik
