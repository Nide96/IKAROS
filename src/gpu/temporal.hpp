#pragma once
#include "gpu/device.hpp"
#include "gpu/pilot.hpp"
#include "gpu/vehicle_motion.hpp"

namespace ik::gpu {
// Keep the state machine independent of the GPU so camera cuts and
// reprojection can be exercised at the actual city coordinates in tests.
struct TemporalHistory {
    struct Frame {
        M vp{1};
        F eye{}, direction{}, vertical{};
        double time{};
        float fov{};
        int lighting{}, weather{};
        bool paris{}, demo{}, crashed{}, christmas{};
        int viewId = 1;
        VehicleMotion vehicles{};

        bool follows(const Frame &old) const {
            return viewId == old.viewId && christmas == old.christmas && paris == old.paris &&
                   demo == old.demo && !crashed && !old.crashed && lighting == old.lighting &&
                   weather == old.weather && time >= old.time && time - old.time <= .20 &&
                   abs(fov - old.fov) < 5.f && glm::distance(eye, old.eye) < 6.f &&
                   glm::dot(direction, old.direction) > .95f && glm::dot(vertical, old.vertical) > .95f;
        }
    };
    bool reuse = false, active = false;
    uint64_t accumulated = 0;
    unsigned write = 0;
    Frame current{}, previous{};

    void invalidate() { reuse = active = false; }

    void advance(const Frame &next) {
        // Redrawing a paused frame must read the same predecessor rather
        // than repeatedly blending the image with itself.
        if (active && next.time == current.time && next.vp == current.vp && next.eye == current.eye &&
            next.lighting == current.lighting && next.weather == current.weather &&
            next.christmas == current.christmas && next.paris == current.paris && next.demo == current.demo &&
            next.crashed == current.crashed && next.viewId == current.viewId)
            return;
        previous = current;
        current = next;
        reuse = active && current.follows(previous);
        if (reuse)
            ++accumulated;
        write ^= 1;
        active = true;
    }

    // Estimate a rigid screen-space translation at the vehicle centre.
    // Use the poses from the actual history frames, even after a pause.
    // Draw order and LOD are not identities. Reject ambiguous matches,
    // discontinuities and turns where a translation cannot describe the body.
    VehicleMotion::Samples vehicleFlow(float width, float height) const {
        VehicleMotion::Samples result{};
        double dt = current.time - previous.time;
        if (!reuse || dt < 0. || dt > .05)
            return result;
        const float reach = .04f + 32.f * float(dt);
        auto project = [](const Frame &f, F center) { return f.vp * glm::vec4(center - f.eye, 0.f); };
        const float focal = .5f * height * glm::length(F(current.vp[0].y, current.vp[1].y, current.vp[2].y));
        for (int i = 0; i < current.vehicles.size; ++i) {
            const auto &car = current.vehicles.cars[i];
            int match = -1;
            for (int j = 0; j < previous.vehicles.size; ++j) {
                const auto &candidate = previous.vehicles.cars[j];
                if (car.model != candidate.model || glm::distance(car.center, candidate.center) > reach ||
                    glm::distance(car.axis, candidate.axis) > .09f)
                    continue;
                if (match >= 0) {
                    match = -1;
                    break;
                }
                match = j;
            }
            if (match < 0)
                continue;
            const auto &old = previous.vehicles.cars[match];
            auto a = project(previous, old.center);
            auto b = project(current, car.center);
            if (a.w < 8.f || b.w < 8.f || focal < 1.f)
                continue;
            F2 delta = (F2(a) / a.w - F2(b) / b.w) * F2(.5f, -.5f);
            float travel = glm::length(delta * F2(width, height));
            float radius = 3.2f * focal / (b.w - 2.7f);
            float error = radius * (glm::distance(old.axis, car.axis) + std::abs(a.w / b.w - 1.f) +
                                    travel / focal + glm::distance(current.vertical, previous.vertical) +
                                    glm::radians(std::abs(current.fov - previous.fov)));
            if (travel > 32.f || error >= 3.f)
                continue;
            float trust = (1.f - error / 3.f) * (1.f - travel / 32.f);
            result[i].flow = {delta, float(VehicleMotion::first + match), trust};
            result[i].bounds = {F2(.5f) + F2(b) / b.w * F2(.5f, -.5f), radius * radius, 0.f};
        }
        return result;
    }

    glm::mat3 rayBasis() const {
        // A perspective camera transforms directions into (clip X, Y, W).
        // Invert only these three rotation/scale rows. Inverting the full
        // world VP loses subpixel precision at km distances with zNear=38 mm.
        glm::mat3 basis;
        for (int i = 0; i < 3; ++i)
            basis[i] = F(current.vp[i].x, current.vp[i].y, current.vp[i].w);
        return glm::inverse(basis);
    }

    // Intersect an eye ray with the exact y=0 plane. Unlike city geometry,
    // no logarithmic depth quantization or extra depth texture is necessary.
    glm::vec4 waterPlane() const { return glm::vec4(glm::transpose(rayBasis())[1], -current.eye.y); }

