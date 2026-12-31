#pragma once
#include "gpu/device.hpp"
#include "gpu/lighting.hpp"
#include "gpu/rail_visibility.hpp"
#include "gpu/vehicle_motion.hpp"
#include "paris_life.hpp"

namespace ik::gpu {
// Vehicle meshes persist for the lifetime of the map. Only poses, walkers and
// precipitation change per frame and the mirror reuses the same snapshots.
struct Actors {
    using Instance = ParisActivity::Actor;
    static constexpr int modelCount = ParisActivity::models * 2;

    explicit Actors(bool paris, bool alpine = false) : paris(paris), alpine(alpine) {}
    Actors(const Actors &) = delete;
    Actors &operator=(const Actors &) = delete;
    ~Actors() {
        if (vehicles)
            SDL_ReleaseGPUBuffer(device, vehicles);
        if (indices)
            SDL_ReleaseGPUBuffer(device, indices);
        if (actor)
            SDL_ReleaseGPUGraphicsPipeline(device, actor);
        if (contact)
            SDL_ReleaseGPUGraphicsPipeline(device, contact);
        if (reflectedActor)
            SDL_ReleaseGPUGraphicsPipeline(device, reflectedActor);
        if (road)
            SDL_ReleaseGPUGraphicsPipeline(device, road);
        if (caster)
            SDL_ReleaseGPUGraphicsPipeline(device, caster);
        if (trainDepth)
            SDL_ReleaseGPUGraphicsPipeline(device, trainDepth);
        if (fall)
            SDL_ReleaseGPUGraphicsPipeline(device, fall);
        if (simulate)
            SDL_ReleaseGPUComputePipeline(device, simulate);
        if (dropPositions)
            SDL_ReleaseGPUBuffer(device, dropPositions);
        if (dropCommand)
            SDL_ReleaseGPUBuffer(device, dropCommand);
    }

