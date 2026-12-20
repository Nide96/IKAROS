#pragma once
#include "gpu/device.hpp"
#include "alpine.hpp"
#include "shore.hpp"

namespace ik::gpu::alpine {
// The lake uses the flight model's own metre frame. The terrain, course,
// stations and grass have a single immutable vertex/index allocation.
struct Layout {
    std::vector<Patch> terrain;
    Patch structures{}, meadow{}, lights{};

    // Warm white and coloured lamps on two catenaries beneath each eave.
    // These are a separate optional draw and never cast solid shadows.
    static Mesh garlands() {
        Mesh m;
        constexpr F colors[]{{1.f, .61f, .22f}, {.25f, .84f, 1.f}, {1.f, .85f, .49f}, {1.f, .24f, .1f}};
        for (auto dock : stations) {
            float side = dock.x > 0 ? 1.f : -1.f;
            for (float end : {-1.f, 1.f}) {
                auto at = [&](int i) {
                    float t = float(i) / 24;
                    float drop = .36f * std::abs(std::sin(t * float(2. * pi)));
                    return F(dock) + F((.24f + end * 4.12f) * side, 2.92f - drop, (t - .5f) * 7.6f);
                };
                for (int i = 0; i <= 24; ++i) {
                    F p = at(i);
                    if (i)
                        m.tubeBetween(at(i - 1), p, .012f, ink, 4);
                    m.disk(p - U * .061f, .054f, .115f, colors[i % 4], 6, 16);
                }
            }
        }
        return m;
    }

    static Patch append(Mesh &scene, const Mesh &part, float margin = .05f) {
        const auto first = GLsizei(scene.idx.size());
        const auto base = unsigned(scene.v.size());
        F lo(1.e9f), hi(-1.e9f);
        for (auto &v : part.v) {
            lo = glm::min(lo, v.p);
            hi = glm::max(hi, v.p);
        }
        scene.v.insert(scene.v.end(), part.v.begin(), part.v.end());
        for (auto i : part.idx)
            scene.idx.push_back(i + base);
        return {(hi + lo) * .5f, (hi - lo) * .5f + F(margin), first, GLsizei(part.idx.size())};
    }

    Mesh build() {
        Mesh mesh = mountain(224, terrain);
        auto buildings = outposts();
        append(buildings, course());
        structures = append(mesh, buildings);
        meadow = append(mesh, grass(), .41f);
        lights = append(mesh, garlands());
        return mesh;
    }

    // Reject whole 21-cell patches. Coalesce consecutive visible patches
    // without joining across holes, for both Z conventions and the mirror.
    template <class Emit> void visible(const M &vp, bool detail, bool festive, Emit emit) const {
        Frustum frustum(vp);
        frustum.planes[4] = glm::transpose(vp)[2]; // Vulkan clip Z is [0,w].
        Uint32 first = 0, count = 0;
        auto visit = [&](const Patch &p) {
            if (p.center.y + p.extent.y < 0.f || !frustum.intersects(p))
                return;
            if (first + count != Uint32(p.first)) {
                if (count)
                    emit(first, count);
                first = Uint32(p.first);
                count = 0;
            }
            count += Uint32(p.count);
        };
        for (const Patch &p : terrain)
            visit(p);
        visit(structures);
        if (detail)
            visit(meadow);
        if (festive)
            visit(lights);
        if (count)
            emit(first, count);
    }
};
} // namespace ik::gpu::alpine

namespace ik::gpu {
class AlpineScene {
    SDL_GPUDevice *device = nullptr;
    SDL_GPUBuffer *vertices = nullptr, *indices = nullptr;
    SDL_GPUGraphicsPipeline *opaque = nullptr, *shadow = nullptr;
    alpine::Layout layout;

