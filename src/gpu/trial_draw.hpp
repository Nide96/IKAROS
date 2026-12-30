#pragma once
#include "gpu/device.hpp"
#include "mesh.hpp"
#include "trial_ghost.hpp"
#include <memory>

namespace ik::gpu {
// A single static indexed mesh carries a bevelled hoop, four pointers and
// the lightweight pace drone. None is added to the collision world.
struct TrialGeometry {
    static constexpr int segments = 128;
    static constexpr float shell = 1.091f;
    static constexpr F startColor{.08f, .99f, .80f};
    Mesh mesh;
    unsigned ringCount = 0, pointerEnd = 0;

    TrialGeometry() {
        // Start on the physical timing circle. The complete rim is outside
        // the scored aperture. Front and back share vertices at each bevel.
        constexpr F2 profile[] = {{1, -.019},    {1.012, -.034}, {1.080, -.034}, {shell, -.022},
                                  {shell, .022}, {1.080, .034},  {1.012, .034},  {1, .019}};
        constexpr int edges = std::size(profile);
        for (int i = 0; i < segments; ++i) {
            float angle = float(2. * pi * i / segments);
            F radial{cosf(angle), sinf(angle), 0.f};
            for (int j = 0; j < edges; ++j) {
                const auto point = profile[j];
                F2 tangent = profile[(j + 1) % edges] - profile[(j + edges - 1) % edges];
                const F normal = glm::normalize(tangent.y * radial - tangent.x * Z);
                mesh.add(point.x * radial + point.y * Z, normal, F(0.f));
            }
        }
        for (unsigned i = 0; i < segments; ++i)
            for (unsigned j = 0; j < edges; ++j) {
                unsigned a = i * edges, b = ((i + 1) % segments) * edges, k = (j + 1) % edges;
                mesh.face(a + j, b + j, b + k);
                mesh.face(a + j, b + k, a + k);
            }
        ringCount = unsigned(mesh.idx.size());
        for (F edge : {X, -X, U, -U}) {
            F tangent = glm::cross(edge, Z);
            for (float sign : {-1.f, 1.f}) {
                F flank = sign * .112f * tangent;
                mesh.quad(edge * 1.123f, edge * 1.193f + flank, edge * 1.245f + flank, edge * 1.175f, F(1.f));
            }
        }
        pointerEnd = unsigned(mesh.idx.size());
        // Relative to the player's motor spacing, with the nose along -Z.
        // Leave the propeller interiors clear when following in close FPV.
        constexpr F frame{.05f, .62f, .68f}, lens{.79f, 1.f, .97f};
        mesh.box(F(0), {.68f, .47f, 1.54f}, frame);
        mesh.box({0, .24, .12}, {.54f, .23f, 1.14f}, startColor);
        mesh.box({0, .025, .785}, {.57f, .17f, .07f}, lens);
        for (float x : {-1.f, 1.f})
            for (float z : {-1.f, 1.f}) {
                const F hub(x, .13f, z);
                mesh.tubeBetween({0, -.10f, 0}, hub, .085f, frame, 6);
                mesh.disk(hub, .145f, .28f, startColor, 8);
                mesh.band(hub + .17f * U, X, Z, .66f, .763f, lens, 0, 24);
            }
    }
    static M hoop(const CityTrial &track, int gate, F eye) {
        const float radius = float(track.markRadius(gate));
        const V axis = track.markNormal(gate);
        return M(glm::vec4(F(glm::cross(axis, up)) * radius, 0), glm::vec4(U * radius, 0),
                 glm::vec4(-F(axis) * radius, 0), glm::vec4(F(track.mark(gate) - V(eye)), 1));
    }
    static M phantom(const trial::Frame &pose, float arm, F eye) {
        M matrix = glm::scale(glm::mat4_cast(glm::quat(pose.q)), F(arm));
        matrix[3] = glm::vec4(F(pose.p - V(eye)), 1);
        return matrix;
    }
    static float opacity(float distance) {
        // Keep the lens clear during an overtake and the smaller silhouette
        // readable further up the route.
        const float alpha = .46f + .2f * glm::smoothstep(3.f, 12.f, distance);
        return glm::smoothstep(.32f, 1.4f, distance) * alpha;
    }
};

class TrialDraw {
    SDL_GPUDevice *dev = nullptr;
    SDL_GPUBuffer *vertices = nullptr, *indices = nullptr;
    SDL_GPUGraphicsPipeline *opaque = nullptr, *ghost = nullptr;
    unsigned hoopCount = 0, pointerEnd = 0, end = 0;

