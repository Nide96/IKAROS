#pragma once
#include "resources.hpp"
#include "paris_streets.hpp"
#include <array>
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <memory>
#include <png.h>
#include <span>
#include <turbojpeg.h>
#include <stdexcept>
#include <string_view>
#include <vector>
#include <zlib.h>

namespace ik {
// The original 32x32 grid stays byte-identical. Paris has one contiguous
// eastern atlas. The original 8x12 tiles stay in their own two archives.
inline constexpr bool faubourgTile(int x, int z) {
    return x >= 32 && x < 40 && z >= 12 && z < 24;
}
inline constexpr bool parisEastTile(int x, int z) {
    return x >= 32 && x < 42 && z >= 7 && z < 25;
}
// Row-major index in the outer 10x18 rectangle, skipping Faubourg.
inline constexpr int bellevilleTile(int x, int z) {
    return (z - 7) * 10 + x - 32 - 8 * std::clamp(z - 12, 0, 12) -
           (z >= 12 && z < 24 ? 8 : 0);
}
inline constexpr bool cityTile(int x, int z, bool paris) {
    return (x >= 0 && x < 32 && z >= 0 && z < 32) || (paris && parisEastTile(x, z));
}
// The road masks
// are zlib RGBA, the high-resolution aerial images are individual JPEGs.
template <bool photo> struct TileMap {
    static constexpr int side = photo ? 512 : 256, pitch = 32, count = pitch * pitch,
                         bytes = side * side * (photo ? 3 : 4);
    static constexpr float metres = 15600.f / pitch;
    std::ifstream file, east, outer;
    std::array<unsigned, count + 1> offsets{};
    std::array<unsigned, 8 * 12 + 1> extension{};
    std::array<unsigned, 10 * 18 - 8 * 12 + 1> expansion{};
    std::vector<uint8_t> buffer, packed;
    template <size_t n>
    static void openStrip(std::ifstream &source, std::array<unsigned, n> &index, const char *path,
                          const char *expected) {
        source.open(resource(path), std::ios::binary);
        char magic[4];
        if (!source.read(magic, 4) || std::memcmp(magic, expected, 4))
            throw std::runtime_error("Carte • archive invalide");
        index[0] = 4 * n;
        for (size_t i = 1; i < n; ++i) {
            uint32_t size;
            if (!source.read(reinterpret_cast<char *>(&size), 4) || !size || size > compressBound(bytes))
                throw std::runtime_error("Carte • index des surfaces invalide");
            index[i] = index[i - 1] + size;
        }
        source.seekg(0, std::ios::end);
        if (source.tellg() != std::streamoff(index.back()))
            throw std::runtime_error("Carte • archive tronquée");
    }
    void open(const char *path = "assets/perth/streets.iks") {
        openStrip(file, offsets, path, photo ? "IKJ1" : "IKR1");
        if (std::string_view(path) == (photo ? "assets/paris/ortho.ikt" : "assets/paris/streets.iks")) {
            openStrip(east, extension, photo ? "assets/paris/faubourg.ikt" : "assets/paris/faubourg.iks",
                      photo ? "IKJ2" : "IKR2");
            openStrip(outer, expansion, photo ? "assets/paris/belleville.ikt" : "assets/paris/belleville.iks",
                      photo ? "IKJ3" : "IKR3");
        }
        buffer.resize(bytes);
    }
    const uint8_t *readClamped(int x, int z, std::span<uint8_t> rgba = {}) {
        int last = east.is_open() && parisEastTile(32, z) ? 41 : 31;
        return read(std::clamp(x, 0, last), std::clamp(z, 0, 31), rgba);
    }
    // The rolling GPU reserve consumes RGBA. Decode directly to its
    // scratch space instead of expanding a second full RGB tile on the CPU.
    // Other readers retain the native RGB (photo) or RGBA (roads) format.
    const uint8_t *read(int x, int z, std::span<uint8_t> rgba = {}) {
        if (!rgba.empty() && rgba.size() != side * side * 4)
            throw std::invalid_argument("Carte • taille RGBA incorrecte");
        if (!cityTile(x, z, east.is_open()))
            throw std::out_of_range("Carte • secteur hors carte");
        const bool extra = x >= pitch;
        const bool original = faubourgTile(x, z);
        auto &source = !extra ? file : original ? east : outer;
        auto *index = !extra ? offsets.data() : original ? extension.data() : expansion.data();
        int id = !extra ? z * pitch + x : original ? (z - 12) * 8 + x - pitch : bellevilleTile(x, z);
        packed.resize(index[id + 1] - index[id]);
        source.seekg(index[id]);
        if (!source.read(reinterpret_cast<char *>(packed.data()), packed.size()))
            throw std::runtime_error("Carte • secteur tronqué");
        auto *out = rgba.empty() ? buffer.data() : rgba.data();
        if constexpr (photo) {
            tjhandle decoder = tjInitDecompress();
            int w, h, sampling;
            bool ok = decoder &&
                      tjDecompressHeader2(decoder, packed.data(), packed.size(), &w, &h, &sampling) == 0 &&
                      w == side && h == side &&
                      tjDecompress2(decoder, packed.data(), packed.size(), out, side, 0, side,
                                    rgba.empty() ? TJPF_RGB : TJPF_RGBA, TJFLAG_FASTDCT) == 0;
            if (decoder)
                tjDestroy(decoder);
            if (!ok)
                throw std::runtime_error("Paris • dalle aérienne illisible");
        } else {
            uLongf length = bytes;
            if (uncompress(out, &length, packed.data(), packed.size()) != Z_OK || length != bytes)
                throw std::runtime_error("Carte • secteur illisible");
            if (east.is_open())
                paris_streets::junctions(x, z, out);
        }
        return out;
    }
};

using StreetMap = TileMap<false>;
using AerialMap = TileMap<true>;

// The border lives outside the visible atlas. Each ready tile owns either a
// CPU copy or a layer of the staging texture, never both.
template <int width, int rings = 1> struct TileMargin {
    static_assert(width > 0 && width % 2 == 0 && rings > 0);
    static constexpr int capacity = 4 * rings * (width + rings);
    struct Tile {
        int x, z;
        std::vector<uint8_t> pixels;
        int layer = -1;
    };
    std::vector<Tile> ring;
    size_t cursor = 0;
    const Tile *ready(int x, int z) const {
        for (auto &t : ring)
            if (t.x == x && t.z == z && (t.layer >= 0 || !t.pixels.empty()))
                return &t;
        return nullptr;
    }
    const uint8_t *find(int x, int z) const {
        auto *tile = ready(x, z);
        return tile && !tile->pixels.empty() ? tile->pixels.data() : nullptr;
    }
    int freeLayer() const {
        std::array<bool, capacity> used{};
        for (auto &t : ring)
            if (t.layer >= 0)
                used[t.layer] = true;
        auto it = std::find(used.begin(), used.end(), false);
        if (it == used.end())
            throw std::logic_error("Réserve des dalles pleine");
        return int(it - used.begin());
    }
    void center(int x, int z, bool paris = false) {
        std::vector<Tile> next;
        next.reserve(capacity);
        auto add = [&](int i, int j) {
            if (!cityTile(i, j, paris))
                return;
            auto &tile = next.emplace_back(Tile{i, j, {}});
            for (auto &old : ring)
                if (old.x == i && old.z == j) {
                    tile = std::move(old);
                    break;
                }
        };
        // Visit the nearest border first so a crossing during prefetch
        // still benefits from the layers already populated.
        for (int r = 1; r <= rings; ++r) {
            int left = x - width / 2 - r, top = z - width / 2 - r;
            int edge = width + 2 * r - 1;
            for (int k = 0; k <= edge; ++k) {
                add(left + k, top);
                add(left + k, top + edge);
                if (k && k < edge) {
                    add(left, top + k);
                    add(left + edge, top + k);
                }
            }
        }
        ring.swap(next);
        cursor = 0;
    }
    Tile *nextTile() {
        while (cursor < ring.size()) {
            auto &tile = ring[cursor++];
            if (tile.layer < 0 && tile.pixels.empty())
                return &tile;
        }
        return nullptr;
    }
    bool prepareOne(auto &archive) {
        auto *tile = nextTile();
        if (!tile)
            return false;
        auto *p = archive.read(tile->x, tile->z);
        tile->pixels.assign(p, p + archive.bytes);
        return true;
    }
};

// CPU and GPU validation share the same bounded decoder. IKF1 stores
// independent, perspective-correct, square elevations with a top-left origin.
struct FacadeArchive {
    static constexpr int side = 768;
    std::ifstream file;
    unsigned count = 0, next = 0;
    std::vector<uint8_t> rgb, packed;
    explicit FacadeArchive(const char *path = "assets/paris/facades.ikf")
        : file(resource(path), std::ios::binary) {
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

// Keep Rivoli indices stable from the start, and the Arc's 13 layers
// stable from the end. Both renderers consume the same decoder order.
struct ParisElevations {
    static constexpr int side = FacadeArchive::side;
    static constexpr unsigned arcLayers = 13, hallesLayers = 4, beaubourgLayers = 4, coeurLayers = 4,
                              citeLayers = 4;
    FacadeArchive walls, cite{"assets/paris/cite.ikf"}, coeur{"assets/paris/coeur.ikf"}, beaubourg{"assets/paris/beaubourg.ikf"},
        halles{"assets/paris/halles.ikf"}, arc{"assets/paris/arc.ikf"};
    const unsigned count = walls.count + cite.count + coeur.count + beaubourg.count + halles.count + arc.count;
    ParisElevations() {
        if (arc.count != arcLayers || halles.count != hallesLayers || beaubourg.count != beaubourgLayers ||
            coeur.count != coeurLayers || cite.count != citeLayers || count > 256)
            throw std::runtime_error("Paris • couches des façades invalides");
    }
    const uint8_t *read(int resolution = side) {
        if (walls.next < walls.count)
            return walls.read(resolution);
        return readDetail(resolution);
    }
    const uint8_t *readDetail(int resolution = side) {
        if (cite.next < cite.count)
            return cite.read(resolution);
        if (coeur.next < coeur.count)
            return coeur.read(resolution);
        if (beaubourg.next < beaubourg.count)
            return beaubourg.read(resolution);
        return halles.next < halles.count ? halles.read(resolution) : arc.read(resolution);
    }
};

// Resident Lambert-projected monument textures. The last channel stores
// confidence in the survey match, the neutral RGB value is 128.
struct MonumentAtlas {
    static constexpr unsigned side = 256, layers = 33;
    std::vector<uint8_t> rgba;
    explicit MonumentAtlas(const char *path = "assets/paris/monuments.ikm") {
        std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(resource(path).c_str(), "rb"), gzclose);
        std::array<uint32_t, 3> header{};
        if (!f || gzread(f.get(), header.data(), sizeof(header)) != sizeof(header) ||
            std::memcmp(header.data(), "IKM1", 4) || header[1] != side || header[2] != layers)
            throw std::runtime_error("Paris • index des monuments invalide");
        rgba.resize(side * side * layers * 4);
        if (gzread(f.get(), rgba.data(), unsigned(rgba.size())) != int(rgba.size()) ||
            gzgetc(f.get()) != -1 || !gzeof(f.get()))
            throw std::runtime_error("Paris • textures de monuments incomplètes");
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
                    // RG remain compatible with the original slope maps. BA
                    // carry perceptual roughness and fine cavity visibility.
                    // Estimate these from the wrapped image at two scales.
                    constexpr int roughness[]{209, 184, 230, 166, 168, 198, 94, 214};
                    int local =
                        (height(x - 2, y) + height(x + 2, y) + height(x, y - 2) + height(x, y + 2)) / 4;
                    int pit = local - height(x, y);
                    int gradient = std::abs(int(q[0]) - 128) + std::abs(int(q[1]) - 128);
                    q[2] = std::clamp(roughness[id] + pit / 2 + gradient / 5 - 4, 64, 250);
                    q[3] = std::clamp(255 - std::max(0, pit) * 2, 145, 255);
                }
        }
    }
    // The last five slices are shared shop windows. Only cities need them.
    // Existing packages without the optional artwork keep the plain panels.
    static constexpr int shops = 5;
    int appendShops(int used) {
        png_image image{};
        image.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&image, resource("assets/perth/materials/storefronts.png").c_str()))
            return used;
        if (image.width != side || image.height != side * shops) {
            png_image_free(&image);
            return used;
        }
        image.format = PNG_FORMAT_RGBA;
        const auto start = size_t(used) * pixels * 4;
        data.resize(start + PNG_IMAGE_SIZE(image));
        if (!png_image_finish_read(&image, nullptr, data.data() + start, 0, nullptr)) {
            data.resize(start);
            return used;
        }
        return used + shops;
    }
    SurfaceMaps() : data(pixels * layers * 8) {
        load(0, "assets/perth/materials/ground.png");
        load(1, "assets/perth/materials/structures.png");
    }
};
} // namespace ik
