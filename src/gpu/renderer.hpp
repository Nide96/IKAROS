#pragma once
#include "tuileries_space.hpp"
#include "gpu/device.hpp"
#include "gpu/pilot.hpp"
#include "rotor_wash.hpp"
#include "gpu/city.hpp"
#include "gpu/textures.hpp"
#include "gpu/facades.hpp"
#include "gpu/rivoli_materials.hpp"
#include "gpu/actors.hpp"
#include "gpu/airframe.hpp"
#include "gpu/trial_draw.hpp"
#include "gpu/lights.hpp"
#include "gpu/budget.hpp"
#include "gpu/frame_trace.hpp"
#include "gpu/hud.hpp"
#include "gpu/reflection.hpp"
#include "gpu/trees.hpp"
#include "gpu/temporal.hpp"
#include "gpu/cinema.hpp"
#include "gpu/alpine_scene.hpp"
#include "map_startup.hpp"
#include "startup_progress.hpp"
#include <bit>
#include <optional>

namespace ik::gpu {
// The texture path is identical on both cities, including one-layer fallback
// data for resources unused on a map. Both views use the same visible atlas.
class Renderer {
    SDL_GPUDevice *dev;
    const bool paris, alpine;
    Trees trees;
    std::optional<City> city;
    std::optional<AlpineScene> lake;
    std::optional<Shoreline> shoreline;
    std::optional<CityImages> images;
    std::optional<SpareDecoder> spareDecoder;
    Actors actors;
    Airframe drone;
    TrialDraw trialMarkers;
    ik::water::Wash rotor{};
    vegetation::Flow air{};
    Lights lights;
    Hud hud;
    SDL_GPUTextureFormat color;
    static constexpr auto depth = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    static constexpr auto rgba = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    static constexpr auto sampled = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    static constexpr auto target = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    static constexpr auto ztarget = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    SDL_GPUGraphicsPipeline *urban = nullptr, *glazing = nullptr, *solar = nullptr, *sky = nullptr, *river = nullptr;
    SDL_GPUGraphicsPipeline *mirrorCity = nullptr, *mirrorMask = nullptr, *lakeDepth = nullptr;
    SDL_GPUGraphicsPipeline *mirrorOpaque = nullptr;
    SDL_GPUGraphicsPipeline *opaque{}, *occluder{}, *trimColor{}, *trimDepth{}, *foliage{}, *treeDepth{};
    static constexpr unsigned citySamplers = 14;
    // Keep in sync with IK_SLOT in city.frag. No RoadGrid for the trim.
    static constexpr unsigned trimSlots[]{0, 4, 7, 8, 9, 10, 12, 13};
    SDL_GPUTextureSamplerBinding bindings[citySamplers]{}, cloud{};
    // Slot 13 borrows one ready 3D texture. Only the current map is loaded.
    std::array<SDL_GPUTexture *, std::size(local::volumes)> localTextures{};
    size_t localSize = 0;
    uint64_t localCount = 0;
    double localLoadMs = 0;
    bool bc7 = false, gallery = false;
    SDL_GPUSampler *reflectionSampler = nullptr;
    Cinema film;
    unsigned shadowSide = nearSide;
    std::array<SDL_GPUTexture *, 2> alternateNear{};
    struct Targets {
        Uint32 width = 0, height = 0;
        SDL_GPUTexture *msaa = nullptr, *z = nullptr, *mirror = nullptr, *resolved = nullptr;
        SDL_GPUTexture *contacts = nullptr, *bounce = nullptr;
        Temporal history;
    } native, reduced, turn, extreme;
    int sceneScale = 100, mirrorScale = 100;
    Targets &targetsFor(int percent) {
        // All Extreme profiles reuse the same storage. A size change
        // invalidates the temporal history before any new pixels are read.
        if (percent > 100)
            return extreme;
        return percent == 100 ? native : (percent == Budget::Resolution::reduced ? reduced : turn);
    }
    // Precaching uses separate texture arrays so pending uploads can
    // never replace a visible street or ortho tile before a boundary.
    SDL_GPUTexture *margin[2]{};
    std::optional<Transfer> spareUpload;
    F anchor{1e8f}, shadowSun{};
    F nearAnchor{1e8f}, nearSun{};
    LightField field;
    F2 cover{1e8f};
    bool bareCanopy = false;
    M sunVP{1};
    // Only scripted city flights may reserve a second solar map. It stores
    // static casters only. Wet-surface coverage always follows the live eye.
    SDL_GPUTexture *futureShadow = nullptr;
    F futureAnchor{}, futureSun{};
    bool futureBare = false, futureValid = false;


    SDL_GPUTexture *texture(SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage, Uint32 w, Uint32 h,
                            unsigned layers = 1, unsigned levels = 1,
                            SDL_GPUSampleCount count = SDL_GPU_SAMPLECOUNT_1) {
        SDL_GPUTextureCreateInfo info{};
        info.type = layers > 1 ? SDL_GPU_TEXTURETYPE_2D_ARRAY : SDL_GPU_TEXTURETYPE_2D;
        info.format = format;
        info.usage = usage;
        info.width = w;
        info.height = h;
        info.layer_count_or_depth = layers;
        info.num_levels = levels;
        info.sample_count = count;
        return requireGPU(SDL_CreateGPUTexture(dev, &info), "Texture de la ville");
    }
    SDL_GPUSampler *sampler(bool repeat, bool mip = false, bool compare = false, bool nearest = false) {
        SDL_GPUSamplerCreateInfo ci{};
        ci.min_filter = ci.mag_filter = nearest ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
        ci.address_mode_u = ci.address_mode_v =
            repeat ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        ci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        ci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
        ci.enable_compare = compare;
        ci.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        ci.max_lod = mip ? 15.f : 0.f;
        ci.enable_anisotropy = mip;
        ci.max_anisotropy = mip ? 4.f : 1.f;
        return requireGPU(SDL_CreateGPUSampler(dev, &ci), "Filtrage GPU");
    }
    void pixels(SDL_GPUCopyPass *copy, SDL_GPUTexture *dest, Uint32 x, Uint32 y, Uint32 w, Uint32 h,
                unsigned layers, const uint8_t *src) {
        size_t pitch = size_t(w) * h * 4;
        Transfer transfer(dev, pitch * layers, src);
        for (unsigned i = 0; i < layers; ++i) {
            SDL_GPUTextureTransferInfo source{transfer.buffer, Uint32(i * pitch), w, h};
            SDL_GPUTextureRegion to{dest, 0, i, x, y, 0, w, h, 1};
            SDL_UploadToGPUTexture(copy, &source, &to, false);
        }
    }

