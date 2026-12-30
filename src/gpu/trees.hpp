#pragma once
#include "gpu/city.hpp"
#include "gpu/perth_canopy.hpp"
#include "perth_boughs.hpp"
#include "gpu/spruce.hpp"
#include "paris_essences.hpp"
#include <optional>

namespace ik::gpu::forest {
// Paris uses slots 0..6 for the detailed trees, 7..13 for the distant
// versions. Perth uses 0..2 for the outer suburbs, sharing their distant
// crown silhouettes in 8..10 with the twelve waterfront models.
// A tree occupies two vec4s from disk to the compute pass. Each mesh lives
// in the vertex buffer only once, regardless of the number of placements.
constexpr unsigned species = 15;
static_assert(canopy::shapes * 2 <= species);
// See trees.comp. A second table retains only the original, close meshes.
// The last counter bounds the total across all kinds, not each species.
struct MovingShade {
    static constexpr unsigned limit = 12;
    static constexpr float reach = 22.f;
    using Table = std::array<SDL_GPUIndirectDrawCommand, species>;
    // A single indexed draw starts at each slot. Two uvec4s in trees.comp
    // keep the std140 storage array aligned. Only word 1 is mutable.
    struct alignas(16) Command {
        SDL_GPUIndexedIndirectDrawCommand draw;
        Uint32 padding[3];
    };
    static_assert(sizeof(Command) == 32 && offsetof(SDL_GPUIndexedIndirectDrawCommand, num_instances) == 4);
    using Split = std::array<Command, 2 * species + 1>;
    static Split reset(const Table &src) {
        Split commands{};
        for (unsigned k = 0; k < species; ++k) {
            // Indexing preserves every triangle in both passes. Draw
            // offsets now refer to indices, starting at base vertex zero.
            commands[k].draw = {src[k].num_vertices, 0, src[k].first_vertex, 0, 0};
            commands[k + species] = commands[k];
        }
        return commands;
    }
    static glm::vec4 selection(bool depth, bool mirror, bool animated) {
        return {depth ? 0.f : mirror ? .055f : .095f, depth && animated ? reach * reach : 0.f, limit, 0.f};
    }
};
struct Instance {
    glm::vec4 base, rotationTint;
};
struct DrawInstance {
    Instance tree;
    glm::vec4 transition;
};
static_assert(sizeof(DrawInstance) == 48 && offsetof(DrawInstance, transition) == 32);
struct alignas(16) Params {
    std::array<glm::vec4, 6> planes;
    glm::vec4 eyeRange, thresholds, blending;
    std::array<glm::uvec4, species> span;
};
static_assert(sizeof(Instance) == 32 && sizeof(Params) == 384 && sizeof(SDL_GPUIndirectDrawCommand) == 16);
struct Forest {
    std::vector<QuayVertex> vertices;
    std::vector<Instance> instances;
    // Keep the original district range test. A tree at the back of a
    // riverside grove can be 135 m farther from the eye than its near side.
    std::vector<glm::vec4> bounds;
    std::vector<Uint32> districts;
    MovingShade::Table commands{};
    Params params{};
    unsigned slots = 0;
    float radius = 0;

