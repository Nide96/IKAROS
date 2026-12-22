#pragma once
#include "perth.hpp"
#include "gpu/prefetch.hpp"
#include "perth_materials.hpp"
#include "paris_rameaux.hpp"
#include <cstddef>
#include <type_traits>

namespace ik::gpu {
// Decode the same archives as OpenGL. Upload callbacks only borrow the
// returned byte ranges and must copy them to a transfer buffer before return.
class CityImages {
    bool paris;
    StreetMap roads;
    AerialMap air;
    TileMargin<8> roadMargin;
    // The quay and the inner-city lanes are two Perth road tiles apart.
    TileMargin<4, 2> perthMargin;
    TileMargin<4> airMargin;
    int originX = -100, originZ = -100;
    std::vector<uint8_t> tile;
    glm::ivec2 projected{-100}, landing{-100};
    size_t urgentAir = 0, urgentRoad = 0;

    // Reorder only the spare layers. Far cuts (e.g. the Rivoli loop) can
    // borrow space from the trailing border without enlarging the reserve.
    template <int width, int rings> size_t prioritize(TileMargin<width, rings> &margin) {
        using Margin = TileMargin<width, rings>;
        constexpr int half = width / 2;
        Margin next;
        next.ring.reserve(Margin::capacity);
        auto add = [&](int x, int z) {
            if (next.ring.size() == Margin::capacity || x < 0 || z < 0 || x >= 32 || z >= 32 ||
                (x >= originX - half && x < originX + half && z >= originZ - half && z < originZ + half))
                return;
            for (auto &t : next.ring)
                if (t.x == x && t.z == z)
                    return;
            auto &tile = next.ring.emplace_back(typename Margin::Tile{x, z, {}});
            for (auto &old : margin.ring)
                if (old.x == x && old.z == z) {
                    tile = std::move(old);
                    break;
                }
        };
        // Finish a likely boundary crossing before preparing a scripted cut.
        for (auto center : {projected, landing})
            for (int j = -half; j < half; ++j)
                for (int i = -half; i < half; ++i)
                    add(center.x + i, center.y + j);
        size_t urgent = next.ring.size();
        Margin border;
        border.center(originX, originZ);
        for (auto &t : border.ring)
            add(t.x, t.z);
        margin = std::move(next);
        return urgent;
    }

    static void expand(const uint8_t *rgb, uint8_t *rgba, size_t count) {
        for (size_t i = 0; i < count; ++i) {
            std::memcpy(rgba + 4 * i, rgb + 3 * i, 3);
            rgba[4 * i + 3] = 255;
        }
    }
    template <bool photo> const uint8_t *rgba(const uint8_t *pixels) {
        if constexpr (photo) {
            expand(pixels, tile.data(), air.side * air.side);
            return tile.data();
        }
        return pixels;
    }

  public:
    explicit CityImages(bool isParis) : paris(isParis) {
        roads.open(paris ? "assets/paris/streets.iks" : "assets/perth/streets.iks");
        if (paris) {
            air.open("assets/paris/ortho.ikt");
            tile.resize(air.side * air.side * 4);
        }
    }
    // Null pointers reserve the two rolling atlases, filled by stream()
    // before the first draw. Binding numbers match city.frag.
    template <class Emit> void init(Emit emit) {
        const auto &map = perthMap(paris);
        auto atlas = [&](int binding, int side, const std::vector<uint8_t> &src) {
            size_t pixels = size_t(side) * side;
            if (src.size() != 3 * pixels)
                throw std::runtime_error("IKAROS • taille de l’atlas incorrecte");
            std::vector<uint8_t> rgba(4 * pixels);
            expand(src.data(), rgba.data(), pixels);
            emit(binding, side, side, 1, rgba.data());
        };
        atlas(1, 4096, map.metro.atlas);
        if (paris)
            emit(2, 4 * air.side, 4 * air.side, 1, static_cast<const uint8_t *>(nullptr));
        else
            atlas(2, 3072, map.atlas);
        int roadSize = (paris ? 8 : 4) * roads.side;
        emit(3, roadSize, roadSize, 1, static_cast<const uint8_t *>(nullptr));
        {
            SurfaceMaps materials;
            int layers = 2 * materials.layers;
            // Shared twig and leaf masks. Perth retains its own silhouettes.
            static_assert(2 * SurfaceMaps::layers == 16);
            constexpr size_t stride = SurfaceMaps::pixels * 4;
            materials.data.resize((layers + 3) * stride);
            parisRameaux(materials.data.data() + layers * stride, materials.side);
            layers += 3;
            emit(4, materials.side, materials.side, layers, materials.data.data());
        }
        if (paris) {
            {
                ParisElevations walls;
                constexpr size_t pixels = walls.side * walls.side;
                std::vector<uint8_t> rgba(4 * pixels * walls.count);
                for (unsigned i = 0; i < walls.count; ++i)
                    expand(walls.read(), rgba.data() + i * pixels * 4, pixels);
                emit(5, walls.side, walls.side, int(walls.count), rgba.data());
            }
            MonumentAtlas details;
            emit(6, details.side, details.side, details.layers, details.rgba.data());
        } else {
            // Vulkan requires valid 2D array descriptors even when Paris is off.
            constexpr uint8_t blank[]{128, 128, 128, 255, 128, 128, 128, 255};
            emit(5, 1, 1, 2, blank);
            emit(6, 1, 1, 2, blank);
        }
        // A recreated GPU reserve has no valid old layer assignments.
        airMargin = {};
        roadMargin = {};
        perthMargin = {};
        originX = originZ = -100;
    }