    void stageSpare(SDL_GPUCommandBuffer *cmd, const CityImages::SpareTile &tile) {
        const Uint32 side = tile.side();
        auto *&cache = margin[tile.binding - 2];
        if (!cache)
            cache = texture(rgba, sampled, side, side,
                            tile.binding == 2 ? TileMargin<4>::capacity
                            : paris           ? TileMargin<8>::capacity
                                              : TileMargin<4, 2>::capacity);
        if (!spareUpload) {
            const size_t maxSide = paris ? AerialMap::side : StreetMap::side;
            spareUpload.emplace(dev, maxSide * maxSide * 4, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
        }
        const auto *pixels = spareDecoder->take();
        auto *buffer = spareUpload->buffer;
        auto *ptr = requireGPU(SDL_MapGPUTransferBuffer(dev, buffer, true), "Réserve de textures");
        std::memcpy(ptr, pixels, size_t(side) * side * 4);
        SDL_UnmapGPUTransferBuffer(dev, buffer);
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Préchargement des textures");
        SDL_GPUTextureTransferInfo source{buffer, 0, side, side};
        SDL_GPUTextureRegion to{cache, 0, Uint32(tile.layer), 0, 0, 0, side, side, 1};
        SDL_UploadToGPUTexture(copy, &source, &to, false);
        SDL_EndGPUCopyPass(copy);
        ++tiles.staged;
    }

    void loadLocal(SDL_GPUCopyPass *copy, uint32_t map, const std::filesystem::path &dir) {
        const auto start = std::chrono::steady_clock::now();
        auto upload = [&](Uint32 w, Uint32 h, Uint32 d, const uint8_t *src) {
            SDL_GPUTextureCreateInfo ci{};
            ci.type = SDL_GPU_TEXTURETYPE_3D;
            ci.format = rgba;
            ci.usage = sampled;
            ci.width = w;
            ci.height = h;
            ci.layer_count_or_depth = d;
            ci.num_levels = 1;
            ci.sample_count = SDL_GPU_SAMPLECOUNT_1;
            auto *t = SDL_CreateGPUTexture(dev, &ci);
            if (t) {
                Transfer transfer(dev, size_t(w) * h * d * 4, src);
                SDL_GPUTextureTransferInfo source{transfer.buffer, 0, w, h};
                SDL_GPUTextureRegion to{t, 0, 0, 0, 0, 0, w, h, d};
                SDL_UploadToGPUTexture(copy, &source, &to, false);
            }
            return t;
        };
        auto &slot = bindings[13];
        slot.sampler = sampler(false);
        for (size_t i = 0; i < localTextures.size(); ++i) {
            const auto &v = local::volumes[i];
            if (v.map != map)
                continue;
            auto data = local::read(dir / (std::string(v.name) + ".ikz"), v);
            if (!data.empty() && (localTextures[i] = upload(v.nx, v.nz, 6 * v.ny, data.data()))) {
                slot.texture = localTextures[i];
                localSize += data.size();
            }
        }
        if (!slot.texture) {
            // SDL requires a valid binding even when the branch is disabled.
            constexpr uint8_t neutral[]{0, 0, 0, 255};
            slot.texture = requireGPU(upload(1, 1, 1, neutral), "Texture de lumière neutre");
        }
        localLoadMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    }
    void selectLocal(F eye) {
        field.origin.w = 0.f;
        for (size_t i = 0; i < localTextures.size(); ++i)
            if (localTextures[i] && field.select(local::volumes[i], eye)) {
                bindings[13].texture = localTextures[i];
                ++localCount;
                break;
            }
    }

    // Both texture arrays include their entire mip chain. Read the cache
    // directly into staging memory, then upload one contiguous mip at a time.
    bool loadArray(SDL_GPUCopyPass *copy, int index, const char *file, SDL_GPUTextureFormat format,
                   unsigned side, unsigned layers, unsigned levels, unsigned stride, auto offset, auto load) {
        if (!paris || !SDL_GPUTextureSupportsFormat(dev, format, SDL_GPU_TEXTURETYPE_2D_ARRAY, sampled))
            return false;
        auto path = std::filesystem::path(SDL_GetBasePath()) / "gpu" / file;
        if (!std::filesystem::is_regular_file(path))
            return false;
        const auto size = stride * layers;
        Transfer data(dev, size, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
        auto ptr = static_cast<uint8_t *>(SDL_MapGPUTransferBuffer(dev, data.buffer, false));
        if (!ptr)
            return false;
        bool ok;
        try {
            ok = load(path, {ptr, size});
        } catch (...) {
            SDL_UnmapGPUTransferBuffer(dev, data.buffer);
            throw;
        }
        SDL_UnmapGPUTransferBuffer(dev, data.buffer);
        if (!ok)
            return false;
        auto &b = bindings[index];
        b = {texture(format, sampled, side, side, layers, levels), sampler(index == 12, true)};
        for (unsigned i = 0; i < layers; ++i)
            for (unsigned level = 0; level < levels; ++level) {
                SDL_GPUTextureTransferInfo from{data.buffer, i * stride + offset(level), 0, 0};
                auto w = side >> level;
                SDL_GPUTextureRegion to{b.texture, level, i, 0, 0, 0, w, w, 1};
                SDL_UploadToGPUTexture(copy, &from, &to, false);
            }
        return true;
    }

    enum class Pass { Opaque, Cutout, Glazing, Mirror, DepthMask, Occluders, Sky, Water, Depth, Canopy, CanopyDepth };
    SDL_GPUGraphicsPipeline *pipeline(Pass mode, const char *vert, const char *frag, int samplers,
                                      bool instanced = false, bool trim = false) {
        const bool onlyDepth = mode == Pass::Depth || mode == Pass::CanopyDepth;
        const bool positionOnly = mode == Pass::Depth || mode == Pass::Occluders;
        const bool cityMaterial = mode == Pass::Opaque || mode == Pass::Cutout ||
                                  mode == Pass::Glazing || mode == Pass::Mirror;
        SDL_GPUGraphicsPipelineCreateInfo ci{};
        SDL_GPUColorTargetDescription attachment{};
        attachment.format = color;
        if (!onlyDepth) {
            ci.target_info.num_color_targets = 1;
            ci.target_info.color_target_descriptions = &attachment;
            if (mode == Pass::Occluders || mode == Pass::DepthMask)
                attachment.blend_state.enable_color_write_mask = true;
        }
        ci.target_info.has_depth_stencil_target = true;
        ci.depth_stencil_state.enable_depth_test = true;
        ci.target_info.depth_stencil_format = depth;
        ci.depth_stencil_state.enable_depth_write = mode != Pass::Sky && mode != Pass::Glazing;
        if (mode == Pass::Glazing) {
            // Blend in the existing colour target. Alpha is the logarithmic
            // depth of the background for TAA, including the sky sentinel.
            auto &blend = attachment.blend_state;
            blend.enable_blend = true;
            blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
            blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
            blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        }
        ci.depth_stencil_state.compare_op =
            onlyDepth ? SDL_GPU_COMPAREOP_LESS_OR_EQUAL : SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
        ci.rasterizer_state.enable_depth_clip = true;
        if (trim) {
            ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
            ci.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        }
        ci.multisample_state.sample_count = onlyDepth ? SDL_GPU_SAMPLECOUNT_1 : samples;
        // Cutouts write the sample mask explicitly. Their alpha holds depth
        // for reprojection, or projected height in the reflection.
        ci.multisample_state.enable_alpha_to_coverage = false;
        ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        SDL_GPUVertexBufferDescription layout[]{
            {0, sizeof(QuayVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
            {1, sizeof(forest::DrawInstance), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0}};
        SDL_GPUVertexAttribute attrs[] = {
            {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(QuayVertex, p)},
            {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_BYTE4_NORM, offsetof(QuayVertex, n)},
            {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(QuayVertex, rgb)},
            {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_HALF2, offsetof(QuayVertex, uv)},
            {4, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0},
            {5, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16},
            {6, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, 32}};
        if (positionOnly && instanced) {
            attrs[1] = attrs[4];
            attrs[2] = attrs[5];
        }
        if (positionOnly || cityMaterial || instanced)
            ci.vertex_input_state = {layout, instanced ? 2u : 1u, attrs,
                                     (positionOnly ? 1u : 4u) + (instanced ? (onlyDepth ? 2u : 3u) : 0u)};
        ci.vertex_shader = shader(dev, vert);
        try {
            const bool noUniforms = positionOnly || mode == Pass::DepthMask;
            ci.fragment_shader = shader(dev, frag, samplers, noUniforms ? 0 : cityMaterial ? 2 : 1,
                                        cityMaterial && !trim ? 1 : 0);
        } catch (...) {
            SDL_ReleaseGPUShader(dev, ci.vertex_shader);
            throw;
        }
        auto *pipe = createGraphicsPipeline(dev, &ci);
        SDL_ReleaseGPUShader(dev, ci.vertex_shader);
        SDL_ReleaseGPUShader(dev, ci.fragment_shader);
        return requireGPU(pipe, frag);
    }
    void shadeTrees(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const M &vp,
                    const Scene *frame = nullptr) {
        SDL_BindGPUGraphicsPipeline(pass, treeDepth);
        PlantScene plants{};
        if (frame)
            plants = {*frame, air};
        else
            plants.scene.options.x = -1.f; // static horizon, shelter or cached close layer
        plants.scene.vp = vp;
        SDL_PushGPUVertexUniformData(cmd, 0, &plants, sizeof plants);
        const glm::vec4 season(bareCanopy ? 0.f : 1.f);
        SDL_PushGPUFragmentUniformData(cmd, 0, &season, sizeof(season));
        SDL_BindGPUFragmentSamplers(pass, 0, &bindings[4], 1);
        trees.draw(pass, frame != nullptr);
    }
    void depthPass(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *dst, const M &vp, F eye) {
        // Bare twigs cast solar shadows, but pass snow. Treating every
        // branch as a solid roof punched square holes in snow on the ground.
        const bool includeTrees = trees.enabled && !(bareCanopy && dst == bindings[7].texture);
        if (includeTrees)
            trees.cull(cmd, vp, eye, false, true, 0.f, budget.cinematic() && dst == bindings[8].texture);
        SDL_GPUDepthStencilTargetInfo attachment{};
        attachment.texture = dst;
        attachment.clear_depth = 1.f;
        attachment.load_op = SDL_GPU_LOADOP_CLEAR;
        attachment.store_op = SDL_GPU_STOREOP_STORE;
        attachment.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        attachment.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, nullptr, 0, &attachment), "Ombres");
        if (alpine)
            lake->drawDepth(cmd, pass, vp);
        else {
            SDL_BindGPUGraphicsPipeline(pass, solar);
            SDL_PushGPUVertexUniformData(cmd, 0, &vp, sizeof(vp));
            city->draw(pass, vp, eye, dst == futureShadow ? City::Draw::FutureShadow : City::Draw::Shadow);
        }
        if (includeTrees)
            shadeTrees(cmd, pass, vp);
        SDL_EndGPURenderPass(pass);
    }
    void shadows(SDL_GPUCommandBuffer *cmd, F eye, F sun, bool rainy, const std::optional<F> &cut) {
        // Fixed light space at rest, including constant texel phase on recenter.
        // Refresh both maps once on entering or leaving the bare phase.
        // Never redraw the entire shadow atlas on each weather tick.
        if (paris && trees.enabled && bareCanopy != (climate.y >= .55f)) {
            bareCanopy = climate.y >= .55f;
            cover = F2(1e8f);
            nearAnchor = anchor = F(1e8f);
        }
        bool refresh = glm::distance(eye, anchor) > 72.f || glm::distance(shadowSun, sun) > .001f;
        if (futureValid && (futureSun != sun || futureBare != bareCanopy))
            futureValid = false;
        if (refresh) {
            // The first pose after a cut can be a few metres past the key.
            bool reuse = futureValid && glm::distance(eye, futureAnchor) < 24.f;
            anchor = reuse ? futureAnchor : eye;
            shadowSun = sun;
            sunVP = solarMatrix(anchor, sun);
            if (reuse) {
                std::swap(bindings[0].texture, futureShadow);
                actors.shadow = bindings[0];
                futureValid = false;
                tiles.shadowReused = true;
            } else
                depthPass(cmd, bindings[0].texture, sunVP, eye);
        }
        // A 96 m footprint at 6.25 cm per texel. The blend ends at 32 m,
        // inside the footprint even on the last frame before recentering.
        const bool closeRefresh = updateNearShadow(glm::distance(eye, nearAnchor), nearSun != sun,
                                                   refresh && !tiles.shadowReused);
        if (closeRefresh) {
            nearAnchor = eye;
            nearSun = sun;
            field.closeVP = solarMatrix(eye, sun, nearRadius, shadowSide);
            depthPass(cmd, bindings[8].texture, field.closeVP, eye);
            tiles.nearUpdated = true;
        }
        if (!cut || *cut != futureAnchor)
            futureValid = false;
        // Don't double a shadow refresh or compete with a burst of uploads.
        if (medium && cut && !futureValid && !refresh && !closeRefresh && budget.cost > 0 && budget.cost < 13.8f &&
            !tiles.uploaded && !tiles.reused && !tiles.directBlocks && city->shadowReady(*cut)) {
            if (!futureShadow)
                futureShadow = texture(depth, ztarget | sampled, 3072, 3072);
            futureAnchor = *cut;
            futureSun = sun;
            futureBare = bareCanopy;
            depthPass(cmd, futureShadow, solarMatrix(*cut, sun), *cut);
            futureValid = true;
            tiles.shadowStaged = true;
        }
        if (!rainy)
            cover = F2(1e8f);
        if (rainy && glm::distance(cover, F2(eye.x, eye.z)) > 18.f) {
            cover = glm::floor(F2(eye.x, eye.z) * .25f) * 4.f;
            F at(cover.x, 0, cover.y);
            M top = glm::orthoRH_ZO(-40.f, 40.f, -40.f, 40.f, 0.f, 544.f) *
                    glm::lookAt(at + F(0, 512, 0), at, F(0, 0, -1));
            depthPass(cmd, bindings[7].texture, top, eye);
        }
    }
    void dropTargets(Targets &frame) {
        for (auto **t : {&frame.mirror, &frame.msaa, &frame.z, &frame.resolved, &frame.contacts, &frame.bounce})
            if (*t) {
                SDL_ReleaseGPUTexture(dev, *t);
                *t = nullptr;
            }
        frame.width = frame.height = 0;
        frame.history.invalidate();
    }
    void resize(Targets &frame, Uint32 w, Uint32 h) {
        if (w == frame.width && h == frame.height)
            return;
        dropTargets(frame);
        frame.width = w;
        frame.height = h;
        if (samples != SDL_GPU_SAMPLECOUNT_1)
            frame.msaa = texture(color, target, w, h, 1, 1, samples);
        frame.z = texture(depth, budget.cinematic() ? ztarget | sampled : ztarget, w, h, 1, 1, samples);
        const unsigned levels = std::min<unsigned>(ReflectionBand::levels, std::bit_width(std::max(w, h)));
        frame.mirror = texture(color, target | sampled, w, h, 1, levels);
    }
    void view(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *dst, const Scene &s, const Pilot &p,
              const Targets &frame, bool reflection, ReflectionBand band = {},
              const ReflectionMask *mask = nullptr, const DistantWater &water = {}) {
        const M culling = reflection ? band.frustum(s.vp, frame.height) : s.vp;
        const F eye = F(s.eyeTime);
        if (!insideGallery)
            trees.cull(cmd, culling, eye, reflection, false, budget.sweep);
        auto *msaa = frame.msaa;
        SDL_GPUColorTargetInfo surface{};
        surface.texture = msaa ? msaa : dst;
        surface.load_op = SDL_GPU_LOADOP_DONT_CARE;
        surface.store_op = msaa ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_STORE;
        if (msaa)
            surface.resolve_texture = dst;
        SDL_GPUDepthStencilTargetInfo depthInfo{};
        depthInfo.texture = frame.z;
        depthInfo.clear_depth = 0;
        depthInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        depthInfo.store_op = budget.cinematic() && !reflection ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
        depthInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depthInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, &surface, 1, &depthInfo), "Vue de la ville");
        if (reflection) {
            SDL_Rect rect{0, band.start, int(frame.width), band.end - band.start};
            SDL_SetGPUScissor(pass, &rect);
        }
        // A City::draw batch only changes geometry bindings. Consecutive
        // material switches use the same camera and light uniforms, even
        // when they require different sampler layouts. Always push anew
        // after another pass, the water, the sky or the drone.
        auto bindCity = [&](SDL_GPUGraphicsPipeline *pipe, bool first = true) {
            SDL_BindGPUGraphicsPipeline(pass, pipe);
            if (first) {
                SDL_PushGPUVertexUniformData(cmd, 0, &s, sizeof s);
                SDL_PushGPUFragmentUniformData(cmd, 0, &s, sizeof s);
                SDL_PushGPUFragmentUniformData(cmd, 1, &field, sizeof field);
            }
            if (pipe == trimColor) {
                SDL_GPUTextureSamplerBinding subset[std::size(trimSlots)];
                for (unsigned i = 0; i < std::size(trimSlots); ++i)
                    subset[i] = bindings[trimSlots[i]];
                SDL_BindGPUFragmentSamplers(pass, 0, subset, std::size(trimSlots));
            } else {
                SDL_BindGPUFragmentSamplers(pass, 0, bindings, citySamplers);
                lights.bind(pass);
            }
        };
        // The lake covers the valley bottom. Reuse the final water vertex
        // shader and depth test to skip shading the invisible terrain below.
        if (!reflection && lakeDepth) {
            SDL_BindGPUGraphicsPipeline(pass, lakeDepth);
            SDL_PushGPUVertexUniformData(cmd, 0, &s, sizeof s);
            SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        }
        if (mask) {
            SDL_BindGPUGraphicsPipeline(pass, mirrorMask);
            SDL_PushGPUVertexUniformData(cmd, 0, mask->kept.data(), sizeof(mask->kept));
            SDL_DrawGPUPrimitives(pass, 6, ReflectionMask::cols * ReflectionMask::rows, 0, 0);
        }
        const PlantScene plants{s, air};
        const LightMaps maps{bindings[8], bindings[9], bindings[10], bindings[13]};
        if (alpine)
            lake->draw(cmd, pass, plants, bindings[0], bindings[4], field, maps);
        else if (reflection) {
            if (paris && budget.cinematic() && band.end - band.start >= int(frame.height / 4)) {
                SDL_BindGPUGraphicsPipeline(pass, occluder);
                SDL_PushGPUVertexUniformData(cmd, 0, &s.vp, sizeof(s.vp));
                city->drawMirrorOccluders(pass, culling, eye, water);
                actors.occludeVault(cmd, pass, s.vp);
            }
            bindCity(mirrorCity);
            auto select = [&](bool elevated) { bindCity(elevated ? mirrorOpaque : mirrorCity, false); };
            city->draw(pass, culling, eye, City::Draw::Mirror, budget.sweep, water, select);
        } else {
            // Write the nearest building and road depths before invoking
            // any surface shader. Same view and sample positions, no proxies.
            SDL_BindGPUGraphicsPipeline(pass, occluder);
            SDL_PushGPUVertexUniformData(cmd, 0, &s.vp, sizeof(s.vp));
            city->draw(pass, culling, eye, City::Draw::Occluders, 0.f, {}, [&](bool trim) {
                SDL_BindGPUGraphicsPipeline(pass, trim ? trimDepth : occluder);
            });
            actors.occludeTrains(cmd, pass, s.vp);
            actors.occludeVault(cmd, pass, s.vp);
            bindCity(opaque);
            city->draw(pass, culling, eye, City::Draw::Opaque, budget.sweep, {},
                       [&](bool trim) { bindCity(trim ? trimColor : opaque, false); });
            if (paris) {
                bindCity(urban, false);
                city->draw(pass, culling, eye, City::Draw::Cutout);
            }
        }
        if (trees.enabled && !insideGallery) {
            SDL_GPUTextureSamplerBinding leaves[]{bindings[0], bindings[4]};
            SDL_BindGPUGraphicsPipeline(pass, foliage);
            SDL_PushGPUVertexUniformData(cmd, 0, &plants, sizeof plants);
            SDL_PushGPUFragmentUniformData(cmd, 0, &s, sizeof s);
            SDL_BindGPUFragmentSamplers(pass, 0, leaves, 2);
            trees.draw(pass);
        }
        if (!alpine)
            actors.draw(cmd, pass, s, reflection, field, maps, culling);
        if (!reflection && !insideGallery) {
            SDL_GPUTextureSamplerBinding water[] = {{targetsFor(mirrorScale).mirror, reflectionSampler},
                                                    bindings[0]};
            struct {
                Scene scene;
                std::array<glm::vec4, 4> wakes;
                ik::water::Wash wash;
                glm::vec4 velocityViewport;
                glm::vec4 exposure;
            } data{s, actors.wakes, rotor, {p.f.a.v.x, p.f.a.v.z, frame.width, frame.height},
                   {budget.cinematic() ? 1.f / 48.f : 1.f / 60.f, budget.cinematic() ? 1.f : 0.f,
                    sceneScale * .01f, 0.f}};
            static_assert(sizeof(data) == sizeof(Scene) + 8 * sizeof(glm::vec4));
            SDL_BindGPUGraphicsPipeline(pass, river);
            SDL_PushGPUVertexUniformData(cmd, 0, &s, sizeof s);
            SDL_PushGPUFragmentUniformData(cmd, 0, &data, sizeof data);
            SDL_BindGPUFragmentSamplers(pass, 0, water, 2);
            SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        }
        // Render the sky at the far clip plane after opaque geometry.
        M unproject = glm::inverse(glm::translate(s.vp, F(s.eyeTime)));
        SDL_BindGPUGraphicsPipeline(pass, sky);
        SDL_PushGPUVertexUniformData(cmd, 0, &unproject, sizeof unproject);
        SDL_PushGPUFragmentUniformData(cmd, 0, &s, sizeof s);
        SDL_BindGPUFragmentSamplers(pass, 0, &cloud, 1);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        if (p.external() && (!reflection || p.body.p.y < 55.))
            drone.draw(cmd, pass, s, bindings[0], p.body, float(p.f.c.arm));
        if (p.f.rush.active)
            trialMarkers.draw(cmd, pass, s, p.f.rush, reflection ? std::nullopt : p.ghostPose(),
                              float(p.f.c.arm));
        if (!reflection && !insideGallery && glazing && city->hasPanes()) {
            bindCity(glazing);
            city->drawPanes(pass);
        }
        // Translucent chimney smoke needs the complete sky and lake behind it.
        if (alpine)
            actors.draw(cmd, pass, s, reflection, field, maps, culling);
        if (!reflection && !insideGallery)
            actors.precipitation(cmd, pass, s);
        SDL_EndGPURenderPass(pass);
    }