    // The lake has no Metro, no district pages and no imported tree assets.
    // Start at slot 3 so it takes the per-instance frustum and range path.
    explicit Forest(const std::vector<Fir> &fir) {
        static_assert(3 + 3 * spruce::shapes == species);
        std::array<std::vector<Instance>, spruce::shapes> batches;
        for (unsigned i = 0; i < fir.size(); ++i) {
            const auto &t = fir[i];
            const float scale = .1f * t.h;
            const float stand = t.warmth();
            const float brightness = .81f + .28f * float(unit(i * 73 + 37)) + .15f * stand;
            const float warmth = .78f + .39f * stand + .14f * float(unit(i * 139 + 239));
            // A negative brightness marks a festive tree at either chalet.
            glm::vec4 variation(t.yaw, spruce::decorated(t) ? -brightness : brightness, warmth,
                                t.r / (spruce::baseRadius * scale));
            batches[unsigned(unit(i * 223 + 3041) * spruce::shapes)].push_back(
                {glm::vec4(t.p, scale), variation});
        }
        // SDL GPU requires non-empty bindings even when the district shader
        // branch is never entered.
        bounds.resize(2, glm::vec4(0.f));
        districts.resize(4);
        instances.reserve(fir.size());
        for (unsigned k = 3; k < species; ++k) {
            unsigned shape = (k - 3) % spruce::shapes, level = (k - 3) / spruce::shapes;
            auto mesh = spruce::mesh(shape, level);
            const auto &batch = batches[shape];
            if (!level)
                instances.insert(instances.end(), batch.begin(), batch.end());
            params.span[k] = {unsigned(instances.size()), slots, level < 2 ? k + spruce::shapes : k,
                              unsigned(batch.size())};
            slots += batch.size();
            commands[k] = {Uint32(mesh.size()), 0, Uint32(vertices.size()), 0};
            vertices.insert(vertices.end(), mesh.begin(), mesh.end());
        }
        // Includes the buried trunk, widest crowns and maximum wind bend.
        radius = 6.f;
    }

