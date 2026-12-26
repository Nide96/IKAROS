#pragma once
#include "gpu/local_light.hpp"
#include <embree4/rtcore.h>
#include <memory>
#include <thread>

// Offline only. Each probe integrates the same paths in the same order,
// regardless of the volume orientation or the number of worker threads.
namespace ik::gpu::local::bake {
constexpr float reach = 64.f;
struct Triangle {
    F a, b, c, albedo;
};

// Cosine sampling is uniform in the unit disc projected on the surface.
// The horizon cuts each vertical chord [-h,h] to [-n.y*h,h]. Retaining
// just that interval avoids spending any secondary rays below the horizon.
// Its area relative to the full disc is the exact weight (1+n.y)/2.
inline F skyDirection(F n, F disc) {
    F horizontal(-n.z, 0.f, n.x);
    float length = glm::length(horizontal);
    F x = length > 0.f ? horizontal / length : F(1.f, 0.f, 0.f);
    F z = glm::cross(x, n);
    float y = .5f * ((1.f - n.y) * disc.z + (1.f + n.y) * disc.y);
    float normal = std::sqrt(std::max(0.f, disc.z * disc.z - y * y));
    return disc.x * x + y * z + normal * n;
}

// Trace in metres around the volume centre, away from kilometre-scale
// coordinates. Keep the unrotated world basis for the six directional lobes.
class Scene {
    std::unique_ptr<RTCDeviceTy, decltype(&rtcReleaseDevice)> device{rtcNewDevice("threads=1"),
                                                                     rtcReleaseDevice};
    std::unique_ptr<RTCSceneTy, decltype(&rtcReleaseScene)> scene{nullptr, rtcReleaseScene};
    std::vector<F> albedo;

    static RTCRay ray(F p, F d) {
        RTCRay r{};
        r.org_x = p.x;
        r.org_y = p.y;
        r.org_z = p.z;
        r.dir_x = d.x;
        r.dir_y = d.y;
        r.dir_z = d.z;
        r.tnear = .0005f;
        r.tfar = reach;
        r.mask = ~0u;
        return r;
    }

  public:
    explicit Scene(const std::vector<Triangle> &triangles) {
        // Fix BVH construction order, including ties on coplanar faces.
        if (!device)
            throw std::runtime_error("Embree device");
        scene.reset(rtcNewScene(device.get()));
        if (!scene)
            throw std::runtime_error("Embree scene");
        rtcSetSceneFlags(scene.get(), RTC_SCENE_FLAG_ROBUST);
        if (!triangles.empty()) {
            std::unique_ptr<RTCGeometryTy, decltype(&rtcReleaseGeometry)> g{
                rtcNewGeometry(device.get(), RTC_GEOMETRY_TYPE_TRIANGLE), rtcReleaseGeometry};
            if (!g)
                throw std::runtime_error("Embree geometry");
            const size_t count = triangles.size();
            static_assert(sizeof(F) == 12);
            auto *vertices = static_cast<F *>(rtcSetNewGeometryBuffer(
                g.get(), RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, sizeof(F), 3 * count));
            auto *indices = static_cast<uint32_t *>(rtcSetNewGeometryBuffer(
                g.get(), RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, 3 * sizeof(uint32_t), count));
            if (!vertices || !indices)
                throw std::runtime_error("Embree buffers");
            albedo.reserve(count);
            for (const auto &t : triangles) {
                *vertices++ = t.a;
                *vertices++ = t.b;
                *vertices++ = t.c;
                albedo.push_back(t.albedo);
            }
            std::iota(indices, indices + 3 * count, 0u);
            rtcCommitGeometry(g.get());
            rtcAttachGeometry(scene.get(), g.get());
        }
        rtcCommitScene(scene.get());
        if (rtcGetDeviceError(device.get()) != RTC_ERROR_NONE)
            throw std::runtime_error("Embree BVH");
    }

    // A finite shadow ray. Ignore the emitting surface itself, never a
    // wall behind it. The scene and both arguments use volume-local metres.
    bool clear(F p, F displacement) const {
        float length = glm::length(displacement);
        if (length <= .003f)
            return true;
        RTCRay r = ray(p, displacement / length);
        r.tfar = length - .002f;
        rtcOccluded1(scene.get(), &r);
        return r.tfar >= 0.f;
    }

