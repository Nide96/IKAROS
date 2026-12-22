#pragma once
#include "gpu/device.hpp"
#include "gpu/pilot.hpp"
#include "rotor_wash.hpp"
#include "gpu/city.hpp"
#include "gpu/textures.hpp"
#include "gpu/actors.hpp"
#include "gpu/airframe.hpp"
#include "gpu/lights.hpp"
#include "gpu/budget.hpp"
#include "gpu/hud.hpp"
#include "gpu/reflection.hpp"
#include "gpu/trees.hpp"
#include "gpu/temporal.hpp"
#include "gpu/alpine_scene.hpp"
#include <bit>
#include <optional>

namespace ik::gpu {
// The texture path is identical on both cities, including one-layer fallback
// data for resources unused on a map. All producers run before either view.
class Renderer {
    SDL_GPUDevice *dev;
    const bool paris, alpine;
    Trees trees;
    std::optional<City> city;
    std::optional<AlpineScene> lake;
    std::optional<Shoreline> shoreline;
    std::optional<CityImages> images;
    Actors actors;
    Airframe drone;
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
    SDL_GPUGraphicsPipeline *urban = nullptr, *solar = nullptr, *sky = nullptr, *river = nullptr;
    SDL_GPUGraphicsPipeline *mirrorCity = nullptr;
    SDL_GPUGraphicsPipeline *opaque{}, *occluder{}, *foliage{}, *treeDepth{};
    SDL_GPUTextureSamplerBinding bindings[11]{}, cloud{};
    SDL_GPUSampler *reflectionSampler = nullptr;
    struct Targets {
        Uint32 width = 0, height = 0;
        SDL_GPUTexture *msaa = nullptr, *z = nullptr, *mirror = nullptr, *resolved = nullptr;
        Temporal history;
    } native, reduced, turn;
    int sceneScale = 100, mirrorScale = 100;
    Targets &targetsFor(int percent) {
        return percent == 100 ? native : (percent == Budget::Resolution::reduced ? reduced : turn);
    }
    // Precaching uses separate texture arrays so pending uploads can
    // never replace a visible street or ortho tile before a boundary.
    SDL_GPUTexture *margin[2]{};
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