    explicit Forest(const Metro &metro) {
        std::array<std::vector<Instance>, species> batches;
        std::array<std::vector<Uint32>, canopy::shapes> districtIDs;
        std::array<std::vector<QuayVertex>, species> meshes;
        std::optional<ParisEssences> inventory;
        if (metro.paris) {
            inventory.emplace();
            for (unsigned k = 0; k < canopy::shapes; ++k) {
                meshes[k] = canopy::tree(k, true);
                meshes[k + canopy::shapes] = canopy::tree(k, false);
            }
        } else {
            for (unsigned k = 0; k < 3; ++k)
                meshes[k] = perthBoughs::build(metro.treeModels()[k], k, true);
        }
        for (unsigned i = 0; i < metro.blocks.size(); ++i)
            if (metro.blocks[i].layer == 3) {
                Uint32 district = Uint32(bounds.size());
                bounds.emplace_back(metro.blocks[i].lo, 0.f);
                bounds.emplace_back(metro.blocks[i].hi, 0.f);
                for (const auto &t : metro.treeInstances(i)) {
                    unsigned k = unsigned(t.model) - 5;
                    F tint = t.tint;
                    if (inventory) {
                        k = canopy::shape(unsigned(inventory->model(t.pos, int(t.model)) - 5), t.pos);
                        // Blue is reconstructed from the other two variations.
                        // Store relative girth in its place, without enlarging
                        // the two packed vec4s consumed by the compute pass.
                        const float reference = .22f * t.scale;
                        tint.z = clamp(inventory->radius(t.pos, reference) / reference, .48f, 1.58f);
                        // The girth is strictly positive. Its sign can select
                        // the pilot row in every pass without another attribute.
                        if (canopy::vertGalant(t.pos))
                            tint.z = -tint.z;
                    }
                    batches[k].push_back({glm::vec4(t.pos, t.scale), glm::vec4(t.angle, tint)});
                    districtIDs[k].push_back(district);
                }
            }
        for (auto &ids : districtIDs)
            districts.insert(districts.end(), ids.begin(), ids.end());
        districts.resize((districts.size() + 3) & ~size_t(3));
        if (!metro.paris) {
            std::unique_ptr<gzFile_s, decltype(&gzclose)> f(
                gzopen(resource("assets/perth/groves.ikg").c_str(), "rb"), gzclose);
            auto read = [&](void *p, unsigned n) {
                if (!f || (n && gzread(f.get(), p, n) != int(n)))
                    throw std::runtime_error("Perth • végétation incomplète");
            };
            char magic[4];
            unsigned first, limit;
            read(magic, 4);
            read(&first, 4);
            read(&limit, 4);
            if (memcmp(magic, "IKG1", 4) || first >= limit)
                throw std::runtime_error("Perth • végétation invalide");
            for (unsigned k = 3; k < species; ++k) {
                unsigned n, count;
                read(&n, 4);
                read(&count, 4);
                if (!n || n % 3 || n > 50000 || count > 50000)
                    throw std::runtime_error("Perth • modèle végétal invalide");
                meshes[k].resize(n);
                batches[k].resize(count);
                read(meshes[k].data(), n * sizeof(QuayVertex));
                read(batches[k].data(), count * sizeof(Instance));
                if (k < 7 || k >= 13)
                    perthCanopy::openCrown(meshes[k], k % 3);
            }
            if (gzgetc(f.get()) != -1 || !gzeof(f.get()))
                throw std::runtime_error("Perth • archive de végétation invalide");
            // Secondary groves were shipped with only the distant proxy.
            // Reuse the matching detailed model when flying into those parks.
            // Do not change the palm (7) or either low shrub (11, 12).
            for (unsigned k = 8; k <= 10; ++k) {
                meshes[k] = perthBoughs::build(metro.treeModels()[k - 8], k - 8, false);
                auto &close = batches[k - 5];
                close.insert(close.end(), batches[k].begin(), batches[k].end());
                batches[k].clear();
            }
        }

        // Every possible LOD needs room for its whole source population.
        // Overlap between high and low detail outputs would corrupt counters.
        std::array<unsigned, species> capacity{};
        for (unsigned k = 0; k < species; ++k) {
            const auto &batch = batches[k];
            const unsigned coarse = metro.paris ? (k < canopy::shapes ? k + canopy::shapes : k)
                                               : (k < 7 || k >= 13) ? 8 + k % 3 : k;
            capacity[k] += batch.size();
            if (coarse != k)
                capacity[coarse] += batch.size();
            instances.insert(instances.end(), batch.begin(), batch.end());
            params.span[k] = {unsigned(instances.size()), 0u, coarse, 0u};
            auto &mesh = meshes[k];
            commands[k] = {Uint32(mesh.size()), 0, Uint32(vertices.size()), 0};
            for (auto &v : mesh) {
                if (!metro.paris && !v.id)
                    v.params = 255;
                radius = max(radius, glm::length(v.p - F(0, 5, 0)));
            }
            vertices.insert(vertices.end(), mesh.begin(), mesh.end());
        }
        // Include nonuniform crown shape, girth and gust displacement.
        radius += metro.paris ? 1.4f : .45f;
        for (unsigned k = 0; k < species; ++k) {
            auto &span = params.span[k];
            span.y = slots;
            span.w = capacity[k];
            slots += capacity[k];
        }
        if (!slots || slots > std::numeric_limits<Uint32>::max() / sizeof(DrawInstance))
            throw std::runtime_error("Végétation • taille du tampon invalide");
    }
};
} // namespace ik::gpu::forest

namespace ik::gpu {
class Trees {
    bool paris, alpine;
    SDL_GPUDevice *device = nullptr;
    SDL_GPUComputePipeline *pipeline = nullptr;
    SDL_GPUBuffer *source = nullptr, *bounds = nullptr, *districts = nullptr, *geometry = nullptr,
                  *indices = nullptr, *visible = nullptr, *commands = nullptr, *moving = nullptr,
                  *movingCommands = nullptr;
    std::unique_ptr<Transfer> reset;
    forest::Params params{};
    float radius = 0;
    static constexpr Uint32 commandBytes = forest::species * sizeof(forest::MovingShade::Command);
    static constexpr Uint32 movingBytes =
        forest::MovingShade::limit * forest::species * sizeof(forest::DrawInstance);
    Uint32 visibleBytes = 0;
    SDL_GPUBuffer *writable(SDL_GPUBufferUsageFlags usage, Uint32 bytes) {
        SDL_GPUBufferCreateInfo info{usage | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE, bytes, 0};
        return requireGPU(SDL_CreateGPUBuffer(device, &info), "Végétation • tampon de calcul");
    }