  public:
    TrialDraw() = default;
    TrialDraw(const TrialDraw &) = delete;
    TrialDraw &operator=(const TrialDraw &) = delete;
    ~TrialDraw() {
        for (auto *p : {opaque, ghost})
            if (p)
                SDL_ReleaseGPUGraphicsPipeline(dev, p);
        for (auto *b : {vertices, indices})
            if (b)
                SDL_ReleaseGPUBuffer(dev, b);
    }
    // Lazy loading keeps free flight free of any trial allocation.
    void prepare(SDL_GPUDevice *device, SDL_GPUTextureFormat color, SDL_GPUTextureFormat depth,
                 SDL_GPUSampleCount samples, SDL_GPUCopyPass *copy) {
        if (vertices)
            return;
        dev = device;
        auto release = [this](SDL_GPUShader *s) { SDL_ReleaseGPUShader(dev, s); };
        using Shader = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Shader vs(shader(dev, "trial_draw.vert"), release);
        Shader fs(shader(dev, "trial_draw.frag", 0, 0), release);
        SDL_GPUVertexBufferDescription layout{0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute attrs[]{{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, p)},
                                       {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, n)},
                                       {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, c)}};
        SDL_GPUGraphicsPipelineCreateInfo ci{};
        ci.vertex_shader = vs.get();
        ci.fragment_shader = fs.get();
        ci.vertex_input_state = {&layout, 1, attrs, 3};
        ci.rasterizer_state.enable_depth_clip = true;
        ci.multisample_state.sample_count = samples;
        ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        SDL_GPUColorTargetDescription attachment{};
        attachment.format = color;
        ci.target_info.num_color_targets = 1;
        ci.target_info.color_target_descriptions = &attachment;
        ci.target_info.has_depth_stencil_target = true;
        ci.target_info.depth_stencil_format = depth;
        ci.depth_stencil_state.enable_depth_test = ci.depth_stencil_state.enable_depth_write = true;
        ci.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
        opaque = requireGPU(createGraphicsPipeline(dev, &ci), "Anneaux chrono");
        auto &blend = attachment.blend_state;
        blend.enable_blend = true;
        blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR;
        blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        blend.color_blend_op = blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        ci.depth_stencil_state.enable_depth_write = false;
        ghost = requireGPU(createGraphicsPipeline(dev, &ci), "Fantôme chrono");

        TrialGeometry set;
        const Mesh &m = set.mesh;
        hoopCount = set.ringCount;
        pointerEnd = set.pointerEnd;
        end = unsigned(m.idx.size());
        vertices = upload(dev, copy, m.v.data(), m.v.size() * sizeof(Vertex));
        indices = upload(dev, copy, m.idx.data(), m.idx.size() * sizeof(unsigned), SDL_GPU_BUFFERUSAGE_INDEX);
    }

    static bool visible(const Scene &s, const TrialClock &clock) {
        // Even a dim hoop makes a second target at the Vert-Galant.
        // Keep the Seine's colour and height free of course markers.
        return clock.active && !clock.complete() && !(s.options.x == 1.f && s.options.y > .5f);
    }

    void draw(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const Scene &s, const TrialClock &clock,
              const std::optional<trial::Frame> &rival, float arm) const {
        if (!visible(s, clock))
            return;
        const F eye(s.eyeTime);
        const bool mirror = s.options.y > .5f;
        struct alignas(16) Transform {
            M projection, model;
            glm::vec4 mark;
        } data{glm::translate(s.vp, eye), M(1.f), {}};
        static_assert(sizeof(Transform) == 144);
        // Translation is applied in the camera-relative model, as on the
        // IK04. Do not lose subpixel positions in the distant Paris grid.
        data.projection[3] = {0.f, 0.f, data.projection[3].z, 0.f};
        SDL_GPUBufferBinding v{vertices, 0}, i{indices, 0};
        SDL_BindGPUGraphicsPipeline(pass, opaque);
        SDL_BindGPUVertexBuffers(pass, 0, &v, 1);
        SDL_BindGPUIndexBuffer(pass, &i, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        const auto &track = clock.route();
        const int next = clock.nextMark();
        for (int g = next; g < track.markCount(); ++g) {
            data.model = TrialGeometry::hoop(clock.route(), g, eye);
            bool active = g == next;
            const int gate = track.timedGate(g);
            const float color = gate < 0 ? -1.f : float(gate == clock.first);
            data.mark = {color, float(active), mirror ? 2.f : s.effects.z, eye.y};
            SDL_PushGPUVertexUniformData(cmd, 0, &data, sizeof data);
            SDL_DrawGPUIndexedPrimitives(pass, active ? pointerEnd : hoopCount, 1, 0, 0, 0);
        }
        if (mirror || !rival)
            return;
        data.model = TrialGeometry::phantom(*rival, arm, eye);
        float opacity = TrialGeometry::opacity(glm::length(F(data.model[3])));
        if (opacity <= 0.f)
            return;
        data.mark.z = -1.f;
        SDL_BindGPUGraphicsPipeline(pass, ghost);
        SDL_SetGPUBlendConstants(pass, {opacity, opacity, opacity, 1.f});
        SDL_PushGPUVertexUniformData(cmd, 0, &data, sizeof data);
        SDL_DrawGPUIndexedPrimitives(pass, end - pointerEnd, 1, pointerEnd, 0, 0);
    }
};
} // namespace ik::gpu
