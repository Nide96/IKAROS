#pragma once
#include "gpu/device.hpp"
#include "paris_traffic.hpp"
#include "paris_sapins.hpp"

namespace ik::gpu::illumination {
// The 8 m grid is world aligned. Its edge stays at least 188 m from the
// camera, outside the fade in lamps.glsl, even when crossing a tile boundary.
constexpr int side = 48, cells = side * side;
constexpr float pitch = 8.f;
inline float intensity(bool mediumCity, int lighting, F2 climate) {
    if (!mediumCity)
        return 0.f;
    return lighting == 2 ? 1.f : .53f * climate.x + .33f * climate.y;
}
struct Entry {
    glm::vec4 source; // xyz bulb or vehicle pivot. w = -3 for firs, -2 for wheel tracks, -1 for lamps,
                      // otherwise braking.
    glm::vec4 axis;   // Forward with grade. w = hatchback + 2 * parked + 4 * 2CV.
};
struct alignas(16) Header {
    glm::vec4 originPower{};
    std::array<unsigned, cells + 4> starts{}; // std140 uvec4[577], including end sentinel
};
static_assert(sizeof(Entry) == 32 && sizeof(Header) == 9248);

struct Grid {
    struct Tile {
        std::vector<Entry> lights;
        size_t fixed = 0;
    };
    Header header{};
    std::array<Tile, cells> tiles;
    F2 anchor{1.e8f};
    bool tracks = false, illuminated = false, lamps = false;

    // Test the footprint against each cell, not just its centre. Otherwise
    // adjacent pixels could see different lists halfway through a headlight.
    void add(F2 p, float radius, const Entry &entry) {
        F2 q = p - anchor;
        if (q.x < -radius || q.y < -radius || q.x > side * pitch + radius || q.y > side * pitch + radius)
            return;
        auto cell = [](float x) { return std::clamp(int(x / pitch), 0, side - 1); };
        for (int z = cell(q.y - radius); z <= cell(q.y + radius); ++z)
            for (int x = cell(q.x - radius); x <= cell(q.x + radius); ++x) {
                F2 lo = F2(x, z) * pitch;
                F2 delta = q - glm::clamp(q, lo, lo + pitch);
                if (glm::dot(delta, delta) <= radius * radius)
                    tiles[z * side + x].lights.push_back(entry);
            }
    }

    void update(const Metro &metro, F eye, double tick, float power, float rain,
                const std::vector<ParisTraffic::Pose> *nearby = nullptr, bool snow = false,
                bool christmas = false) {
        F2 origin = (glm::round(F2(eye.x, eye.z) / pitch) - float(side / 2)) * pitch;
        header.originPower = {origin, power, rain};
        // lamps.glsl ignores bulb entries at zero power. Include the
        // transition in the cache key even when the camera is stationary.
        const bool powered = power > 0.f;
        if (origin != anchor || tracks != snow || illuminated != christmas || lamps != powered) {
            lamps = powered;
            illuminated = christmas;
            tracks = snow;
            anchor = origin;
            for (auto &t : tiles)
                t.lights.clear();
            if (lamps)
                for (F p : metro.lampPositions)
                    add({p.x, p.z}, 12.f, {{p, -1.f}, glm::vec4(0)});
            if (lamps && metro.paris && origin.x + side * pitch > 2710.f && origin.y < -3050.f &&
                origin.x < 5250.f && origin.y + side * pitch > -4864.f) {
                static constexpr F north[]{
#include "poteau_lamps.inc"
#include "cloys_lamps.inc"
                    // Métro Simplon and Porte de Clignancourt. Fixtures are
                    // offset towards the opening to light the first steps.
                    {4262.8f, 27.93f, -4088.7f}, {4286.5f, 28.1f, -4093.6f},
                    {4027.1f, 27.86f, -4495.3f}, {4075.1f, 27.68f, -4507.5f},
                    {4074.1f, 27.13f, -4486.2f}, {4051.3f, 27.39f, -4472.9f},
                    {4087.4f, 26.56f, -4461.3f},
                    // T3b, under the four shelter canopies along the rails.
                    {4078.f, 27.18f, -4553.1f}, {4090.f, 27.02f, -4554.4f},
                    {4078.f, 27.18f, -4540.6f}, {4090.f, 27.02f, -4541.9f},
                    // Place Jules Joffrin
                    {4057.82f, 35.163f, -3943.01f},
                    {4068.16f, 34.724f, -3946.53f},
                    {4044.77f, 35.463f, -3938.49f},
                    {4035.81f, 35.129f, -3951.52f},
                    {4036.12f, 36.077f, -3923.32f},
                    {4054.37f, 35.931f, -3916.76f},
                };
                for (F p : north)
                    add({p.x, p.z}, 12.f, {{p, -1.f}, glm::vec4(0)});
            }
            if (lamps && metro.paris && origin.x + side * pitch > 5330.f && origin.y < 2050.f &&
                origin.x < 8400.f && origin.y + side * pitch > -2060.f) {
                static constexpr F standards[]{
#include "onze_lamps.inc"
#include "douze_lamps.inc"
#include "vingt_lamps.inc"
                    // Place Gambetta
                    {7991.f, 64.119f, -851.f},
                    {7998.f, 63.979f, -838.f},
                    {7963.f, 64.619f, -854.f},
                    {7981.f, 64.192f, -811.f},
                    {7950.f, 64.186f, -816.f},
                    {7950.f, 64.492f, -844.f},
                };
                for (F p : standards)
                    add({p.x, p.z}, 12.f, {{p, -1.f}, glm::vec4(0)});
            }
            if (illuminated)
                for (auto tree : festival::sapins) {
                    const float radius = tree.height * .76f;
                    add({tree.base.x, tree.base.z}, radius, {{tree.base, -3.f}, {radius, 0.f, 0.f, 0.f}});
                }
            // Accumulated tracks persist between cars. Cache them with the
            // streetlights, indexed by horizontal location even in a dive.
            if (tracks) {
                F center(anchor.x + side * pitch * .5f, 0, anchor.y + side * pitch * .5f);
                parisTraffic().tracks(center, side * pitch * .5f + 2.f, [&](F a, F b) {
                    F mid = (a + b) * .5f, d = b - a;
                    float length = glm::length(F2(d.x, d.z));
                    if (length > .001f)
                        add({mid.x, mid.z}, .5f * length + .49f, {{mid, -2.f}, {d / length, .5f * length}});
                });
            }
            for (auto &t : tiles)
                t.fixed = t.lights.size();
        } else {
            for (auto &t : tiles)
                t.lights.resize(t.fixed);
        }

        auto vehicle = [&](const ParisTraffic::Pose &pose) {
            const F p = pose.position, axis = pose.axis;
            const float shape = pose.deuche ? 4.f : float(pose.variant < 12 && pose.variant % 4 == 2);
            // Without a beam only the contact shadow remains. The largest
            // body corner is (1.63, .65) plus a sqrt(.63) falloff. The
            // wheels are closer. Keep the parked flag and brake phase.
            if (pose.parked || !powered) {
                add({p.x, p.z}, 3.f, {{p, pose.parked ? 0.f : pose.brake},
                                      {axis, (pose.parked ? 2.f : 0.f) + shape}});
                return;
            }
            // A 16 m radius covers a 17 m forward beam and 5 m behind
            // the bumper, including beam width at maximum range.
            F center = p + axis * 6.f;
            add({center.x, center.z}, 16.f, {{p, pose.brake}, {axis, shape}});
        };
        if (nearby) {
            // The traffic simulation already selected the 200 m neighbourhood.
            for (const auto &pose : *nearby)
                vehicle(pose);
        } else {
            roadTraffic(metro.paris).visit(eye, tick, 200.f, [&](const ParisTraffic::Pose &q, float) {
                vehicle(q);
            });
        }
        unsigned count = 0;
        for (int i = 0; i < cells; ++i) {
            header.starts[i] = count;
            count += unsigned(tiles[i].lights.size());
        }
        header.starts[cells] = count;
    }
    size_t bytes() const { return sizeof(Header) + header.starts[cells] * sizeof(Entry); }
    void pack(Uint8 *dst) const {
        std::memcpy(dst, &header, sizeof(header));
        dst += sizeof(header);
        for (const auto &t : tiles) {
            size_t n = t.lights.size() * sizeof(Entry);
            if (n) {
                std::memcpy(dst, t.lights.data(), n);
                dst += n;
            }
        }
    }
};
} // namespace ik::gpu::illumination