  public:
    bool taa = false, medium = false;
    void tourTitle(const char *place, int number, int count, bool paused) {
        hud.tour = {place, number, count, paused};
    }
    bool adaptivePitch = true;
    bool adaptiveDetail = true, radial = false;
    int mirrorRows = 0;
    bool insideGallery = false, tunnelCulling = true;
    SDL_GPUTexture *temporalImage() { return targetsFor(sceneScale).history.latest(); }
    void referencePanes(bool legacy) { city->referencePanes = legacy; }
    void referenceReflection(bool enable) { radial = enable; }
    surfaces::Audit surfaceAudit() const { return alpine ? lake->audit : city->audit; }
    bool compressedFacades() const { return bc7; }
    unsigned galleryBytes() const { return gallery ? rivoli::size : 0; }
    size_t localBytes() const { return localSize; }
    uint64_t localFrames() const { return localCount; }
    double localStartupMs() const { return localLoadMs; }
    std::string localZones() const {
        std::string zones;
        for (size_t i = 0; i < localTextures.size(); ++i)
            if (localTextures[i]) {
                if (!zones.empty())
                    zones += ",";
                zones += local::volumes[i].name;
            }
        return zones.empty() ? "none" : zones;
    }
    size_t cachedBlocks() const { return city ? city->cachedBlocks() : 0; }
    uint64_t trimTriangles() const { return city ? city->trimTriangles() : 0; }
    size_t reliefBlocks() const { return city ? city->reliefBlocks() : 0; }
    uint64_t reliefSavings() const { return city ? city->reliefSavings() : 0; }
    unsigned reorderedBlocks() const { return city ? city->reordered : 0; }
    unsigned parallelFrames() const { return alpine ? lake->hits() : city->concurrent; }
    unsigned terrainRequests() const { return alpine ? lake->requests() : 0; }
    unsigned mirrorSamples() const { return 1u << samples; }
    unsigned galleryUploads() const { return actors.galleryUploads; }
    unsigned galleryDraws() const { return actors.galleryDraws; }
    ParisActivity::Stats activity() const { return actors.stats; }
    float washIntensity() const { return rotor.jet.w; }
    Budget budget;
    F2 climate{};
    struct TileStats {
        unsigned uploaded = 0, reused = 0, staged = 0;
        unsigned directBlocks = 0, stagedBlocks = 0;
        bool shadowStaged = false, shadowReused = false, nearUpdated = false;
    } tiles;
    bool treeCompute() const { return trees.enabled; }
    uint64_t temporalCount() const {
        return native.history.accumulated + reduced.history.accumulated + turn.history.accumulated + extreme.history.accumulated;
    }
    // The budget is updated after presenting. Report the sizes just drawn.
    int renderPercent() const { return sceneScale; }
    int reflectionPercent() const { return mirrorScale; }
    unsigned activeShadowSide() const { return shadowSide; }
    std::array<unsigned,4> activeExtents() {
        const auto &a=targetsFor(sceneScale), &b=targetsFor(mirrorScale);
        return {a.width,a.height,b.width,b.height};
    }
    SDL_GPUSampleCount samples;
    Renderer(SDL_GPUDevice *device, bool isParis, SDL_GPUTextureFormat format, bool eco,
             bool isAlpine = false)
        : dev(device), paris(isParis), alpine(isAlpine), trees(paris, alpine), actors(paris, alpine),
          color(format) {
        samples = !eco && SDL_GPUTextureSupportsSampleCount(dev, color, SDL_GPU_SAMPLECOUNT_4) &&
                          SDL_GPUTextureSupportsSampleCount(dev, depth, SDL_GPU_SAMPLECOUNT_4)
                      ? SDL_GPU_SAMPLECOUNT_4
                      : SDL_GPU_SAMPLECOUNT_1;
    }
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;
    ~Renderer() {
        SDL_WaitForGPUIdle(dev);
        dropTargets(native);
        dropTargets(reduced);
        dropTargets(turn);
        dropTargets(extreme);
        for (auto *pipe :
             {urban, glazing, mirrorCity, mirrorOpaque, mirrorMask, lakeDepth, solar, river, sky, opaque, occluder, trimColor, trimDepth,
              foliage, treeDepth})
            if (pipe)
                SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        if (futureShadow)
            SDL_ReleaseGPUTexture(dev, futureShadow);
        for (auto *map : alternateNear)
            if (map)
                SDL_ReleaseGPUTexture(dev, map);
        for (auto *t : margin)
            if (t)
                SDL_ReleaseGPUTexture(dev, t);
        if (localSize)
            bindings[13].texture = nullptr; // a borrowed texture, unlike the 1x1 fallback
        for (auto *t : localTextures)
            if (t)
                SDL_ReleaseGPUTexture(dev, t);
        for (auto &b : bindings) {
            if (b.texture)
                SDL_ReleaseGPUTexture(dev, b.texture);
            if (b.sampler)
                SDL_ReleaseGPUSampler(dev, b.sampler);
        }
        if (cloud.texture)
            SDL_ReleaseGPUTexture(dev, cloud.texture);
        if (cloud.sampler)
            SDL_ReleaseGPUSampler(dev, cloud.sampler);
        if (reflectionSampler)
            SDL_ReleaseGPUSampler(dev, reflectionSampler);
    }
    std::vector<uint8_t> skyPixels(int width, int height) const {
        // The lake has no city atlas. Sample noise on a circle so the clouds
        // meet at the azimuth seam and drift continuously across the sky.
        std::vector<uint8_t> bytes(width * height * 4, 255);
        if (alpine) {
            for (int x = 0; x < width; ++x) {
                double a = 2. * pi * x / width;
                for (int y = 0; y < height; ++y) {
                    double r = (y + .5) * 5. / height;
                    double n = 0.;
                    for (int k = 1; k <= 32; k *= 2)
                        n += noise(k * r * cos(a), k * r * sin(a)) * .5 / k;
                    auto *dst = bytes.data() + 4 * (y * width + x);
                    double w = sm(.42, .73, n);
                    dst[0] = Uint8(113 + 97 * w);
                    dst[1] = Uint8(125 + 55 * w);
                    dst[2] = Uint8(137 + 10 * w);
                }
            }
        } else {
            auto &skyData = perthMap(paris).sky;
            for (size_t i = 0; i < skyData.size() / 3; i++)
                std::memcpy(&bytes[4 * i], &skyData[3 * i], 3);
        }
        return bytes;
    }

