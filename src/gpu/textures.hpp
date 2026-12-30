#pragma once
#include "perth.hpp"
#include "gpu/prefetch.hpp"
#include "perth_materials.hpp"
#include "paris_rameaux.hpp"
#include <cstddef>
#include <exception>
#include <memory>
#include <optional>
#include <semaphore>
#include <system_error>
#include <thread>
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
    glm::ivec2 first{-100}, crossing{-100}, projected{-100}, landing{-100}, guard{-100};
    Tracker path;
    struct Urgency {
        unsigned strip = 0, all = 0;
    } urgentAir, urgentRoad;

    // Reorder only the spare layers. Far cuts (e.g. the Rivoli loop) can
    // borrow space from the trailing border without enlarging the reserve.
    template <int width, int rings> Urgency prioritize(TileMargin<width, rings> &margin) {
        using Margin = TileMargin<width, rings>;
        constexpr int half = width / 2;
        Margin next;
        next.ring.reserve(Margin::capacity);
        auto add = [&](int x, int z) {
            if (next.ring.size() == Margin::capacity || !cityTile(x, z, paris) ||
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
        // A corner can require two strips and a future scripted cut.
        // Deduplicate targets before walking their individual cells.
        Urgency urgent;
        const glm::ivec2 origin(originX, originZ);
        const std::array targets{first,
                                 crossing,
                                 projected,
                                 landing,
                                 guard,
                                 glm::ivec2(originX, guard.y),
                                 glm::ivec2(guard.x, originZ)};
        for (auto it = targets.begin(); it != targets.end(); ++it) {
            if (*it == origin || std::find(targets.begin(), it, *it) != it)
                continue;
            for (int j = -half; j < half; ++j)
                for (int i = -half; i < half; ++i)
                    add(it->x + i, it->y + j);
            if (it == targets.begin())
                urgent.strip = unsigned(next.ring.size());
        }
        urgent.all = unsigned(next.ring.size());
        Margin border;
        border.center(originX, originZ, paris);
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
    // Independent of the map archive. Keep the CPU artwork separate from
    // its transfer so it can be decoded during the collision build.
    static SurfaceMaps materials() {
        SurfaceMaps maps;
        constexpr int layers = 2 * SurfaceMaps::layers;
        static_assert(layers == 16);
        constexpr size_t stride = SurfaceMaps::pixels * 4;
        maps.data.resize((layers + 3) * stride);
        parisRameaux(maps.data.data() + layers * stride, maps.side);
        maps.appendShops(layers + 3);
        return maps;
    }

    static auto layers(unsigned count, auto read) {
        constexpr size_t pixels = ParisElevations::side * ParisElevations::side;
        auto rgba = std::make_unique_for_overwrite<uint8_t[]>(4 * pixels * count);
        for (unsigned i = 0; i < count; ++i)
            expand(read(), rgba.get() + i * pixels * 4, pixels);
        return rgba;
    }

    // The local relief and monument layers are used with both BC7 and
    // uncompressed facades. They can be decoded before checking the GPU cache.
    struct ParisDetails {
        MonumentAtlas monuments;
        unsigned count;
        std::unique_ptr<uint8_t[]> relief;
        ParisDetails() {
            ParisElevations source;
            count = source.count - source.walls.count;
            relief = layers(count, [&] { return source.readDetail(); });
        }
    };

    // Null pointers reserve the two rolling atlases, filled by stream()
    // before the first draw. Binding numbers match city.frag.
    template <class Emit>
    void init(Emit emit, bool cachedFacades = false, const SurfaceMaps *prepared = nullptr,
              const ParisDetails *details = nullptr) {
        const auto &map = perthMap(paris);
        auto atlas = [&](int binding, int side, const std::vector<uint8_t> &src) {
            size_t pixels = size_t(side) * side;
            if (src.size() != 3 * pixels)
                throw std::runtime_error("IKAROS • taille de l’atlas incorrecte");
            auto rgba = std::make_unique_for_overwrite<uint8_t[]>(4 * pixels);
            expand(src.data(), rgba.get(), pixels);
            emit(binding, side, side, 1, rgba.get());
        };
        atlas(1, 4096, map.metro.atlas);
        if (paris)
            emit(2, 4 * air.side, 4 * air.side, 1, static_cast<const uint8_t *>(nullptr));
        else
            atlas(2, 3072, map.atlas);
        int roadSize = (paris ? 8 : 4) * roads.side;
        emit(3, roadSize, roadSize, 1, static_cast<const uint8_t *>(nullptr));
        auto send = [&](const SurfaceMaps &maps) {
            constexpr size_t stride = SurfaceMaps::pixels * 4;
            emit(4, maps.side, maps.side, int(maps.data.size() / stride), maps.data.data());
        };
        if (prepared)
            send(*prepared);
        else
            send(materials());
        if (paris) {
            if (!cachedFacades) {
                FacadeArchive source;
                auto walls = layers(source.count, [&] { return source.read(); });
                emit(5, source.side, source.side, int(source.count), walls.get());
            }
            auto sendDetails = [&](const ParisDetails &d) {
                emit(11, ParisElevations::side, ParisElevations::side, int(d.count), d.relief.get());
                const auto &m = d.monuments;
                emit(6, m.side, m.side, m.layers, m.rgba.data());
            };
            if (details)
                sendDetails(*details);
            else
                sendDetails(ParisDetails{});
        } else {
            // Vulkan requires valid 2D array descriptors even when Paris is off.
            constexpr uint8_t blank[]{128, 128, 128, 255, 128, 128, 128, 255};
            emit(5, 1, 1, 2, blank);
            emit(11, 1, 1, 2, blank);
            emit(6, 1, 1, 2, blank);
        }
        // A recreated GPU reserve has no valid old layer assignments.
        airMargin = {};
        roadMargin = {};
        perthMargin = {};
        originX = originZ = -100;
        path = {};
    }

    struct SpareTile {
        int binding, layer, x, z;
        int side() const { return binding == 2 ? AerialMap::side : StreetMap::side; }
    };
    const uint8_t *decode(const SpareTile &t) {
        return t.binding == 2 ? air.read(t.x, t.z, tile) : roads.read(t.x, t.z);
    }

    // The CPU path keeps decoded pixels in RAM. The GPU path applies all
    // visible updates immediately and returns at most one spare layer.
    // Complete that upload before the next stream(), never on a crossing.
    template <class Emit, class Reuse = std::nullptr_t>
    std::optional<SpareTile> stream(F eye, Emit emit, Reuse reuse = nullptr, F velocity = F(0),
                                    std::optional<F> upcoming = std::nullopt, double seconds = -1.) {
        constexpr bool gpu = !std::is_same_v<Reuse, std::nullptr_t>;
        const float pitch = paris ? 256.f : roads.metres;
        auto cell = [&](F p) {
            return glm::ivec2(std::floor(p.x / pitch + (paris ? 8.5f : 16.5f)),
                              std::floor(p.z / pitch + 16.5f));
        };
        auto center = cell(eye);
        int x = center.x, z = center.y;
        FlightPath predicted{};
        if constexpr (gpu)
            predicted = path.observe(eye, velocity, seconds);
        const bool selective = seconds >= 0. && !predicted.seek;
        if (x == originX && z == originZ) {
            std::optional<SpareTile> pending;
            if constexpr (gpu) {
                const auto ahead = cell(eye + predicted.travel);
                const auto before = selective ? cell(eye + predicted.early) : ahead;
                auto cut = upcoming ? cell(*upcoming) : center;
                // A diagonal exit can cross one boundary several frames
                // before the other. Stage the complete first strip first.
                const F2 offset(eye.x + (float(paris ? 8 : 16) - x) * pitch, eye.z + (16.f - z) * pitch);
                auto next = selective ? (before != center ? before : ahead) : center;
                if (selective && next.x != x && next.y != z) {
                    const auto chord = before != center ? predicted.early : predicted.travel;
                    const F2 edge = .5f * pitch * F2(next - center) - offset;
                    if (std::abs(edge.x * chord.z) < std::abs(edge.y * chord.x))
                        next.y = z;
                    else
                        next.x = x;
                }
                // Retain every direction close enough for a sudden
                // reversal. Only change reserve order at grid boundaries.
                auto border = center;
                for (int i = 0; i < 2; ++i)
                    if (selective && .5f * pitch - std::abs(offset[i]) < 64.f)
                        border[i] += offset[i] < 0.f ? -1 : 1;
                if (next != first || before != crossing || ahead != projected || cut != landing ||
                    border != guard) {
                    first = next;
                    crossing = before;
                    projected = ahead;
                    landing = cut;
                    guard = border;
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
                    entry->layer = margin.freeLayer();
                    pending = SpareTile{photo ? 2 : 3, entry->layer, entry->x, entry->z};
                    return true;
                }
            };
            // Finish both the aerial and road data for the first
            // boundary before touching either atlas for the second.
            auto stagePair = [&](unsigned airEnd, unsigned roadEnd) {
                if (paris && airEnd && warm(air, airMargin, airEnd))
                    return true;
                return roadEnd &&
                       (paris ? warm(roads, roadMargin, roadEnd) : warm(roads, perthMargin, roadEnd));
            };
            if (stagePair(urgentAir.strip, urgentRoad.strip) || stagePair(urgentAir.all, urgentRoad.all))
                return pending;
            if constexpr (gpu)
                if (selective && glm::dot(velocity, velocity) > 1.f)
                    return pending;
            if (!paris)
                warm(roads, perthMargin);
            else if (!warm(air, airMargin))
                warm(roads, roadMargin);
            return pending;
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
                    const uint8_t *pixels;
                    if constexpr (gpu && photo)
                        pixels = archive.readClamped(i, j, tile);
                    else
                        pixels = rgba<photo>(entry && !entry->pixels.empty() ? entry->pixels.data()
                                                                            : archive.readClamped(i, j));
                    emit(photo ? 2 : 3, dx, dz, archive.side, archive.side, pixels);
                }
            }
        };
        if (paris) {
            fill(roads, roadMargin, 8);
            fill(air, airMargin, 4);
            airMargin.center(x, z, true);
            roadMargin.center(x, z, true);
        } else {
            fill(roads, perthMargin, 4);
            perthMargin.center(x, z);
        }
        originX = x;
        originZ = z;
        first = crossing = projected = landing = guard = center;
        urgentAir = urgentRoad = {};
        return std::nullopt;
    }
};