    SDL_GPUGraphicsPipeline *pipeline(SDL_GPUTextureFormat color, SDL_GPUTextureFormat depth,
                                      SDL_GPUSampleCount samples, bool depthOnly) const {
        SDL_GPUVertexBufferDescription binding{0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute attrs[]{{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, p)},
                                       {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, n)},
                                       {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, c)},
                                       {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, offsetof(Vertex, mat)}};
        SDL_GPUGraphicsPipelineCreateInfo p{};
        SDL_GPUColorTargetDescription attachment{};
        if (!depthOnly) {
            attachment.format = color;
            p.target_info.num_color_targets = 1;
            p.target_info.color_target_descriptions = &attachment;
        }
        p.target_info.has_depth_stencil_target = true;
        p.target_info.depth_stencil_format = depth;
        p.depth_stencil_state.enable_depth_test = p.depth_stencil_state.enable_depth_write = true;
        p.depth_stencil_state.compare_op =
            depthOnly ? SDL_GPU_COMPAREOP_LESS_OR_EQUAL : SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
        p.rasterizer_state.enable_depth_clip = true;
        p.multisample_state.sample_count = depthOnly ? SDL_GPU_SAMPLECOUNT_1 : samples;
        p.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        p.vertex_input_state = {&binding, 1, attrs, depthOnly ? 1u : 4u};
        auto release = [this](SDL_GPUShader *s) { SDL_ReleaseGPUShader(device, s); };
        using Shader = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Shader vs(shader(device, depthOnly ? "depth.vert" : "alpine.vert"), release);
        Shader fs(
            shader(device, depthOnly ? "depth.frag" : "alpine.frag", depthOnly ? 0 : 2, depthOnly ? 0 : 1),
            release);
        p.vertex_shader = vs.get();
        p.fragment_shader = fs.get();
        return requireGPU(SDL_CreateGPUGraphicsPipeline(device, &p), "Val d’Or • relief");
    }

    void submit(SDL_GPURenderPass *pass, const M &vp, bool detail, bool festive) const {
        SDL_GPUBufferBinding v{vertices, 0}, i{indices, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &v, 1);
        SDL_BindGPUIndexBuffer(pass, &i, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        layout.visible(vp, detail, festive, [pass](Uint32 first, Uint32 count) {
            SDL_DrawGPUIndexedPrimitives(pass, count, 1, first, 0, 0);
        });
    }

  public:
    int passed = 0;
    AlpineScene() = default;
    AlpineScene(const AlpineScene &) = delete;
    AlpineScene &operator=(const AlpineScene &) = delete;
    ~AlpineScene() {
        for (auto *p : {opaque, shadow})
            if (p)
                SDL_ReleaseGPUGraphicsPipeline(device, p);
        for (auto *b : {vertices, indices})
            if (b)
                SDL_ReleaseGPUBuffer(device, b);
    }
    void init(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, SDL_GPUTextureFormat color,
              SDL_GPUTextureFormat depth, SDL_GPUSampleCount samples) {
        device = dev;
        opaque = pipeline(color, depth, samples, false);
        shadow = pipeline(color, depth, samples, true);
        auto m = layout.build();
        static_assert(sizeof(unsigned) == sizeof(Uint32));
        vertices = upload(dev, copy, m.v.data(), m.v.size() * sizeof(Vertex));
        indices = upload(dev, copy, m.idx.data(), m.idx.size() * sizeof(unsigned), SDL_GPU_BUFFERUSAGE_INDEX);
    }

    void drawDepth(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const M &vp) const {
        SDL_BindGPUGraphicsPipeline(pass, shadow);
        SDL_PushGPUVertexUniformData(cmd, 0, &vp, sizeof(vp));
        submit(pass, vp, false, false);
    }

    void draw(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const Scene &scene,
              SDL_GPUTextureSamplerBinding shade, SDL_GPUTextureSamplerBinding materials) const {
        struct {
            Scene frame;
            glm::vec4 race;
            glm::vec4 docks[2];
        } data{scene,
               glm::vec4(float(passed), 0.f, 0.f, 0.f),
               {glm::vec4(F(stations[0]), 1.f), glm::vec4(F(stations[1]), 1.f)}};
        SDL_GPUTextureSamplerBinding samplers[]{shade, materials};
        SDL_BindGPUGraphicsPipeline(pass, opaque);
        SDL_PushGPUVertexUniformData(cmd, 0, &scene, sizeof(scene));
        SDL_PushGPUFragmentUniformData(cmd, 0, &data, sizeof(data));
        SDL_BindGPUFragmentSamplers(pass, 0, samplers, 2);
        submit(pass, scene.vp, scene.options.y < .5f, scene.effects.w > .5f);
    }
};
} // namespace ik::gpu