    void init() {
        // The command stream and every device upload stay on this thread.
        // CPU jobs write disjoint storage and are joined before its first use.
        const unsigned lanes = map_startup::lanes();
        const auto root = std::filesystem::path(SDL_GetBasePath()) / "gpu";
        std::optional<SurfaceMaps> material;
        std::optional<CityImages::ParisDetails> details;
        std::optional<forest::Forest> forestData;
        const int width = alpine ? 1024 : 2048, height = width / 4;
        std::vector<uint8_t> bytes;
        std::vector<QuayVertex> core;
        panorama::Mesh background;
        Mesh terrain;
        startup::signal(startup::Stage::Map);
        map_startup::Task mapJob(lanes >= 2, [&] {
            if (alpine) {
                lake.emplace();
                terrain = lake->buildTerrain();
            } else {
                city.emplace(paris, trees.enabled, root / "paris.iko");
                map_startup::Task meshJob(lanes >= 4, [&] { core = city->buildCore(); });
                map_startup::Task groveJob(trees.enabled && lanes >= 5, [&] {
                    if (trees.enabled)
                        forestData.emplace(trees.buildForest());
                });
                shoreline.emplace(perthMap(paris));
                bytes = skyPixels(width, height);
                images.emplace(paris);
                spareDecoder.emplace(*images, lanes >= 4);
                meshJob.wait();
                groveJob.wait();
            }
        });
        map_startup::Task materialJob(lanes >= 3, [&] {
            if (!alpine) {
                material.emplace(CityImages::materials());
            } else {
                auto &maps = material.emplace();
                if (trees.enabled) {
                    constexpr int stride = 4 * SurfaceMaps::pixels;
                    static_assert(2 * SurfaceMaps::layers == 16);
                    maps.data.resize((16 + spruce::needleLayers) * stride);
                    spruce::needles(maps.data.data() + 16 * stride, maps.side);
                }
            }
        });
        map_startup::Task horizonJob((paris || alpine) && lanes >= 4, [&] {
            if (paris) {
                background = panorama::load();
                details.emplace();
            } else if (alpine) {
                bytes = skyPixels(width, height);
                if (trees.enabled)
                    forestData.emplace(trees.buildForest());
            }
        });
        startup::signal(startup::Stage::Pipelines);
        if (paris || alpine)
            mirrorMask = pipeline(Pass::DepthMask, "reflection_mask.vert", "depth.frag", 0);
        if (alpine) {
            lakeDepth = pipeline(Pass::DepthMask, "river.vert", "depth.frag", 0);
        } else {
            if (paris) {
                trimColor = pipeline(Pass::Opaque, "city.vert", "trim.frag", std::size(trimSlots), false, true);
                trimDepth = pipeline(Pass::Occluders, "depth.vert", "depth.frag", 0, false, true);
                glazing = pipeline(Pass::Glazing, "city.vert", "glazing.frag", citySamplers);
                urban = pipeline(Pass::Cutout, "city.vert", "city.frag", citySamplers);
                mirrorOpaque = pipeline(Pass::Mirror, "city.vert", "reflected.frag", citySamplers);
            }
            // Mirror alpha stores the projected height above the water, so it
            // must not be interpreted as multisample coverage.
            mirrorCity = pipeline(Pass::Mirror, "city.vert", "city.frag", citySamplers);
            opaque = pipeline(Pass::Opaque, "city.vert", "opaque.frag", citySamplers);
            occluder = pipeline(Pass::Occluders, "depth.vert", "depth.frag", 0);
            solar = pipeline(Pass::Depth, "depth.vert", "depth.frag", 0);
        }
        if (trees.enabled && alpine) {
            foliage = pipeline(Pass::Canopy, "spruce.vert", "spruce.frag", 2, true);
            treeDepth = pipeline(Pass::CanopyDepth, "spruce_depth.vert", "deciduous_depth.frag", 1, true);
        } else if (trees.enabled) {
            foliage =
                pipeline(Pass::Canopy, paris ? "deciduous.vert" : "tree.vert", "deciduous.frag", 2, true);
            treeDepth = pipeline(Pass::CanopyDepth, paris ? "deciduous_depth.vert" : "perth_depth.vert",
                                 "deciduous_depth.frag", 1, true);
        }
        native.history.init(dev, color);
        if (medium)
            reduced.history.init(dev, color);
        if (medium && paris)
            turn.history.init(dev, color);
        if (budget.cinematic()) {
            extreme.history.init(dev, color, true);
            film.prepare(dev, color, samples);
        }
        sky = pipeline(Pass::Sky, "sky.vert", "sky.frag", 1);
        river = pipeline(Pass::Water, "river.vert", "river.frag", 2);
        actors.init(dev, color, depth, samples);
        reflectionSampler = sampler(false, true);
        bindings[0] = {texture(depth, ztarget | sampled, 3072, 3072), sampler(false, false, true)};
        bindings[7] = {texture(depth, ztarget | sampled, 512, 512), sampler(false, false, false, true)};
        actors.shadow = bindings[0];
        actors.shelter = bindings[7];
        shadowSide = budget.cinematic() ? Cinema::shadowSide : nearSide;
        bindings[8] = {texture(depth, ztarget | sampled, shadowSide, shadowSide), sampler(false, false, true)};
        bindings[9] = {texture(rgba, sampled, indirect::side, indirect::side, 2), sampler(false)};
        bindings[10] = {texture(depth, ztarget | sampled, shadowSide, shadowSide), sampler(false, false, true)};
        const auto &domain = alpine ? indirect::lake : paris ? indirect::paris : indirect::perth;
        field.configure(domain);
        auto path = root / (std::string(domain.name) + ".ikb");
        auto probes = indirect::read(path, domain);
        mapJob.wait();
        materialJob.wait();
        horizonJob.wait();
        startup::signal(startup::Stage::Textures);
        auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Initialisation");
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Transfert initial");
        pixels(copy, bindings[9].texture, 0, 0, indirect::side, indirect::side, 2, probes.data());
        loadLocal(copy, domain.id, path.parent_path());
        hud.init(dev, color, SDL_GPU_TEXTUREFORMAT_INVALID, SDL_GPU_SAMPLECOUNT_1, copy);
        drone.init(dev, color, depth, samples, copy);
        if (forestData) {
            trees.init(dev, copy, *forestData);
            forestData.reset();
        }
        cloud = {texture(rgba, sampled, width, height), sampler(true)};
        pixels(copy, cloud.texture, 0, 0, width, height, 1, bytes.data());
        std::array<bool, citySamplers> mip{};
        auto uploadImage = [&](int i, int w, int h, int layers, const uint8_t *data) {
            unsigned levels = i == 3 ? 1 : std::bit_width(unsigned(std::max(w, h)));
            auto &b = bindings[i];
            b.texture = texture(rgba, sampled, w, h, layers, levels);
            b.sampler = sampler(i >= 2 && i <= 4, levels > 1);
            if (data) {
                pixels(copy, b.texture, 0, 0, w, h, layers, data);
                mip[i] = levels > 1;
            }
        };
        if (alpine) {
            lake->init(dev, copy, color, depth, samples, terrain);
            uploadImage(4, material->side, material->side, 16 + (trees.enabled ? spruce::needleLayers : 0),
                        material->data.data());
        } else {
            namespace f = facades;
            namespace r = rivoli;
            bc7 = loadArray(copy, 5, "paris.i7c", SDL_GPU_TEXTUREFORMAT_BC7_RGBA_UNORM, f::side, f::layers,
                            f::levels, f::stride, f::offset, f::load);
            images->init(uploadImage, bc7, &*material, details ? &*details : nullptr);
            details.reset();
            gallery = loadArray(copy, 12, "rivoli.ikm", rgba, r::side, r::layers, r::levels, r::stride,
                                r::offset, r::load);
            if (!gallery) {
                constexpr uint8_t blank[]{128, 128, 128, 178, 128, 128, 128, 178};
                uploadImage(12, 1, 1, 2, blank);
            }
            city->init(dev, copy, core, background);
        }
        // Reuse the city array and its mipmapped sampler on the vault.
        actors.stoneMaps = bindings[4];
        SDL_EndGPUCopyPass(copy);
        for (unsigned i = 1; i < mip.size(); ++i)
            if (mip[i])
                SDL_GenerateMipmapsForGPUTexture(cmd, bindings[i].texture);
        requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Chargement des textures");
    }

