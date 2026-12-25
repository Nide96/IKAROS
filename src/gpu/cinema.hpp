#pragma once
#include "gpu/device.hpp"

namespace ik::gpu {
// Independent render passes. Both are skipped in FPV and write no
// history, so a moving object cannot leave a coloured halo on a wall.
class Cinema {
    SDL_GPUDevice *dev = nullptr;
    SDL_GPUGraphicsPipeline *contact = nullptr, *grade = nullptr;
    SDL_GPUSampler *linear = nullptr, *point = nullptr;
    SDL_GPUGraphicsPipeline *pipeline(const char *file, int bindings, SDL_GPUTextureFormat format,
                                      Uint32 outputs = 1) {
        auto release = [this](SDL_GPUShader *s) { SDL_ReleaseGPUShader(dev, s); };
        using Owned = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Owned vs(shader(dev, "temporal.vert", 0, 0), release), fs(shader(dev, file, bindings, 1), release);
        SDL_GPUColorTargetDescription output[2]{};
        output[0].format = output[1].format = format;
        SDL_GPUGraphicsPipelineCreateInfo ci{};
        ci.vertex_shader = vs.get();
        ci.fragment_shader = fs.get();
        ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        ci.target_info.num_color_targets = outputs;
        ci.target_info.color_target_descriptions = output;
        return requireGPU(createGraphicsPipeline(dev, &ci), file);
    }

  public:
    static constexpr auto format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
    static constexpr int shadowSide = 3072;
    Cinema() = default;
    Cinema(const Cinema &) = delete;
    Cinema &operator=(const Cinema &) = delete;
    ~Cinema() {
        for (auto *p : {contact, grade})
            if (p)
                SDL_ReleaseGPUGraphicsPipeline(dev, p);
        for (auto *s : {linear, point})
            if (s)
                SDL_ReleaseGPUSampler(dev, s);
    }
    void prepare(SDL_GPUDevice *device, SDL_GPUTextureFormat colour, SDL_GPUSampleCount samples) {
        if (grade)
            return;
        dev = device;
        if (!SDL_GPUTextureSupportsFormat(dev, format, SDL_GPU_TEXTURETYPE_2D,
                                          SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
            throw std::runtime_error("Cinématique • texture flottante non disponible");
        SDL_GPUSamplerCreateInfo ci{};
        ci.address_mode_u = ci.address_mode_v = ci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        ci.min_filter = ci.mag_filter = SDL_GPU_FILTER_NEAREST;
        point = requireGPU(SDL_CreateGPUSampler(dev, &ci), "Profondeur de contact");
        ci.min_filter = ci.mag_filter = SDL_GPU_FILTER_LINEAR;
        linear = requireGPU(SDL_CreateGPUSampler(dev, &ci), "Lumière indirecte");
        bool single = samples == SDL_GPU_SAMPLECOUNT_1;
        contact = pipeline(single ? "cinema_occlusion_single.frag" : "cinema_occlusion.frag", 3, format, 2);
        grade = pipeline(single ? "cinema_grade_single.frag" : "cinema_grade.frag", 4, colour);
    }
    void resolve(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *scene, SDL_GPUTexture *depth,
                 SDL_GPUTexture *field, SDL_GPUTexture *bounce, SDL_GPUTexture *dst, Uint32 w, Uint32 h, Uint32 ow, Uint32 oh,
                 const Scene &view, SDL_GPUTextureSamplerBinding shade, float fov, bool alpine, bool blue, float wet) const {
        const M &vp=view.vp;
        const F sun(view.sunLight);
        auto direction = vp * glm::vec4(sun, 0.f);
        glm::vec2 solar(.5f);
        float beam = 0.f;
        if (direction.w > .05f && !blue) {
            solar += glm::vec2(direction.x, -direction.y) * (.5f / direction.w);
            auto edge = glm::abs(solar - .5f);
            beam = (1.f - wet) * (1.f - glm::smoothstep(.405f, .5f, std::max(edge.x, edge.y)));
        }
        // Build rays in camera space first to avoid subtracting kilometre
        // coordinates when tracing through a small arch or between trees.
        glm::mat3 rows;
        for (int i=0;i<3;++i)
            rows[i]=F(vp[i].x,vp[i].y,vp[i].w);
        const auto rays=glm::inverse(rows);
        struct alignas(16) Params {
            glm::vec4 extent, projection, disc, output;
            M rayToSun;
            glm::vec4 light;
        } data{{w, h, 1.f / w, 1.f / h},
               {.5f * h / std::tan(.5f * glm::radians(fov)), .038f, .038f / (alpine ? 3100.f : 5900.f), 0.f},
               {solar, beam, blue ? 1.f : 0.f},
               {1.f / ow, 1.f / oh, wet, alpine ? 1.f : 0.f},
               view.sunVP*glm::translate(M(1), F(view.eyeTime))*M(rays),
               {glm::transpose(rays)*sun,view.eyeTime.y}};
        static_assert(sizeof(data) == 144);
        SDL_GPUTextureSamplerBinding bindings[] = {{scene, linear}, {depth, point}, shade, {bounce,linear}};
        auto draw = [&](SDL_GPUGraphicsPipeline *pipe, SDL_GPUTexture *out, Uint32 n, SDL_GPUTexture *other=nullptr) {
            SDL_GPUColorTargetInfo targets[2]{};
            for(auto &t:targets) {
                t.load_op=SDL_GPU_LOADOP_DONT_CARE;
                t.store_op=SDL_GPU_STOREOP_STORE;
            }
            targets[0].texture=out;
            targets[1].texture=other;
            auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, targets, other?2:1, nullptr), "Lumière cinématique");
            SDL_BindGPUGraphicsPipeline(pass, pipe);
            SDL_PushGPUFragmentUniformData(cmd, 0, &data, sizeof data);
            SDL_BindGPUFragmentSamplers(pass, 0, bindings, n);
            SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
            SDL_EndGPURenderPass(pass);
        };
        draw(contact, field, 3, bounce);
        bindings[2]={field,linear};
        draw(grade, dst, 4);
    }
};
} // namespace ik::gpu