    enum class Pass { Opaque, Cutout, Mirror, Occluders, Sky, Water, Depth, Canopy, CanopyDepth };
    SDL_GPUGraphicsPipeline *pipeline(Pass mode, const char *vert, const char *frag, int samplers,
                                      bool instanced = false) {
        const bool onlyDepth = mode == Pass::Depth || mode == Pass::CanopyDepth;
        const bool positionOnly = mode == Pass::Depth || mode == Pass::Occluders;
        const bool cityMaterial = mode == Pass::Opaque || mode == Pass::Cutout || mode == Pass::Mirror;
        SDL_GPUGraphicsPipelineCreateInfo ci{};
        SDL_GPUColorTargetDescription attachment{};
        attachment.format = color;
        if (!onlyDepth) {
            ci.target_info.num_color_targets = 1;
            ci.target_info.color_target_descriptions = &attachment;
            if (mode == Pass::Occluders)
                attachment.blend_state.enable_color_write_mask = true;
        }
        ci.target_info.has_depth_stencil_target = true;
        ci.depth_stencil_state.enable_depth_test = true;
        ci.target_info.depth_stencil_format = depth;
        ci.depth_stencil_state.enable_depth_write = mode != Pass::Sky;
        ci.depth_stencil_state.compare_op =
            onlyDepth ? SDL_GPU_COMPAREOP_LESS_OR_EQUAL : SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
        ci.rasterizer_state.enable_depth_clip = true;
        ci.multisample_state.sample_count = onlyDepth ? SDL_GPU_SAMPLECOUNT_1 : samples;
        ci.multisample_state.enable_alpha_to_coverage =
            mode == Pass::Cutout && samples != SDL_GPU_SAMPLECOUNT_1;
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
            ci.fragment_shader = shader(dev, frag, samplers, positionOnly ? 0 : cityMaterial ? 2 : 1,
                                        cityMaterial ? 1 : 0);
        } catch (...) {
            SDL_ReleaseGPUShader(dev, ci.vertex_shader);
            throw;
        }
        auto *pipe = SDL_CreateGPUGraphicsPipeline(dev, &ci);
        SDL_ReleaseGPUShader(dev, ci.vertex_shader);
        SDL_ReleaseGPUShader(dev, ci.fragment_shader);
        return requireGPU(pipe, frag);
    }
    void depthPass(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *dst, const M &vp, F eye) {
        // Bare twigs cast solar shadows, but pass snow. Treating every
        // branch as a solid roof punched square holes in snow on the ground.
        const bool includeTrees = trees.enabled && !(bareCanopy && dst == bindings[7].texture);
        if (includeTrees)
            trees.cull(cmd, vp, eye, false, true);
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
        if (includeTrees) {
            SDL_BindGPUGraphicsPipeline(pass, treeDepth);
            SDL_PushGPUVertexUniformData(cmd, 0, &vp, sizeof(vp));
            const glm::vec4 season(bareCanopy ? 0.f : 1.f);
            SDL_PushGPUFragmentUniformData(cmd, 0, &season, sizeof(season));
            SDL_BindGPUFragmentSamplers(pass, 0, &bindings[4], 1);
            trees.draw(pass);
        }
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
        bool closeRefresh = glm::distance(eye, nearAnchor) > recenterDistance || nearSun != sun;
        if (closeRefresh) {
            nearAnchor = eye;
            nearSun = sun;
            field.closeVP = solarMatrix(eye, sun, nearRadius, nearSide);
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
        for (auto **t : {&frame.mirror, &frame.msaa, &frame.z, &frame.resolved})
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
        frame.z = texture(depth, ztarget, w, h, 1, 1, samples);
        const unsigned levels = std::min<unsigned>(ReflectionBand::levels, std::bit_width(std::max(w, h)));
        frame.mirror = texture(color, target | sampled, w, h, 1, levels);
    }
    void view(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *dst, const Scene &s, const Pilot &p,
              const Targets &frame, bool reflection, ReflectionBand band = {}) {
        const M culling = reflection ? band.frustum(s.vp, frame.height) : s.vp;
        const F eye = F(s.eyeTime);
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
        depthInfo.store_op = SDL_GPU_STOREOP_DONT_CARE;
        depthInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depthInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, &surface, 1, &depthInfo), "Vue de la ville");
        if (reflection) {
            SDL_Rect rect{0, band.start, int(frame.width), band.end - band.start};
            SDL_SetGPUScissor(pass, &rect);
        }
        auto bindCity = [&](SDL_GPUGraphicsPipeline *pipe) {
            SDL_BindGPUGraphicsPipeline(pass, pipe);
            SDL_PushGPUVertexUniformData(cmd, 0, &s, sizeof s);
            SDL_PushGPUFragmentUniformData(cmd, 0, &s, sizeof s);
            SDL_PushGPUFragmentUniformData(cmd, 1, &field, sizeof field);
            SDL_BindGPUFragmentSamplers(pass, 0, bindings, 11);
            lights.bind(pass);
        };
        const PlantScene plants{s, air};
        const LightMaps maps{bindings[8], bindings[9], bindings[10]};
        if (alpine)
            lake->draw(cmd, pass, plants, bindings[0], bindings[4], field, maps);
        else if (reflection) {
            bindCity(mirrorCity);
            city->draw(pass, culling, eye, City::Draw::Mirror, budget.sweep);
        } else {
            // Write the nearest building and road depths before invoking
            // any surface shader. Same view and sample positions, no proxies.
            SDL_BindGPUGraphicsPipeline(pass, occluder);
            SDL_PushGPUVertexUniformData(cmd, 0, &s.vp, sizeof(s.vp));
            city->draw(pass, culling, eye, City::Draw::Occluders);
            bindCity(opaque);
            city->draw(pass, culling, eye, City::Draw::Opaque, budget.sweep);
            if (paris) {
                bindCity(urban);
                city->draw(pass, culling, eye, City::Draw::Cutout);
            }
        }
        if (trees.enabled) {
            SDL_GPUTextureSamplerBinding leaves[]{bindings[0], bindings[4]};
            SDL_BindGPUGraphicsPipeline(pass, foliage);
            SDL_PushGPUVertexUniformData(cmd, 0, &plants, sizeof plants);
            SDL_PushGPUFragmentUniformData(cmd, 0, &s, sizeof s);
            SDL_BindGPUFragmentSamplers(pass, 0, leaves, 2);
            trees.draw(pass);
        }
        if (!alpine)
            actors.draw(cmd, pass, s, reflection, field, maps);
        if (!reflection) {
            SDL_GPUTextureSamplerBinding water[] = {{targetsFor(mirrorScale).mirror, reflectionSampler},
                                                    bindings[0]};
            struct {
                Scene scene;
                std::array<glm::vec4, 4> wakes;
                ik::water::Wash wash;
                glm::vec4 velocityViewport;
            } data{s, actors.wakes, rotor, {p.f.a.v.x, p.f.a.v.z, frame.width, frame.height}};
            static_assert(sizeof(data) == sizeof(Scene) + 7 * sizeof(glm::vec4));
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
        // Translucent chimney smoke needs the complete sky and lake behind it.
        if (alpine)
            actors.draw(cmd, pass, s, reflection, field, maps);
        if (!reflection)
            actors.precipitation(cmd, pass, s);
        SDL_EndGPURenderPass(pass);
    }