    SDL_GPUTextureSamplerBinding shadow{}, shelter{}, stoneMaps{};
    std::array<glm::vec4, 4> wakes{};
    std::array<Car::WakePath, 4> wakePaths{};
    void init(SDL_GPUDevice *dev, SDL_GPUTextureFormat color, SDL_GPUTextureFormat depth,
              SDL_GPUSampleCount samples) {
        device = dev;
        actor = pipeline(color, depth, samples, Pass::Actor);
        if (paris && !alpine)
            contact = pipeline(color, depth, samples, Pass::Contact);
        if (paris && !alpine)
            reflectedActor = pipeline(color, depth, samples, Pass::Reflected);
        caster = pipeline(color, depth, SDL_GPU_SAMPLECOUNT_1, Pass::Shadow);
        if (paris && !alpine)
            trainDepth = pipeline(color, depth, samples, Pass::TrainDepth);
        if (!alpine)
            road = pipeline(color, depth, samples, Pass::Opaque);
        fall = pipeline(color, depth, samples, Pass::Drops);
        {
            simulate = compute(device, "drops.comp", 0, 2, 1, dropThreads);
            constexpr SDL_GPUIndirectDrawCommand reset{4, 0, 0, 0};
            static_assert(sizeof(reset) == 16 && offsetof(SDL_GPUIndirectDrawCommand, num_instances) == 4);
            dropReset = std::make_unique<Transfer>(device, sizeof(reset), &reset);
            SDL_GPUBufferCreateInfo positions{SDL_GPU_BUFFERUSAGE_VERTEX |
                                                  SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE,
                                              sizeof(glm::vec4) * ParisActivity::maxDrops, 0};
            SDL_GPUBufferCreateInfo command{SDL_GPU_BUFFERUSAGE_INDIRECT |
                                                SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE |
                                                SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ,
                                            sizeof(reset), 0};
            dropPositions =
                requireGPU(SDL_CreateGPUBuffer(device, &positions), "Positions des précipitations");
            dropCommand = requireGPU(SDL_CreateGPUBuffer(device, &command), "Commande des précipitations");
        }
    }
    unsigned galleryUploads = 0;
    mutable unsigned galleryDraws = 0;
    ParisActivity::Stats stats;
    VehicleMotion motion;
    const auto &nearby() const { return worker.result.nearby; }
    void begin(ParisMoment frame) {
        eye = frame.eye;
        direction = frame.direction;
        frame.paris = paris;
        frame.cpuDrops = false;
        frame.alpine = alpine;
        dropCount = ParisActivity::dropBudget(frame.sky, frame.quality);
        static const std::vector<Car> noTraffic;
        worker.submit(frame, alpine ? noTraffic : perthMap(paris).metro.cars);
    }
    void prepare(SDL_GPUCopyPass *copy, const M &camera, const M &mirror) {
        if (!alpine && !vehicles)
            buildFleet(copy);
        if (dropCount) {
            // Reset the indirect instance counter in the existing copy pass.
            // The compute pass must continue using this very same allocation.
            SDL_GPUTransferBufferLocation src{dropReset->buffer, 0};
            SDL_GPUBufferRegion dst{dropCommand, 0, sizeof(SDL_GPUIndirectDrawCommand)};
            SDL_UploadToGPUBuffer(copy, &src, &dst, true);
        }
        worker.wait();
        const auto &data = worker.result;
        stats = data.stats;
        wakes.fill(glm::vec4(0.f));
        std::copy_n(data.wakes.begin(), data.wakeCount, wakes.begin());
        if (paris)
            std::copy_n(data.wakePaths.begin(), data.wakeCount, wakePaths.begin());

        // Instance zero keeps vertices already posed by the CPU in world space.
        const Instance identity{{0, 0, 0, 0}, {0, 0, 1, 0}};
        motion.size = 0;
        Uint32 count = 1;
        for (int id = 0; id < modelCount; ++id) {
            fleet[id].firstInstance = count;
            fleet[id].instances = Uint32(data.groups[id].size());
            if (isRoad(id)) {
                Uint32 instance = count;
                for (const auto &pose : data.groups[id]) {
                    if (pose.axis.w >= 0.f)
                        motion.consider(id / 2, instance, F(pose.pivot), F(pose.axis), eye, direction,
                                        pose.axis.w);
                    ++instance;
                }
            }
            count += fleet[id].instances;
        }
        hasTraffic = count > 1;
        showGallery = gallery.indexCount && quais_tuileries::Gallery::visible(eye);
        if (showGallery) {
            // The whole corridor lies between these two support planes.
            // Cull only if the complete batch is behind the camera.
            const F lo(2910, -.5f, -471), hi(3690, 9.f, -176);
            const F back = glm::max((lo - eye) * direction, (hi - eye) * direction);
            showGallery = back.x + back.y + back.z >= -1.f;
        }
        peopleCount = Uint32(data.indexCount());
        contactCount = contact ? Uint32(data.platformContacts.idx.size()) : 0;
        vault = data.iena;
        moored = data.moored;
        if (!hasTraffic && !peopleCount && !showGallery)
            return;

        // Keep the original poses for shadow casters, trains and wire
        // fixtures. Compact the other instances per view, preserving order
        // and the six motion tags. No extra draw per gap in a row of cars.
        packedPoses.clear();
        packedPoses.reserve(size_t(count) * (paris ? 3 : 1));
        packedPoses.push_back(identity);
        for (const auto &group : data.groups)
            packedPoses.insert(packedPoses.end(), group.begin(), group.end());
        for (int i = 0; i < motion.size; ++i) {
            const auto &car = motion.cars[i];
            packedPoses[car.instance].axis.w = VehicleMotion::encode(i, car.brake);
        }
        if (paris && hasTraffic) {
            const Frustum views[]{railView(camera), railView(mirror)};
            for (int id = 0; id < 2 * ParisActivity::fixtures; ++id) {
                auto &m = fleet[id];
                if (!m.instances || isRail(id))
                    continue;
                for (int i = 0; i < 2; ++i) {
                    auto &span = m.visible[i];
                    span.first = Uint32(packedPoses.size());
                    for (Uint32 j = 0; j < m.instances; ++j) {
                        auto pose = packedPoses[m.firstInstance + j];
                        if (m.bounds.visible(views[i], pose))
                            packedPoses.push_back(pose);
                    }
                    span.count = Uint32(packedPoses.size()) - span.first;
                }
            }
        }
        peopleOffset = Uint32(packedPoses.size() * sizeof(Instance));
        const size_t peopleBytes = data.vertexCount() * sizeof(Vertex);
        vertices.update(device, copy, SDL_GPU_BUFFERUSAGE_VERTEX, peopleOffset + peopleBytes,
                        [&](Uint8 *dst) {
                            std::memcpy(dst, packedPoses.data(), peopleOffset);
                            if (peopleBytes)
                                data.writeVertices(dst + peopleOffset);
                        });
        if (peopleCount) {
            peopleIndices.update(device, copy, SDL_GPU_BUFFERUSAGE_INDEX, peopleCount * sizeof(unsigned),
                                 [&](Uint8 *dst) { data.writeIndices(dst); });
        }
    }
    void cast(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *dst, const M &vp, F eye, int side,
              auto drawCanopy) const {
        // Keep the static cascade cached. Only the current actor poses are
        // projected every frame. Always clear, including the last departure.
        SDL_GPUDepthStencilTargetInfo z{};
        z.texture = dst;
        z.clear_depth = 1.f;
        z.load_op = SDL_GPU_LOADOP_CLEAR;
        z.store_op = SDL_GPU_STOREOP_STORE;
        z.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        z.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, nullptr, 0, &z), "Ombres mobiles");
        const MovingShadowArea area(vp, eye, side);
        if (paris) {
            // Clip fragments, never the centre of a hull. The full boat
            // mesh stays in the animated stream even across this edge.
            SDL_Rect rect{area.lo.x, area.lo.y, area.hi.x - area.lo.x, area.hi.y - area.lo.y};
            SDL_SetGPUScissor(pass, &rect);
        }
        if (hasTraffic || peopleCount || showGallery) {
            SDL_BindGPUGraphicsPipeline(pass, caster);
            SDL_PushGPUVertexUniformData(cmd, 0, &vp, sizeof vp);
            drawMeshes(pass, paris ? area.culling : vp, true, false);
        }
        drawCanopy(pass);
        SDL_EndGPURenderPass(pass);
    }

    // Same indices and identity pose as the colour pass. The arches are
    // wholly above the river. Only the main view may use the boat because
    // the mirror clips submerged fragments. Depth omits emissive strips.
    void occludeWaterfront(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const M &vp,
                           bool mirror) const {
        auto valid = [&](ActorRange r) { return r.first < r.end && r.end <= peopleCount; };
        const bool boat = !mirror && valid(moored);
        if (!trainDepth || (!valid(vault) && !boat))
            return;
        SDL_BindGPUGraphicsPipeline(pass, trainDepth);
        SDL_PushGPUVertexUniformData(cmd, 0, &vp, sizeof vp);
        SDL_GPUBufferBinding poses{vertices.buffer, 0};
        SDL_BindGPUVertexBuffers(pass, 1, &poses, 1);
        bindMesh(pass, vertices.buffer, peopleOffset, peopleIndices.buffer);
        if (valid(vault))
            SDL_DrawGPUIndexedPrimitives(pass, vault.end - vault.first, 1, vault.first, 0, 0);
        if (boat)
            SDL_DrawGPUIndexedPrimitives(pass, moored.end - moored.first, 1, moored.first, 0, 0);
    }

    // At platform height a train can hide half the scene. Only the near
    // variants are fully opaque. Distant stock uses screen-door fading,
    // and contact shadows live in the separate CPU-animated mesh.
    void occludeTrains(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const M &vp) const {
        if (!trainDepth || !stats.trains)
            return;
        const auto view = railView(vp);
        bool bound = false;
        for (int id = 2 * ParisActivity::vehicles + 1; id < 2 * ParisActivity::streetside; id += 2) {
            if (!fleet[id].instances)
                continue;
            if (!bound) {
                SDL_BindGPUGraphicsPipeline(pass, trainDepth);
                SDL_PushGPUVertexUniformData(cmd, 0, &vp, sizeof vp);
                SDL_GPUBufferBinding poses{vertices.buffer, 0};
                SDL_BindGPUVertexBuffers(pass, 1, &poses, 1);
                bindMesh(pass, vehicles, 0, indices);
                bound = true;
            }
            drawVisible(pass, id, view);
        }
    }

    void draw(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const Scene &scene, bool mirror,
              const LightField &field, const LightMaps &maps, const M &culling) const {
        if (!hasTraffic && !peopleCount && !showGallery)
            return;
        Scene uniforms = scene;
        uniforms.options.y = mirror ? 1.f : 0.f;
        bind(cmd, pass, mirror && reflectedActor ? reflectedActor : actor, uniforms);
        SDL_GPUTextureSamplerBinding samplers[]{shadow, maps.detail, maps.bounce, maps.moving, maps.localLight, stoneMaps};
        SDL_PushGPUFragmentUniformData(cmd, 1, &field, sizeof field);
        SDL_BindGPUFragmentSamplers(pass, 0, samplers, std::size(samplers));
        // Respect the mirror scissor for CPU rejection only. The shader still uses the full VP.
        drawMeshes(pass, culling, false, !mirror && scene.effects.z > .5f, mirror);
    }

    // Keep the uploaded order. Adjacent visible cars still share one draw
    // and a train outside the camera can still appear in a different pass.
    void drawVisible(SDL_GPURenderPass *pass, int id, const Frustum &view) const {
        const auto &m = fleet[id];
        const auto &poses = worker.result.groups[id];
        Uint32 first = 0;
        for (Uint32 i = 0; i < m.instances; ++i) {
            if (m.bounds.visible(view, poses[i]))
                continue;
            if (first < i)
                SDL_DrawGPUIndexedPrimitives(pass, m.count, i - first, m.first, 0, m.firstInstance + first);
            first = i + 1;
        }
        if (first < m.instances)
            SDL_DrawGPUIndexedPrimitives(pass, m.count, m.instances - first, m.first, 0, m.firstInstance + first);
    }

    void drawMeshes(SDL_GPURenderPass *pass, const M &vp, bool shadowPass, bool temporal, bool mirror = false) const {
        SDL_GPUBufferBinding poses{vertices.buffer, 0};
        SDL_BindGPUVertexBuffers(pass, 1, &poses, 1);
        if (hasTraffic) {
            bindMesh(pass, vehicles, 0, indices);
            const auto view = railView(vp);
            bool opaque = false;
            for (int id = 0; id < modelCount; ++id) {
                const auto &m = fleet[id];
                // Only near road, rail and street furniture models cast detailed shadows.
                const bool rigid = id / 2 >= ParisActivity::vehicles && id / 2 < ParisActivity::fixtures;
                if (!m.instances || (shadowPass && (!(isRoad(id) || rigid) || id % 2 == 0)))
                    continue;
                // Blending the stationary depth tag would make benches and trains see-through.
                bool tagged = temporal && (isRoad(id) || rigid);
                if (tagged != opaque) {
                    opaque = tagged;
                    SDL_BindGPUGraphicsPipeline(pass, opaque ? road : actor);
                }
                // The solar pass has its own clip volume. Keep off-camera
                // casters that reach it, including parked cars and street furniture.
                if (isRail(id) || (paris && shadowPass))
                    drawVisible(pass, id, view);
                else if (paris && id < 2 * ParisActivity::fixtures) {
                    const auto &span = m.visible[mirror];
                    if (span.count)
                        SDL_DrawGPUIndexedPrimitives(pass, m.count, span.count, m.first, 0, span.first);
                } else
                    SDL_DrawGPUIndexedPrimitives(pass, m.count, m.instances, m.first, 0, m.firstInstance);
            }
            if (opaque && (peopleCount || showGallery))
                SDL_BindGPUGraphicsPipeline(pass, actor);
        }
        // Instance zero is the world-space identity, even with no traffic.
        // Reuse the same immutable index range in every view of the tunnel.
        if (showGallery) {
            if (!shadowPass && !mirror)
                ++galleryDraws;
            bindMesh(pass, vehicles, 0, indices);
            SDL_DrawGPUIndexedPrimitives(pass, gallery.indexCount, 1, gallery.firstIndex, 0, 0);
        }
        if (peopleCount) {
            bindMesh(pass, vertices.buffer, peopleOffset, peopleIndices.buffer);
            // The final layer consists only of translucent contact shadows.
            // Test them against shoes and tiling, without writing the fan's
            // silhouette into the depth or the temporal history of the floor.
            const Uint32 solid = peopleCount - contactCount;
            if (solid)
                SDL_DrawGPUIndexedPrimitives(pass, solid, 1, 0, 0, 0);
            if (contactCount && !shadowPass) {
                if (!mirror)
                    SDL_BindGPUGraphicsPipeline(pass, contact);
                SDL_DrawGPUIndexedPrimitives(pass, contactCount, 1, solid, 0, 0);
            }
        }
    }
    void simulateDrops(SDL_GPUCommandBuffer *cmd, const Scene &scene) const {
        if (!dropCount)
            return;
        struct alignas(16) Params {
            M vp;
            glm::vec4 eyeTime;
            glm::uvec4 forecast;
        } params{scene.vp, scene.eyeTime, {dropCount, scene.options.w > 0.f ? 1u : 0u, 0u, 0u}};
        static_assert(sizeof(Params) == 96);
        SDL_GPUStorageBufferReadWriteBinding buffers[2]{};
        buffers[0].buffer = dropPositions;
        buffers[0].cycle = true;
        buffers[1].buffer = dropCommand;
        auto *pass = requireGPU(SDL_BeginGPUComputePass(cmd, nullptr, 0, buffers, 2), "Calcul météo");
        SDL_BindGPUComputePipeline(pass, simulate);
        SDL_PushGPUComputeUniformData(cmd, 0, &params, sizeof(params));
        SDL_DispatchGPUCompute(pass, (dropCount + dropThreads - 1) / dropThreads, 1, 1);
        SDL_EndGPUComputePass(pass);
    }
    void precipitation(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const Scene &scene) const {
        if (!dropCount)
            return;
        bind(cmd, pass, fall, scene);
        SDL_BindGPUVertexSamplers(pass, 0, &shelter, 1);
        SDL_GPUBufferBinding drops{dropPositions, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &drops, 1);
        SDL_DrawGPUPrimitivesIndirect(pass, dropCommand, 0, 1);
    }

  private:
    // Only grow buffers at a new high-water mark. Cycling lets a later frame
    // fill its staging data while the GPU is still reading the previous one.
    struct Stream {
        SDL_GPUDevice *dev{};
        SDL_GPUTransferBuffer *staging{};
        SDL_GPUBuffer *buffer{};
        Uint32 capacity{};
        void release() {
            if (staging)
                SDL_ReleaseGPUTransferBuffer(dev, staging);
            if (buffer)
                SDL_ReleaseGPUBuffer(dev, buffer);
            staging = nullptr;
            buffer = nullptr;
            capacity = 0;
        }
        ~Stream() { release(); }

        template <class Writer>
        void update(SDL_GPUDevice *device, SDL_GPUCopyPass *copy, SDL_GPUBufferUsageFlags usage, size_t bytes,
                    Writer write) {
            if (bytes > capacity) {
                if (bytes > std::numeric_limits<Uint32>::max() / 2)
                    throw std::length_error("Animation trop volumineuse");
                release();
                dev = device;
                Uint32 size = 16384;
                while (size < bytes)
                    size *= 2;
                SDL_GPUTransferBufferCreateInfo t{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size, 0};
                SDL_GPUBufferCreateInfo b{usage, size, 0};
                staging = requireGPU(SDL_CreateGPUTransferBuffer(dev, &t), "Transfert des animations");
                buffer = requireGPU(SDL_CreateGPUBuffer(dev, &b), "Tampon des animations");
                capacity = size;
            }
            auto *p =
                requireGPU(SDL_MapGPUTransferBuffer(dev, staging, true), "Accès au tampon des animations");
            write(static_cast<Uint8 *>(p));
            SDL_UnmapGPUTransferBuffer(dev, staging);
            SDL_GPUTransferBufferLocation source{staging, 0};
            SDL_GPUBufferRegion dest{buffer, 0, Uint32(bytes)};
            SDL_UploadToGPUBuffer(copy, &source, &dest, true);
        }
    };
    std::vector<Instance> packedPoses;
    struct Batch {
        struct Range { Uint32 first{}, count{}; };
        Range visible[2];
        Uint32 first{}, count{}, firstInstance{}, instances{};
        RailBounds bounds;
    };
    static bool isRail(int id) {
        return id / 2 >= ParisActivity::vehicles && id / 2 < ParisActivity::streetside;
    }
    static bool isRoad(int id) {
        const int model = id / 2;
        return model < ParisActivity::paints ||
               (model >= ParisActivity::paints + 2 && model < ParisActivity::vehicles);
    }
    F eye{}, direction{};
    bool paris, alpine, hasTraffic = false, showGallery = false;
    quais_tuileries::Gallery gallery;
    SDL_GPUGraphicsPipeline *reflectedActor{}, *contact{};
    // Stream all CPU jobs straight into the transfer buffer, in draw
    // order, without concatenating the meshes on the frame thread.
    ParisWorker worker{true, false};
    SDL_GPUDevice *device{};
    SDL_GPUGraphicsPipeline *actor{}, *road{}, *fall{}, *caster{}, *trainDepth{};
    SDL_GPUBuffer *vehicles{}, *indices{};
    std::array<Batch, modelCount> fleet{};
    Stream vertices, peopleIndices;
    static constexpr Uint32 dropThreads = 64;
    SDL_GPUComputePipeline *simulate{};
    SDL_GPUBuffer *dropPositions{}, *dropCommand{};
    std::unique_ptr<Transfer> dropReset;
    Uint32 dropCount{}, peopleCount{}, peopleOffset{}, contactCount{};
    ActorRange vault{0, 0}, moored{0, 0};

    void buildFleet(SDL_GPUCopyPass *copy) {
        static_assert(sizeof(unsigned) == sizeof(Uint32));
        Mesh packed;
        for (int id = 0; id < modelCount; ++id) {
            auto m = ParisActivity::model(id);
            if (id < 2 * ParisActivity::fixtures && !m.v.empty())
                fleet[id].bounds = RailBounds(m);
            fleet[id].first = Uint32(packed.idx.size());
            fleet[id].count = Uint32(m.idx.size());
            const unsigned start = unsigned(packed.v.size());
            for (unsigned index : m.idx)
                packed.idx.push_back(start + index);
            packed.v.insert(packed.v.end(), m.v.begin(), m.v.end());
        }
        if (paris) {
            gallery.pack(packed);
            ++galleryUploads;
        }
        vehicles = upload(device, copy, packed.v.data(), packed.v.size() * sizeof(Vertex));
        indices = upload(device, copy, packed.idx.data(), packed.idx.size() * sizeof(unsigned),
                         SDL_GPU_BUFFERUSAGE_INDEX);
    }

    static void bindMesh(SDL_GPURenderPass *pass, SDL_GPUBuffer *vertices, Uint32 offset,
                         SDL_GPUBuffer *idx) {
        SDL_GPUBufferBinding v{vertices, offset}, i{idx, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &v, 1);
        SDL_BindGPUIndexBuffer(pass, &i, SDL_GPU_INDEXELEMENTSIZE_32BIT);
    }
    static void bind(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, SDL_GPUGraphicsPipeline *pipe,
                     const Scene &scene) {
        SDL_BindGPUGraphicsPipeline(pass, pipe);
        SDL_PushGPUVertexUniformData(cmd, 0, &scene, sizeof(scene));
        SDL_PushGPUFragmentUniformData(cmd, 0, &scene, sizeof(scene));
    }

    enum class Pass { Actor, Contact, Reflected, Shadow, TrainDepth, Opaque, Drops };
    SDL_GPUGraphicsPipeline *pipeline(SDL_GPUTextureFormat color, SDL_GPUTextureFormat depth,
                                      SDL_GPUSampleCount samples, Pass mode) const {
        const bool drops = mode == Pass::Drops, shadowPass = mode == Pass::Shadow;
        const bool depthOnly = shadowPass || mode == Pass::TrainDepth;
        const SDL_GPUVertexBufferDescription modelBindings[]{
            {0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
            {1, sizeof(Instance), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0}};
        const SDL_GPUVertexAttribute modelFields[]{
            {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, p)},
            {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, n)},
            {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, c)},
            {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, offsetof(Vertex, mat)},
            {4, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Instance, pivot)},
            {5, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Instance, axis)}};
        const SDL_GPUVertexBufferDescription fallBinding{0, sizeof(glm::vec4),
                                                         SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0};
        const SDL_GPUVertexAttribute fallField{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0};

        SDL_GPUColorTargetDescription out{};
        out.format = color;
        auto &blend = out.blend_state;
        blend.enable_blend = !depthOnly && mode != Pass::Opaque;
        blend.enable_color_write_mask = mode == Pass::TrainDepth;
        blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
        // Moving silhouettes must not reuse the previous frame in the TAA pass.
        // In the Paris mirror the same channel limits reflection displacement.
        // Keep the coverage of reflected boats instead of clamping the water
        // to a flat mirror. RGB blending and the main TAA mask stay unchanged.
        blend.src_alpha_blendfactor =
            mode == Pass::Reflected ? SDL_GPU_BLENDFACTOR_ONE : SDL_GPU_BLENDFACTOR_ZERO;
        blend.dst_alpha_blendfactor =
            mode == Pass::Contact ? SDL_GPU_BLENDFACTOR_ONE : SDL_GPU_BLENDFACTOR_ZERO;
        blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

        SDL_GPUGraphicsPipelineCreateInfo p{};
        if (!shadowPass) {
            p.target_info.color_target_descriptions = &out;
            p.target_info.num_color_targets = 1;
        }
        p.target_info.has_depth_stencil_target = true;
        p.target_info.depth_stencil_format = depth;
        p.rasterizer_state.enable_depth_clip = true;
        p.depth_stencil_state.enable_depth_test = true;
        p.depth_stencil_state.enable_depth_write = !drops && mode != Pass::Contact;
        p.depth_stencil_state.compare_op = shadowPass ? SDL_GPU_COMPAREOP_LESS_OR_EQUAL
                                                     : SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
        p.multisample_state.sample_count = samples;
        if (drops) {
            p.vertex_input_state = {&fallBinding, 1, &fallField, 1};
            p.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
        } else {
            p.vertex_input_state = {modelBindings, 2, modelFields, 6};
            p.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        }
        auto release = [this](SDL_GPUShader *s) { SDL_ReleaseGPUShader(device, s); };
        using Shader = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Shader vs(shader(device, depthOnly ? "actor_depth.vert" : drops ? "drops.vert" : "actor.vert",
                         drops ? 1 : 0), release);
        Shader fs(depthOnly ? shader(device, "depth.frag", 0, 0)
                             : shader(device, drops ? "drops.frag" : "actor.frag", drops ? 0 : 6,
                                      drops ? 1 : 2),
                  release);
        p.vertex_shader = vs.get();
        p.fragment_shader = fs.get();
        return requireGPU(createGraphicsPipeline(device, &p), "Dessin des animations");
    }
};
} // namespace ik::gpu