    M reprojection() const {
        M rotation = previous.vp;
        rotation[3] = glm::vec4(0.f);
        M clip = rotation * M(rayBasis());
        clip[3] = rotation * glm::vec4(current.eye - previous.eye, 0.f);
        return clip;
    }
};

// One SDR resolve, two alternating histories. No GPU readback or per-frame
// allocation. Direct presentation needs opaque alpha for the HUD and PNG.
// The film pass uses RGB only and can read the fresh history in place.
class Temporal : public TemporalHistory {
    SDL_GPUDevice *dev = nullptr;
    SDL_GPUTextureFormat color{};
    SDL_GPUGraphicsPipeline *filter = nullptr;
    SDL_GPUSampler *linear = nullptr;
    SDL_GPUTexture *present = nullptr, *images[2]{};
    bool historyOnly = false;
    Uint32 width = 0, height = 0;

    void releaseTargets() {
        for (auto **slot : {&present, &images[0], &images[1]}) {
            if (*slot)
                SDL_ReleaseGPUTexture(dev, *slot);
            *slot = nullptr;
        }
        invalidate();
    }

  public:
    Temporal() = default;
    Temporal(const Temporal &) = delete;
    Temporal &operator=(const Temporal &) = delete;
    ~Temporal() {
        releaseTargets();
        if (linear)
            SDL_ReleaseGPUSampler(dev, linear);
        if (filter)
            SDL_ReleaseGPUGraphicsPipeline(dev, filter);
    }
    void init(SDL_GPUDevice *device, SDL_GPUTextureFormat format, bool film = false) {
        if (filter)
            return;
        dev = device;
        color = format;
        historyOnly = film;
        SDL_GPUSamplerCreateInfo sample{};
        sample.min_filter = sample.mag_filter = SDL_GPU_FILTER_LINEAR;
        sample.address_mode_u = sample.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        linear = requireGPU(SDL_CreateGPUSampler(dev, &sample), "Filtre temporel");
        SDL_GPUColorTargetDescription outputs[2]{};
        outputs[0].format = outputs[1].format = color;
        auto release = [this](SDL_GPUShader *s) { SDL_ReleaseGPUShader(dev, s); };
        using Owned = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Owned vs(shader(dev, "temporal.vert", 0, 0), release),
            fs(shader(dev, historyOnly ? "temporal_film.frag" : "temporal.frag", 2, 1), release);
        SDL_GPUGraphicsPipelineCreateInfo ci{};
        ci.vertex_shader = vs.get();
        ci.fragment_shader = fs.get();
        ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        ci.target_info.num_color_targets = historyOnly ? 1 : 2;
        ci.target_info.color_target_descriptions = outputs;
        filter = requireGPU(createGraphicsPipeline(dev, &ci), "Anticrénelage temporel");
    }

    SDL_GPUTexture *begin(Uint32 w, Uint32 h) {
        if (width != w || height != h || !images[1]) {
            releaseTargets();
            SDL_GPUTextureCreateInfo ci{};
            ci.type = SDL_GPU_TEXTURETYPE_2D;
            ci.format = color;
            ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
            ci.width = w;
            ci.height = h;
            ci.layer_count_or_depth = ci.num_levels = 1;
            for (auto **slot : {&present, &images[0], &images[1]})
                *slot = requireGPU(SDL_CreateGPUTexture(dev, &ci), "Historique temporel");
            width = w;
            height = h;
        }
        return present;
    }

    // Only the untimed QA path downloads this texture. Its alpha carries
    // the current depth, unchanged by the resolve.
    SDL_GPUTexture *latest() const { return active ? images[write] : nullptr; }

    SDL_GPUTexture *resolve(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *dst, const Scene &scene, const Pilot &p,
                            const VehicleMotion &motion, bool adaptive) {
        advance({scene.vp, p.eye, p.dir, p.vertical, p.sceneTime(), p.fov, p.renderLight(), p.renderWeather(), p.f.paris,
                 p.demo, p.renderFlight().crashed, p.christmas, p.viewId(), motion});
        struct alignas(16) Params {
            M previousClip;
            glm::vec4 extent, state, water;
            VehicleMotion::Samples vehicles;
        } data{reuse ? reprojection() : M(1), glm::vec4(width, height, 1.f / width, 1.f / height),
               glm::vec4(float(reuse), .73f, float(current.time - previous.time), float(adaptive)),
               waterPlane(), vehicleFlow(width, height)};
        static_assert(offsetof(Params, vehicles) == 112 && sizeof(Params) == 304);
        SDL_GPUColorTargetInfo target[2]{};
        target[0].texture = dst;
        target[1].texture = images[write];
        for (auto &t : target) {
            t.load_op = SDL_GPU_LOADOP_DONT_CARE;
            t.store_op = SDL_GPU_STOREOP_STORE;
        }
        auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, historyOnly ? target + 1 : target,
                                                       historyOnly ? 1 : 2, nullptr), "Reprojection");
        SDL_BindGPUGraphicsPipeline(pass, filter);
        SDL_PushGPUFragmentUniformData(cmd, 0, &data, sizeof data);
        SDL_GPUTextureSamplerBinding inputs[] = {{present, linear},
                                                 {reuse ? images[1 - write] : present, linear}};
        SDL_BindGPUFragmentSamplers(pass, 0, inputs, 2);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
        return historyOnly ? images[write] : dst;
    }
};
} // namespace ik::gpu