    void retainMoving(SDL_GPUCommandBuffer *cmd) {
        // Never read back placements or dispatch an extra sort. Only 9,120
        // bytes are copied on the GPU at a close shadow recenter, including
        // empty tables when leaving the last tree.
        if (!moving) {
            moving = writable(SDL_GPU_BUFFERUSAGE_VERTEX, movingBytes);
            movingCommands = writable(SDL_GPU_BUFFERUSAGE_INDIRECT, commandBytes);
        }
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Végétation • ombres proches");
        SDL_GPUBufferLocation src{commands, commandBytes}, dst{movingCommands, 0};
        SDL_CopyGPUBufferToBuffer(copy, &src, &dst, commandBytes, true);
        src = {visible, visibleBytes};
        dst = {moving, 0};
        SDL_CopyGPUBufferToBuffer(copy, &src, &dst, movingBytes, true);
        SDL_EndGPUCopyPass(copy);
    }

  public:
    const bool enabled;
    explicit Trees(bool isParis, bool isAlpine = false)
        : paris(isParis), alpine(isAlpine), enabled(!SDL_getenv("IKAROS_GPU_TREES") ||
                                                    std::string_view(SDL_getenv("IKAROS_GPU_TREES")) != "0") {
    }
    Trees(const Trees &) = delete;
    Trees &operator=(const Trees &) = delete;
    ~Trees() {
        for (auto *buffer : {source, bounds, districts, geometry, indices, visible, commands, moving, movingCommands})
            if (buffer)
                SDL_ReleaseGPUBuffer(device, buffer);
        if (pipeline)
            SDL_ReleaseGPUComputePipeline(device, pipeline);
    }
    forest::Forest buildForest() const {
        return alpine ? forest::Forest(ik::trees()) : forest::Forest(perthMap(paris).metro);
    }
    void init(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, const forest::Forest &data) {
        device = dev;
        params = data.params;
        radius = data.radius;
        pipeline = compute(dev, "trees.comp", 3, 2, 1, 64);
        bounds = upload(dev, copy, data.bounds.data(), data.bounds.size() * sizeof(glm::vec4),
                        SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ);
        districts = upload(dev, copy, data.districts.data(), data.districts.size() * sizeof(Uint32),
                           SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ);
        source = upload(dev, copy, data.instances.data(), data.instances.size() * sizeof(forest::Instance),
                        SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ);
        auto compact = data.vertices;
        const auto order = city::IndexCache::resident(compact);
        geometry = upload(dev, copy, compact.data(), compact.size() * sizeof(QuayVertex));
        indices = upload(dev, copy, order.data(), order.size() * sizeof(uint32_t), SDL_GPU_BUFFERUSAGE_INDEX);
        const auto initial = forest::MovingShade::reset(data.commands);
        reset = std::make_unique<Transfer>(dev, sizeof(initial), initial.data());
        // atomicAdd reads the reset counter as well as writing it.
        commands =
            writable(SDL_GPU_BUFFERUSAGE_INDIRECT | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ, sizeof(initial));
        if (data.slots > (std::numeric_limits<Uint32>::max() - movingBytes) / sizeof(forest::DrawInstance))
            throw std::runtime_error("Végétation • taille du tampon d’ombres invalide");
        visibleBytes = Uint32(data.slots * sizeof(forest::DrawInstance));
        visible = writable(SDL_GPU_BUFFERUSAGE_VERTEX, visibleBytes + movingBytes);
    }
    void cull(SDL_GPUCommandBuffer *cmd, const M &vp, F eye, bool mirror, bool depth = false,
              float sweep = 0.f, bool splitShadows = false) {
        if (!enabled)
            return;
        // Shadows keep a single caster, independent of the viewpoint.
        params.blending = forest::MovingShade::selection(depth, mirror, splitShadows);
        // Paris has only district trees, including all additional genera.
        params.blending.w = paris ? 1.f : 0.f;
        params.planes = city::View(vp, eye, mirror, depth).planes;
        for (auto &p : params.planes)
            p /= max(1.e-12f, glm::length(F(p)));
        float outer = depth ? 1250.f : city::reach(3, 0) * (mirror ? .62f : 1.f);
        if (paris && !depth)
            outer *= 1.f - .55f * sweep;
        params.eyeRange = {eye, outer};
        params.thresholds = {depth ? 1250.f : mirror ? 420.f : 825.f, mirror ? 90.f : 215.f, radius, 0.f};

        if (paris)
            params.thresholds.y = depth ? 0.f : mirror ? 44.f : 74.f;
        if (!paris && !alpine)
            params.thresholds.w = -(mirror || depth ? perthBoughs::reflectionRange : perthBoughs::closeRange);
        if (alpine)
            params.thresholds = {5900.f,
                                 depth    ? 0.f
                                 : mirror ? 32.f
                                          : 61.f,
                                 radius,
                                 depth    ? 160.f
                                 : mirror ? 107.f
                                          : 177.f};
        // Reset only the indirect arguments. Neither the placement table nor
        // the meshes are re-uploaded. Preserve this allocation during atomics.
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Végétation • réinitialisation");
        SDL_GPUTransferBufferLocation src{reset->buffer, 0};
        const Uint32 bytes = splitShadows ? sizeof(forest::MovingShade::Split) : commandBytes;
        SDL_GPUBufferRegion dst{commands, 0, bytes};
        SDL_UploadToGPUBuffer(copy, &src, &dst, true);
        SDL_EndGPUCopyPass(copy);

        SDL_GPUStorageBufferReadWriteBinding writes[2]{};
        writes[0].buffer = commands;
        writes[1].buffer = visible;
        writes[1].cycle = true;
        auto *pass =
            requireGPU(SDL_BeginGPUComputePass(cmd, nullptr, 0, writes, 2), "Végétation • visibilité");
        SDL_BindGPUComputePipeline(pass, pipeline);
        SDL_GPUBuffer *reads[]{source, bounds, districts};
        SDL_BindGPUComputeStorageBuffers(pass, 0, reads, 3);
        SDL_PushGPUComputeUniformData(cmd, 0, &params, sizeof(params));
        SDL_DispatchGPUCompute(pass, (params.span.back().x + 63) / 64, 1, 1);
        SDL_EndGPUComputePass(pass);
        if (splitShadows)
            retainMoving(cmd);
    }
    void draw(SDL_GPURenderPass *pass, bool animated = false) const {
        if (!enabled || (animated && !moving))
            return;
        SDL_GPUBufferBinding vertex{geometry, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &vertex, 1);
        SDL_GPUBufferBinding elements{indices, 0};
        SDL_BindGPUIndexBuffer(pass, &elements, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        for (unsigned k = 0; k < forest::species; ++k) {
            const auto &span = params.span[k];
            if (!span.w || (animated && span.x == (k ? params.span[k - 1].x : 0u)))
                continue;
            // Bind the span explicitly. first_instance stays zero on every
            // device, even without drawIndirectFirstInstance.
            const auto offset = animated ? k * forest::MovingShade::limit : span.y;
            SDL_GPUBufferBinding instances{animated ? moving : visible,
                                           Uint32(offset * sizeof(forest::DrawInstance))};
            SDL_BindGPUVertexBuffers(pass, 1, &instances, 1);
            SDL_DrawGPUIndexedPrimitivesIndirect(pass, animated ? movingCommands : commands,
                                                 k * sizeof(forest::MovingShade::Command), 1);
        }
    }
};
} // namespace ik::gpu