    void prepareLaunch(F eye) {
        if (!paris || !city || map_startup::lanes() < 3)
            return;
        auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Quartier de départ");
        SDL_GPUCopyPass *copy = nullptr;
        try {
            copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Transfert du quartier");
            city->prime(copy, eye);
        } catch (...) {
            if (copy)
                SDL_EndGPUCopyPass(copy);
            SDL_CancelGPUCommandBuffer(cmd);
            throw;
        }
        SDL_EndGPUCopyPass(copy);
        requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Chargement du quartier");
    }

    void draw(SDL_GPUCommandBuffer *present, SDL_GPUTexture *dst, Uint32 w, Uint32 h, const Pilot &p,
              bool benchmark, bool fpsVisible, float fps, FrameTrace *trace = nullptr) {
        auto &f = p.f;
        rotor = ik::water::wash(f);
        air = vegetation::sample(f);
        const double tick = p.sceneTime();
        climate = worldForecast(paris, alpine, p.weather, tick * (p.traffic && p.demo ? 6. : 1.));
        const bool active = paris && p.traffic;
        budget.pitchSweep(adaptivePitch && medium && paris && !p.demo && !p.paused && p.viewId() == 1 &&
                              f.mode == ACRO && !f.crashed,
                          float(glm::degrees(f.w.x)));
        const int detail = medium ? budget.level : 2;
        actors.begin({p.eye, p.dir, tick, climate, detail, f.rush.inGallery(), paris, false, p.traffic,
                      active ? &parisTraffic() : nullptr,
                      active && p.christmas ? &perthMap(true).metro.lampPositions : nullptr, alpine,
                      p.christmas, f.env, f.streetDrone(), p.lighting, p.weather == 3});
        // Keep each size resident once used. A reflection-only change
        // leaves the scene history intact. Never reuse a stale size's TAA.
        sceneScale = medium ? budget.scale(false) : 100;
        mirrorScale = medium ? budget.scale(true) : 100;
        const bool upscale = renderPercent() < 100;
        // Reserve fallback storage during display setup. A pressure change
        // must never allocate MSAA colour and depth on its first live frame.
        if (medium && !budget.cinematic() && (native.width != w || native.height != h))
            resize(reduced, Budget::Resolution::extent(w), Budget::Resolution::extent(h));
        auto &frame = targetsFor(sceneScale);
        auto &reflected = targetsFor(mirrorScale);
        if (sceneScale != mirrorScale)
            resize(frame, Budget::Resolution::extent(w, sceneScale), Budget::Resolution::extent(h, sceneScale));
        resize(reflected, Budget::Resolution::extent(w, mirrorScale),
               Budget::Resolution::extent(h, mirrorScale));
        const unsigned side = budget.cinematic() ? Cinema::shadowSide : nearSide;
        if (side != shadowSide) {
            // Only the paired benchmark changes profiles in the same process.
            for (unsigned i = 0; i < 2; ++i) {
                if (!alternateNear[i])
                    alternateNear[i] = texture(depth, ztarget | sampled, side, side);
                std::swap(bindings[8 + 2 * i].texture, alternateNear[i]);
            }
            shadowSide = side;
            nearAnchor = F(1e8f);
            frame.history.invalidate();
        }
        if (budget.cinematic()) {
            extreme.history.init(dev, color, true);
            film.prepare(dev, color, samples);
            if (!frame.contacts)
                frame.contacts = texture(Cinema::format, target | sampled, (frame.width + 1) / 2,
                                         (frame.height + 1) / 2);
            if (!frame.bounce)
                frame.bounce = texture(Cinema::format, target | sampled, (frame.width + 1) / 2,
                                       (frame.height + 1) / 2);
        }
        // Film reads the RGB channels of the TAA history and writes its own
        // opaque output. Reserve a separate intermediate only without TAA.
        const bool intermediate = upscale || (budget.cinematic() && !taa);
        if (intermediate && !frame.resolved)
            frame.resolved = texture(color, target | sampled, frame.width, frame.height);
        auto *sceneTarget = intermediate ? frame.resolved : dst;
        auto &history = frame.history;
        for (auto *other : {&native, &reduced, &turn, &extreme})
            if (other != &frame)
                other->history.invalidate();
        // Submit the offscreen passes first. GPU work can overlap recording the
        // main view without queueing a second flight pose or waiting mid-frame.
        auto *cmd = medium ? requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Préparation de la scène")
                           : present;
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Préparation de la ville");
        if (f.rush.active)
            trialMarkers.prepare(dev, color, depth, samples, copy);
        const auto upcoming = p.upcomingCut();
        const F velocity(f.a.v);
        tiles = {};
        auto viewProjection = p.vpReverse(float(w) / h);
        bool lateForecast = false;
        if (alpine) {
            lake->passed = f.passed;
            lake->prepare(viewProjection, p.eye, velocity);
        } else {
            lateForecast = city->prepare(copy, p.eye, velocity, upcoming, f.flying);
            tiles.directBlocks = city->stats.direct;
            tiles.stagedBlocks = city->stats.staged;
        }
        bool ortho = false;
        std::optional<CityImages::SpareTile> spare;
        if (images)
            spare = images->stream(
                p.eye,
                [&](int i, int x, int y, int tw, int th, const uint8_t *data) {
                    pixels(copy, bindings[i].texture, x, y, tw, th, 1, data);
                    ortho |= i == 2;
                    ++tiles.uploaded;
                },
                [&](int i, Uint32 layer, Uint32 x, Uint32 y, Uint32 side) {
                    SDL_GPUTextureLocation from{margin[i - 2], 0, layer, 0, 0, 0},
                        to{bindings[i].texture, 0, 0, x, y, 0};
                    SDL_CopyGPUTextureToTexture(copy, &from, &to, side, side, 1, false);
                    ortho |= i == 2;
                    ++tiles.reused;
                },
                velocity, upcoming, f.flying);
        // Decode the spare while recording the current camera and both
        // views. The visible atlases have already consumed their updates.
        if (spare)
            spareDecoder->begin(*spare);
        // Even with the instruments hidden a locked takeoff needs an explanation.
        hud.radioOnly = !p.hud && !p.paused && !p.demo && !f.rush.active && !f.crashed && f.grounded &&
                        p.radio.armLocked();
        const bool showHud =
            hud.tour || (!benchmark && (p.hud || p.paused || f.crashed || f.rush.active || hud.radioOnly));
        hud.follow = p.follow.enabled && !p.follow.reference && !benchmark ? &p.follow : nullptr;
        hud.mysteryGame = p.mysteryGame.active() && !benchmark ? &p.mysteryGame : nullptr;
        hud.photo = p.photo.active() && !benchmark ? &p.photo : nullptr;
        hud.navigation = !benchmark && p.navigation.available(f, p.demo) ? &p.navigation : nullptr;
        hud.streetName = p.navigation.customHome && p.streetPlan ? p.streetPlan->label.c_str()
                         : p.streetPad ? p.streetPads[*p.streetPad].name : nullptr;
        hud.radioNotice = p.radio.notice();
        hud.armStatus = nullptr;
        if (!p.demo && p.radio.armRequired())
            hud.armStatus = p.radio.armLocked() ? tr("Drone désarmé", "Drone disarmed")
                            : p.paused || hud.radioNotice
                                ? tr("Drone armé", "Drone armed")
                                : tr("Drone armé     Gaz   Décoller", "Drone armed     Throttle   Take off");
        else if (!p.demo && p.radio.missing() && p.paused)
            hud.armStatus = hud.radioNotice;
        hud.mappedRadio = p.radio.mapped();
        hud.ienaGuide = p.ienaGuide && !p.navigation.customHome;
        hud.guideVP = viewProjection;
        if (showHud)
            hud.prepare(copy, f, w, h, p.lighting, p.weather, p.demo, p.paused, fpsVisible, fps, p.rivoli(),
                        bool(p.radio.dev), p.radio.xbox, taa, p.traffic ? detail : -1, budget.cost,
                        p.viewId(), p.soundInfo(), f.rush.active ? &p.race : nullptr, p.padGuide);
        markFrame(trace, FrameTrace::Scene);
        // The shoreline only depends on the camera. Compute it while the
        // actor workers are still preparing this same simulation pose.
        M rays = glm::inverse(glm::translate(viewProjection, p.eye));
        // A closed turn blocks both exits. Retain the full outdoor pass
        // near either opening or whenever the camera leaves the tunnel.
        insideGallery = tunnelCulling && paris && !radial && tuileries::enclosed(V(p.eye));
        const float distance = insideGallery ? 0.f :
            shoreline ? (radial ? shoreline->distance(p.eye) : shoreline->visibleDistance(p.eye, viewProjection))
                      : lake->visibleDistance(p.eye, viewProjection);
        auto band = ReflectionBand::visible(rays, p.eye.y, distance, reflected.height, paris && !radial);
        ReflectionMask mask;
        auto water = !insideGallery && paris && !radial
                               ? DistantWater(rays, p.eye, distance, reflected.width, reflected.height)
                               : DistantWater{};
        // Looking straight down over the lake usually leaves the entire
        // mirror visible, so skip the CPU grid walk in that orientation.
        auto protectWater = [&](const auto &coast) {
            return mask.build(coast, rays, p.eye, distance, reflected.width, reflected.height, band);
        };
        const bool masked = !insideGallery && !radial && mirrorMask &&
                            (lake ? p.dir.y > -.94f && protectWater(*lake)
                                  : mask.banked(rays, p.eye.y, reflected.width, reflected.height, band) ||
                                    mask.distant(water, rays, reflected.height, band) || protectWater(*shoreline));
        const M mirrorVP = glm::scale(viewProjection, F(1, -1, 1));
        if (paris && masked && p.eye.y >= 4.f)
            water.horizon = mask.horizonPlane(rays, mirrorVP, reflected.width, reflected.height);
        actors.prepare(copy, viewProjection, band.frustum(mirrorVP, reflected.height));
        markFrame(trace, FrameTrace::Actors);
        if (!alpine)
            lights.prepare(dev, copy, p.eye, tick, p.traffic, p.lighting, climate,
                           alpine ? nullptr : &actors.nearby(), active && p.christmas, paris);
        SDL_EndGPUCopyPass(copy);
        if (ortho)
            SDL_GenerateMipmapsForGPUTexture(cmd, bindings[2].texture);
        F sun = glm::normalize(p.lighting == 2 ? F(-.685, .291, -1.)
                               : paris         ? F(-.93, .48, .64)
                               : alpine        ? F(-.78, .68, -.42)
                                               : F(-.685, .82, -1.));
        field.quality = budget.cinematic() ? glm::vec4(1,1,0,0) : glm::vec4(0);
        selectLocal(p.eye);
        markFrame(trace, FrameTrace::Lights);
        shadows(cmd, p.eye, sun, climate.x + climate.y > 0, upcoming);
        Scene s{viewProjection,
                glm::vec4(p.eye, tick),
                glm::vec4(sun, p.lighting),
                glm::vec4(alpine  ? 2
                          : paris ? 1
                                  : 0,
                          0, climate.x, climate.y),
                sunVP,
                glm::vec4(1u << samples, cover.x, cover.y, frame.height),
                glm::vec4(p.traffic, budget.cinematic() ? 240.f : medium ? 122.f + 38.f * budget.load : 160.f, 0.f,
                          p.traffic && p.christmas && (alpine || p.lighting == 2) ? 1.f : 0.f)};
        actors.cast(cmd, bindings[10].texture, field.closeVP, [&](SDL_GPURenderPass *pass) {
            if (budget.cinematic() && trees.enabled)
                shadeTrees(cmd, pass, field.closeVP, &s);
        });
        markFrame(trace, FrameTrace::Shadows);
        actors.simulateDrops(cmd, s);
        markFrame(trace, FrameTrace::Weather);
        Scene reflection = s;
        reflection.vp = mirrorVP;
        reflection.eyeTime.y *= -1;
        reflection.options.y = 1.f;
        reflection.tiles.w = float(reflected.height);
        mirrorRows = insideGallery ? 0 : band.end - band.start;
        // Large river views include two full city draws. Start the lighting
        // work while the CPU records the mirror, then overlap that pass with
        // the main view as usual. All commands are for the current pose and
        // the final submit still fences the entire image, including shadows.
        if (cmd != present && paris && budget.cinematic() && mirrorRows >= int(reflected.height / 3)) {
            requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Envoi de la lumière");
            cmd = requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Préparation du reflet");
        }
        if (!insideGallery) {
            view(cmd, reflected.mirror, reflection, p, reflected, true, band, masked ? &mask : nullptr, water);
            SDL_GenerateMipmapsForGPUTexture(cmd, reflected.mirror);
        }
        markFrame(trace, FrameTrace::Reflection);
        if (cmd != present) {
            requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Envoi des ombres et du reflet");
            cmd = present;
        }
        markFrame(trace, FrameTrace::SendReflection);
        if (taa) {
            s.effects.z = 1.f;
            view(cmd, history.begin(frame.width, frame.height), s, p, frame, false);
            markFrame(trace, FrameTrace::Main);
            sceneTarget = history.resolve(cmd, sceneTarget, s, p, actors.motion, adaptiveDetail);
        } else {
            history.invalidate();
            view(cmd, sceneTarget, s, p, frame, false);
            markFrame(trace, FrameTrace::Main);
        }
        // Scale only resolved colour. Never interpolate packed depth or
        // water masks before TAA. Draw instruments at display resolution.
        if (budget.cinematic())
            film.resolve(cmd, sceneTarget, frame.z, frame.contacts, frame.bounce, dst, frame.width, frame.height, w, h,
                         s, bindings[0], p.fov, alpine, p.lighting == 2, climate.x + climate.y);
        else if (upscale) {
            SDL_GPUBlitInfo blit{};
            blit.source = {sceneTarget, 0, 0, 0, 0, frame.width, frame.height};
            blit.destination = {dst, 0, 0, 0, 0, w, h};
            blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
            blit.filter = SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(cmd, &blit);
        }
        if (showHud) {
            SDL_GPUColorTargetInfo overlay{};
            overlay.texture = dst;
            overlay.load_op = SDL_GPU_LOADOP_LOAD;
            overlay.store_op = SDL_GPU_STOREOP_STORE;
            auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, &overlay, 1, nullptr), "Instruments");
            hud.draw(cmd, pass);
            SDL_EndGPURenderPass(pass);
        }
        markFrame(trace, FrameTrace::Resolve);
        // Join before using the pixels. A later boundary copy is ordered
        // after this upload on the same queue, even on a sudden reversal.
        if (spare)
            stageSpare(cmd, *spare);
        // The final frame fence includes this upload. Even a camera cut
        // on the next frame sees the new pages in queue order.
        if (lateForecast) {
            city->finishForecast(cmd);
            tiles.stagedBlocks = city->stats.staged;
        }
        markFrame(trace, FrameTrace::Prefetch);
    }
};
} // namespace ik::gpu