namespace ik::gpu {
class Lights {
    SDL_GPUDevice *device{};
    SDL_GPUBuffer *buffer{};
    SDL_GPUTransferBuffer *staging{};
    std::unique_ptr<illumination::Grid> grid;
    Uint32 capacity{};
    bool enabled = false;

    void release() {
        if (staging)
            SDL_ReleaseGPUTransferBuffer(device, staging);
        if (buffer)
            SDL_ReleaseGPUBuffer(device, buffer);
        staging = nullptr;
        buffer = nullptr;
        capacity = 0;
    }

  public:
    Lights() = default;
    Lights(const Lights &) = delete;
    Lights &operator=(const Lights &) = delete;
    ~Lights() { release(); }

    void prepare(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, F eye, double tick, bool mediumCity, int lighting,
                 F2 climate, const std::vector<ParisTraffic::Pose> *nearby = nullptr, bool christmas = false,
                 bool paris = true) {
        const float power = illumination::intensity(mediumCity, lighting, climate);
        // Daylight still needs moving car contact shadows.
        const bool active = mediumCity;
        if (!active && !enabled && buffer)
            return;
        device = dev;
        size_t bytes = sizeof(glm::vec4);
        if (active) {
            if (!grid)
                grid = std::make_unique<illumination::Grid>();
            grid->update(perthMap(paris).metro, eye, tick, power, climate.x, nearby,
                         nearby && climate.y > 0.f, christmas && lighting == 2);
            bytes = grid->bytes();
        }
        if (bytes > capacity) {
            if (bytes > std::numeric_limits<Uint32>::max() / 2)
                throw std::length_error("Éclairage de rue trop volumineux");
            release();
            Uint32 n = 16384;
            while (n < bytes)
                n *= 2;
            SDL_GPUTransferBufferCreateInfo t{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, n, 0};
            SDL_GPUBufferCreateInfo b{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, n, 0};
            staging = requireGPU(SDL_CreateGPUTransferBuffer(device, &t), "Transfert de l’éclairage");
            buffer = requireGPU(SDL_CreateGPUBuffer(device, &b), "Éclairage de rue");
            capacity = n;
        }
        auto *dst = requireGPU(SDL_MapGPUTransferBuffer(device, staging, true), "Grille d’éclairage");
        if (active)
            grid->pack(static_cast<Uint8 *>(dst));
        else
            std::memset(dst, 0, bytes);
        SDL_UnmapGPUTransferBuffer(device, staging);
        SDL_GPUTransferBufferLocation src{staging, 0};
        SDL_GPUBufferRegion region{buffer, 0, Uint32(bytes)};
        SDL_UploadToGPUBuffer(copy, &src, &region, true);
        enabled = active;
    }
    void bind(SDL_GPURenderPass *pass) const { SDL_BindGPUFragmentStorageBuffers(pass, 0, &buffer, 1); }
};
} // namespace ik::gpu