    glm::vec4 sample(F p, F d, F disc) const {
        RTCRayHit q{};
        q.ray = ray(p, d);
        q.hit.geomID = RTC_INVALID_GEOMETRY_ID;
        rtcIntersect1(scene.get(), &q);
        if (q.hit.geomID == RTC_INVALID_GEOMETRY_ID)
            return {0.f, 0.f, 0.f, d.y > 0.f ? 1.f : 0.f};

        // Face the hit towards the probe even on a two-sided canvas or
        // vault. A ray exiting the back of a wall must not light its front.
        F n(q.hit.Ng_x, q.hit.Ng_y, q.hit.Ng_z);
        if (glm::dot(n, d) > 0.f)
            n = -n;
        n = glm::normalize(n);
        float weight = .5f * (1.f + n.y);
        if (weight <= 0.f)
            return {};
        RTCRay bounce = ray(p + d * q.ray.tfar + .002f * n, skyDirection(n, disc));
        rtcOccluded1(scene.get(), &bounce);
        if (bounce.tfar < 0.f)
            return {};
        return {albedo[q.hit.primID] * weight, 0.f};
    }
};

struct Directions {
    struct Path {
        F direction, disc;
    };
    std::array<Path, 512> paths;
    std::array<float, 6> weights{};
    static float radicalInverse(unsigned i, unsigned base) {
        float factor = 1.f, value = 0.f;
        while (i) {
            factor /= base;
            value += factor * (i % base);
            i /= base;
        }
        return value;
    }
    static F upper(float height, float turns) {
        float a = turns * float(2 * pi), r = std::sqrt(1.f - height * height);
        return {std::cos(a) * r, height, std::sin(a) * r};
    }
    Directions() {
        // Paired upper/lower samples give exactly half a sky for vertical
        // surfaces in the open. Use a separate sequence for the second leg.
        for (unsigned i = 0; i < paths.size(); ++i) {
            F d = upper((2 * (i / 2) + 1.f) / paths.size(), (i / 2) * .38196601125f);
            if (i & 1)
                d.y = -d.y;
            // Separate Halton subsequences for the upper and lower paths.
            // Using the unmodified index would couple disc radius to parity.
            unsigned k = i / 2 + 7 + (i & 1) * 1379;
            float radius = std::sqrt(radicalInverse(k, 2));
            float phi = float(2 * pi) * radicalInverse(k, 3);
            float x = radius * std::cos(phi), y = radius * std::sin(phi);
            paths[i] = {d, {x, y, std::sqrt(1.f - x * x)}};
            for (unsigned j = 0; j < 3; ++j)
                weights[2 * j + (d[j] < 0.f)] += std::abs(d[j]);
        }
    }
};

inline std::vector<uint8_t> integrate(const Scene &scene, const Volume &v, unsigned workers) {
    const Directions rays;
    std::vector<uint8_t> data(v.bytes());
    workers = std::clamp(workers, 1u, v.ny * v.nz);
    auto stripe = [&](unsigned first) {
        for (unsigned row = first; row < v.ny * v.nz; row += workers)
            for (unsigned x = 0; x < v.nx; ++x) {
                unsigned y = row / v.nz, z = row % v.nz;
                F p = v.point(x, y, z) - v.center;
                std::array<glm::vec4, 6> faces{};
                for (auto [d, disc] : rays.paths) {
                    const auto transfer = scene.sample(p, d, disc);
                    for (unsigned j = 0; j < 3; ++j)
                        faces[2 * j + (d[j] < 0.f)] += std::abs(d[j]) * transfer;
                }
                for (unsigned face = 0; face < faces.size(); ++face) {
                    auto offset = v.index(face, x, y, z);
                    for (unsigned i = 0; i < 4; ++i) {
                        float value = faces[face][i] / rays.weights[face];
                        data[offset + i] = uint8_t(std::round(255.f * std::clamp(value, 0.f, 1.f)));
                    }
                }
            }
    };
    {
        std::vector<std::jthread> pool;
        for (unsigned i = 1; i < workers; ++i)
            pool.emplace_back(stripe, i);
        stripe(0);
    }
    return data;
}
} // namespace ik::gpu::local::bake