// At most one spare per frame. The render thread owns the archives until
// stream() returns, lends them to this worker, then takes them back before
// the upload. No SDL calls on the worker, no second atlas or frame of lag.
class SpareDecoder {
    CityImages &images;
    CityImages::SpareTile tile{};
    const uint8_t *pixels = nullptr;
    std::exception_ptr failure;
    std::binary_semaphore run{0}, done{0};
    bool pending = false, stopping = false;
    std::jthread worker;

  public:
    SpareDecoder(CityImages &source, bool parallel) : images(source) {
        if (!parallel)
            return;
        try {
            worker = std::jthread([this] {
                for (;;) {
                    run.acquire();
                    if (stopping)
                        return;
                    failure = nullptr;
                    try {
                        pixels = images.decode(tile);
                    } catch (...) {
                        failure = std::current_exception();
                    }
                    done.release();
                }
            });
        } catch (const std::system_error &) {
            // A low thread quota retains the synchronous path.
        }
    }
    ~SpareDecoder() {
        if (worker.joinable()) {
            if (pending)
                done.acquire();
            stopping = true;
            run.release();
            worker.join();
        }
    }
    void begin(CityImages::SpareTile next) {
        if (pending)
            throw std::logic_error("Deux décodages de réserve simultanés");
        tile = next;
        pending = true;
        if (worker.joinable())
            run.release();
    }
    const uint8_t *take() {
        if (!pending)
            throw std::logic_error("Décodage de réserve absent");
        pending = false;
        if (!worker.joinable())
            return images.decode(tile);
        done.acquire();
        if (failure)
            std::rethrow_exception(failure);
        return pixels;
    }
};
} // namespace ik::gpu