    // The two-argument path keeps decoded pixels in RAM. The GPU path writes
    // only to a spare layer while warming and copies it into the torus later.
    template <class Emit, class Stage = std::nullptr_t, class Reuse = std::nullptr_t>
    void stream(F eye, Emit emit, Stage stage = nullptr, Reuse reuse = nullptr, F velocity = F(0),
                std::optional<F> upcoming = std::nullopt) {
        constexpr bool gpu = !std::is_same_v<Stage, std::nullptr_t>;
        static_assert(gpu == !std::is_same_v<Reuse, std::nullptr_t>);
        const float pitch = paris ? 256.f : roads.metres;
        auto cell = [&](F p) {
            return glm::ivec2(std::floor(p.x / pitch + (paris ? 8.5f : 16.5f)),
                              std::floor(p.z / pitch + 16.5f));
        };
        auto center = cell(eye);
        int x = center.x, z = center.y;
        if (x == originX && z == originZ) {
            if constexpr (gpu) {
                auto ahead = cell(eye + predictedTravel(velocity));
                auto cut = upcoming ? cell(*upcoming) : center;
                if (ahead != projected || cut != landing) {
                    projected = ahead;
                    landing = cut;
                    if (paris)
                        urgentAir = prioritize(airMargin);
                    urgentRoad = paris ? prioritize(roadMargin) : prioritize(perthMargin);
                }
            }
            // Warm at most one neighboring tile between boundary crossings.
            auto warm = [&]<bool photo>(TileMap<photo> &archive, auto &margin, size_t limit = 0) {
                if constexpr (!gpu) {
                    return margin.prepareOne(archive);
                } else {
                    if (limit) {
                        while (margin.cursor < limit && margin.ring[margin.cursor].layer >= 0)
                            ++margin.cursor;
                        if (margin.cursor >= limit)
                            return false;
                    }
                    auto *entry = margin.nextTile();
                    if (!entry)
                        return false;
                    int layer = margin.freeLayer();
                    const auto *pixels = rgba<photo>(archive.read(entry->x, entry->z));
                    stage(photo ? 2 : 3, layer, archive.side, pixels);
                    entry->layer = layer;
                    return true;
                }
            };
            if (!paris)
                warm(roads, perthMargin);
            else if (!(urgentAir && warm(air, airMargin, urgentAir)) &&
                     !(urgentRoad && warm(roads, roadMargin, urgentRoad)) && !warm(air, airMargin))
                warm(roads, roadMargin);
            return;
        }
        auto fill = [&]<bool photo>(TileMap<photo> &archive, auto &margin, int width) {
            int half = width / 2;
            for (int j = z - half; j < z + half; ++j) {
                for (int i = x - half; i < x + half; ++i) {
                    if (i >= originX - half && i < originX + half && j >= originZ - half &&
                        j < originZ + half)
                        continue;
                    // Power-of-two torus, including negative positions past the edge of the survey.
                    int dx = (i & (width - 1)) * archive.side, dz = (j & (width - 1)) * archive.side;
                    const auto *entry = margin.ready(i, j);
                    if constexpr (gpu) {
                        if (entry && entry->layer >= 0) {
                            reuse(photo ? 2 : 3, entry->layer, dx, dz, archive.side);
                            continue;
                        }
                    }
                    // Teleports, clipped margins and early reversals can
                    // miss. Always upload the actual tile before drawing.
                    const auto *pixels = entry && !entry->pixels.empty()
                                             ? entry->pixels.data()
                                             : archive.read(std::clamp(i, 0, 31), std::clamp(j, 0, 31));
                    emit(photo ? 2 : 3, dx, dz, archive.side, archive.side, rgba<photo>(pixels));
                }
            }
        };
        if (paris) {
            fill(roads, roadMargin, 8);
            fill(air, airMargin, 4);
            airMargin.center(x, z);
            roadMargin.center(x, z);
        } else {
            fill(roads, perthMargin, 4);
            perthMargin.center(x, z);
        }
        originX = x;
        originZ = z;
        projected = landing = center;
        urgentAir = urgentRoad = 0;
    }
};
} // namespace ik::gpu