  public:
    bool taa = false, medium = false;
    bool adaptivePitch = true;
    bool adaptiveDetail = true, radial = false;
    int mirrorRows = 0;
    SDL_GPUTexture *temporalImage() { return targetsFor(sceneScale).history.latest(); }
    void referenceReflection(bool enable) { radial = enable; }
    surfaces::Audit surfaceAudit() const { return alpine ? lake->audit : city->audit; }
    unsigned parallelFrames() const { return alpine ? lake->hits() : city->concurrent; }
    unsigned terrainRequests() const { return alpine ? lake->requests() : 0; }
    unsigned mirrorSamples() const { return 1u << samples; }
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
        return native.history.accumulated + reduced.history.accumulated + turn.history.accumulated;
    }
    // The budget is updated after presenting. Report the sizes just drawn.
    int renderPercent() const { return sceneScale; }
    int reflectionPercent() const { return mirrorScale; }
    SDL_GPUSampleCount samples;
    Renderer(SDL_GPUDevice *device, bool isParis, SDL_GPUTextureFormat format, bool eco,
             bool isAlpine = false)
        : dev(device), paris(isParis), alpine(isAlpine), trees(paris, alpine), actors(paris, alpine),
          color(format) {
        if (alpine)
            lake.emplace();
        else {
            city.emplace(paris, trees.enabled);
            shoreline.emplace(perthMap(paris));
            images.emplace(paris);
        }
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
        for (auto *pipe : {urban, mirrorCity, solar, river, sky, opaque, occluder, foliage, treeDepth})
            if (pipe)
                SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        if (futureShadow)
            SDL_ReleaseGPUTexture(dev, futureShadow);
        for (auto *t : margin)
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
    void init() {
        if (!alpine) {
            if (paris)
                urban = pipeline(Pass::Cutout, "city.vert", "city.frag", 11);
            // Mirror alpha stores the projected height above the water, so it
            // must not be interpreted as multisample coverage.
            mirrorCity = pipeline(Pass::Mirror, "city.vert", "city.frag", 11);
            opaque = pipeline(Pass::Opaque, "city.vert", "opaque.frag", 11);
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
        sky = pipeline(Pass::Sky, "sky.vert", "sky.frag", 1);
        river = pipeline(Pass::Water, "river.vert", "river.frag", 2);
        actors.init(dev, color, depth, samples);
        reflectionSampler = sampler(false, true);
        bindings[0] = {texture(depth, ztarget | sampled, 3072, 3072), sampler(false, false, true)};
        bindings[7] = {texture(depth, ztarget | sampled, 512, 512), sampler(false, false, false, true)};
        actors.shadow = bindings[0];
        actors.shelter = bindings[7];
        bindings[8] = {texture(depth, ztarget | sampled, nearSide, nearSide), sampler(false, false, true)};
        bindings[9] = {texture(rgba, sampled, indirect::side, indirect::side, 2), sampler(false)};
        bindings[10] = {texture(depth, ztarget | sampled, nearSide, nearSide), sampler(false, false, true)};
        const auto &domain = alpine ? indirect::lake : paris ? indirect::paris : indirect::perth;
        field.configure(domain);
        auto path = std::filesystem::path(SDL_GetBasePath()) / "gpu" / (std::string(domain.name) + ".ikb");
        auto probes = indirect::read(path, domain);
        auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Initialisation");
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Transfert initial");
        pixels(copy, bindings[9].texture, 0, 0, indirect::side, indirect::side, 2, probes.data());
        hud.init(dev, color, SDL_GPU_TEXTUREFORMAT_INVALID, SDL_GPU_SAMPLECOUNT_1, copy);
        drone.init(dev, color, depth, samples, copy);
        trees.init(dev, copy);
        // The lake has no city atlas. Sample noise on a circle so the clouds
        // meet at the azimuth seam and drift continuously across the sky.
        int width = alpine ? 1024 : 2048, height = width / 4;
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
        cloud = {texture(rgba, sampled, width, height), sampler(true)};
        pixels(copy, cloud.texture, 0, 0, width, height, 1, bytes.data());
        std::array<bool, 8> mip{};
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
            lake->init(dev, copy, color, depth, samples);
            SurfaceMaps materials;
            static_assert(2 * SurfaceMaps::layers == 16);
            constexpr int stride = 4 * SurfaceMaps::pixels;
            const int layers = 16 + (trees.enabled ? spruce::needleLayers : 0);
            if (trees.enabled) {
                materials.data.resize(layers * stride);
                spruce::needles(materials.data.data() + 16 * stride, materials.side);
            }
            uploadImage(4, materials.side, materials.side, layers, materials.data.data());
        } else
            images->init(uploadImage);
        SDL_EndGPUCopyPass(copy);
        for (int i = 1; i <= 6; ++i)
            if (mip[i])
                SDL_GenerateMipmapsForGPUTexture(cmd, bindings[i].texture);
        requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Chargement des textures");
    }

    void draw(SDL_GPUCommandBuffer *present, SDL_GPUTexture *dst, Uint32 w, Uint32 h, const Pilot &p,
              bool benchmark, bool fpsVisible, float fps) {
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
        actors.begin({p.eye, p.dir, tick, climate, detail, false, paris, false, p.traffic,
                      active ? &parisTraffic() : nullptr,
                      active && p.christmas ? &perthMap(true).metro.lampPositions : nullptr, alpine,
                      p.christmas, f.env, f.streetDrone()});
        // Keep each size resident once used. A reflection-only change
        // leaves the scene history intact. Never reuse a stale size's TAA.
        const auto scale = medium ? budget.resolution : Budget::Resolution{};
        sceneScale = budget.rapidPitch ? Budget::Resolution::rotation : scale.scenePercent();
        mirrorScale = budget.rapidPitch ? Budget::Resolution::rotation : scale.mirrorPercent();
        const bool upscale = renderPercent() < 100;
        // Reserve fallback storage during display setup. A pressure change
        // must never allocate MSAA colour and depth on its first live frame.
        if (medium && (native.width != w || native.height != h))
            resize(reduced, Budget::Resolution::extent(w), Budget::Resolution::extent(h));
        auto &frame = targetsFor(sceneScale);
        auto &reflected = targetsFor(mirrorScale);
        if (sceneScale != mirrorScale)
            resize(frame, w, h);
        resize(reflected, Budget::Resolution::extent(w, mirrorScale),
               Budget::Resolution::extent(h, mirrorScale));
        if (upscale && !frame.resolved)
            frame.resolved = texture(color, target | sampled, frame.width, frame.height);
        auto *sceneTarget = upscale ? frame.resolved : dst;
        auto &history = frame.history;
        for (auto *other : {&native, &reduced, &turn})
            if (other != &frame)
                other->history.invalidate();
        // Submit the offscreen passes first. GPU work can overlap recording the
        // main view without queueing a second flight pose or waiting mid-frame.
        auto *cmd = medium ? requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Préparation de la scène")
                           : present;
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Préparation de la ville");
        const auto upcoming = p.upcomingCut();
        const F velocity(f.a.v);
        tiles = {};
        auto viewProjection = p.vpReverse(float(w) / h);
        if (alpine) {
            lake->passed = f.passed;
            lake->prepare(viewProjection, p.eye, velocity);
        } else {
            city->prepare(dev, copy, p.eye, velocity, upcoming);
            tiles.directBlocks = city->stats.direct;
            tiles.stagedBlocks = city->stats.staged;
        }
        bool ortho = false;
        if (images)
            images->stream(
                p.eye,
                [&](int i, int x, int y, int tw, int th, const uint8_t *data) {
                    pixels(copy, bindings[i].texture, x, y, tw, th, 1, data);
                    ortho |= i == 2;
                    ++tiles.uploaded;
                },
                [&](int i, Uint32 layer, Uint32 side, const uint8_t *data) {
                    auto *&cache = margin[i - 2];
                    if (!cache)
                        cache = texture(rgba, sampled, side, side,
                                        i == 2  ? TileMargin<4>::capacity
                                        : paris ? TileMargin<8>::capacity
                                                : TileMargin<4, 2>::capacity);
                    Transfer upload(dev, size_t(side) * side * 4, data);
                    SDL_GPUTextureTransferInfo source{upload.buffer, 0, side, side};
                    SDL_GPUTextureRegion to{cache, 0, layer, 0, 0, 0, side, side, 1};
                    SDL_UploadToGPUTexture(copy, &source, &to, false);
                    ++tiles.staged;
                },
                [&](int i, Uint32 layer, Uint32 x, Uint32 y, Uint32 side) {
                    SDL_GPUTextureLocation from{margin[i - 2], 0, layer, 0, 0, 0},
                        to{bindings[i].texture, 0, 0, x, y, 0};
                    SDL_CopyGPUTextureToTexture(copy, &from, &to, side, side, 1, false);
                    ortho |= i == 2;
                    ++tiles.reused;
                },
                velocity, upcoming);
        bool showHud = !benchmark && (p.hud || p.paused || f.crashed);
        if (showHud)
            hud.prepare(copy, f, w, h, p.lighting, p.weather, p.demo, p.paused, fpsVisible, fps, p.rivoli(),
                        bool(p.radio.dev), p.radio.xbox, taa, p.traffic ? detail : -1, budget.cost,
                        p.viewId(), p.soundInfo());
        actors.prepare(copy);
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
        shadows(cmd, p.eye, sun, climate.x + climate.y > 0, upcoming);
        actors.cast(cmd, bindings[10].texture, field.closeVP);
        Scene s{viewProjection,
                glm::vec4(p.eye, tick),
                glm::vec4(sun, p.lighting),
                glm::vec4(alpine  ? 2
                          : paris ? 1
                                  : 0,
                          0, climate.x, climate.y),
                sunVP,
                glm::vec4(1u << samples, cover.x, cover.y, frame.height),
                glm::vec4(p.traffic, medium ? 122.f + 38.f * budget.load : 160.f, 0.f,
                          p.traffic && p.christmas && (alpine || p.lighting == 2) ? 1.f : 0.f)};
        actors.simulateDrops(cmd, s);
        Scene reflection = s;
        reflection.vp = glm::scale(s.vp, F(1, -1, 1));
        reflection.eyeTime.y *= -1;
        reflection.options.y = 1.f;
        reflection.tiles.w = float(reflected.height);
        M rays = glm::inverse(glm::translate(s.vp, p.eye));
        const float distance =
            shoreline ? (radial ? shoreline->distance(p.eye) : shoreline->visibleDistance(p.eye, s.vp))
                      : lake->visibleDistance(p.eye, s.vp);
        auto band = ReflectionBand::visible(rays, p.eye.y, distance, reflected.height);
        mirrorRows = band.end - band.start;
        view(cmd, reflected.mirror, reflection, p, reflected, true, band);
        SDL_GenerateMipmapsForGPUTexture(cmd, reflected.mirror);
        if (cmd != present) {
            requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Envoi des ombres et du reflet");
            cmd = present;
        }
        if (taa) {
            s.effects.z = 1.f;
            view(cmd, history.begin(frame.width, frame.height), s, p, frame, false);
            history.resolve(cmd, sceneTarget, s, p, actors.motion, adaptiveDetail);
        } else {
            history.invalidate();
            view(cmd, sceneTarget, s, p, frame, false);
        }
        // Scale only resolved colour. Never interpolate packed depth or
        // water masks before TAA. Draw instruments at display resolution.
        if (upscale) {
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
    }
};
} // namespace ik::gpu
