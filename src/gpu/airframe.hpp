#pragma once
#include "gpu/device.hpp"
#include "alpine.hpp"
#include "sim.hpp"
#include <memory>

namespace ik::gpu {
// The same IK04 airframe and three-blade propeller as in the GL renderer.
// Both are immutable. Instance indices give the four motor positions and
// six samples per revolving propeller, including in the reflected view.
class Airframe {
    SDL_GPUDevice *dev = nullptr;
    SDL_GPUBuffer *vertices = nullptr, *indices = nullptr;
    SDL_GPUGraphicsPipeline *opaque = nullptr, *spinning = nullptr;
    Uint32 bodyCount = 0, propellerCount = 0;

  public:
    Airframe() = default;
    Airframe(const Airframe &) = delete;
    Airframe &operator=(const Airframe &) = delete;
    ~Airframe() {
        for (auto *p : {opaque, spinning})
            if (p)
                SDL_ReleaseGPUGraphicsPipeline(dev, p);
        for (auto *b : {vertices, indices})
            if (b)
                SDL_ReleaseGPUBuffer(dev, b);
    }

    void init(SDL_GPUDevice *device, SDL_GPUTextureFormat color, SDL_GPUTextureFormat depth,
              SDL_GPUSampleCount samples, SDL_GPUCopyPass *copy) {
        dev = device;
        auto release = [this](SDL_GPUShader *s) { SDL_ReleaseGPUShader(dev, s); };
        using Shader = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Shader vs(shader(dev, "airframe.vert"), release);
        Shader fs(shader(dev, "airframe.frag", 1), release);
        SDL_GPUVertexBufferDescription layout{0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute attrs[]{{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, p)},
                                       {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, n)},
                                       {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, c)},
                                       {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, offsetof(Vertex, mat)}};
        SDL_GPUGraphicsPipelineCreateInfo ci{};
        ci.vertex_shader = vs.get();
        ci.fragment_shader = fs.get();
        ci.vertex_input_state = {&layout, 1, attrs, 4};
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
        opaque = requireGPU(SDL_CreateGPUGraphicsPipeline(dev, &ci), "Châssis IK04");

        // Blend RGB only. The alpha channel must carry the same temporal
        // exclusion / mirror height as the fuselage, even on a moving blade.
        auto &blend = attachment.blend_state;
        blend.enable_blend = true;
        blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR;
        blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
        blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        ci.depth_stencil_state.enable_depth_write = false;
        spinning = requireGPU(SDL_CreateGPUGraphicsPipeline(dev, &ci), "Hélices IK04");

        Mesh m = ik::airframe();
        const Mesh propeller = ik::rotor();
        bodyCount = Uint32(m.idx.size());
        propellerCount = Uint32(propeller.idx.size());
        const Uint32 base = Uint32(m.v.size());
        for (auto v : propeller.v) {
            v.mat = -1.f; // Rotate about the local hub in airframe.vert.
            m.v.push_back(v);
        }
        for (auto i : propeller.idx)
            m.idx.push_back(base + i);
        vertices = upload(dev, copy, m.v.data(), m.v.size() * sizeof(Vertex));
        indices = upload(dev, copy, m.idx.data(), m.idx.size() * sizeof(unsigned), SDL_GPU_BUFFERUSAGE_INDEX);
    }

    void draw(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass, const Scene &s,
              const SDL_GPUTextureSamplerBinding &shadow, const Pose &body, float arm) const {
        const bool spin = body.rpm > 400.;
        // Build clip coordinates relative to the lens. Centimetre-sized parts
        // would otherwise jump by a pixel several kilometres from the quay.
        const F eye(s.eyeTime);
        struct alignas(16) Transform {
            M projection, model;
            glm::vec4 motors;
        } data{glm::translate(s.vp, eye), glm::mat4_cast(glm::quat(body.q)),
               glm::vec4(arm, spin ? s.eyeTime.w * 48.f : 0.f, 0.f, 0.f)};
        data.projection[3] = glm::vec4(0.f, 0.f, data.projection[3].z, 0.f);
        data.model[3] = glm::vec4(F(body.p) - eye, 1.f);
        SDL_GPUBufferBinding v{vertices, 0}, i{indices, 0};
        auto bind = [&](SDL_GPUGraphicsPipeline *pipe) {
            SDL_BindGPUGraphicsPipeline(pass, pipe);
            SDL_PushGPUVertexUniformData(cmd, 0, &data, sizeof data);
            SDL_PushGPUFragmentUniformData(cmd, 0, &s, sizeof s);
            SDL_BindGPUFragmentSamplers(pass, 0, &shadow, 1);
            SDL_BindGPUVertexBuffers(pass, 0, &v, 1);
            SDL_BindGPUIndexBuffer(pass, &i, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        };
        bind(opaque);
        SDL_DrawGPUIndexedPrimitives(pass, bodyCount, 1, 0, 0, 0);
        if (spin) {
            bind(spinning);
            SDL_SetGPUBlendConstants(pass, {.32f, .32f, .32f, 1.f});
        }
        SDL_DrawGPUIndexedPrimitives(pass, propellerCount, spin ? 24 : 4, bodyCount, 0, 0);
    }
};
} // namespace ik::gpu
