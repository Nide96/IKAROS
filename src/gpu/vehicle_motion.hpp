#pragma once
#include "gpu/device.hpp"

namespace ik::gpu {
// Six codes above the far plane (5900 m -> 248) fit in resolved RGBA8.
// Only the closest visible road vehicles get a tag. Do not spend a second
// full-screen colour target on a handful of moving objects.
struct VehicleMotion {
    static constexpr int count = 6, first = 249;
    struct Pose {
        F center{}, axis{};
        float rank = 0.f, brake = 0.f;
        unsigned instance = 0;
        int model = 0;
    };
    std::array<Pose, count> cars{};
    int size = 0;

    void consider(int model, unsigned instance, F center, F axis, F eye, F direction, float brake = 0.f) {
        F offset = center - eye;
        float depth = glm::dot(offset, direction);
        float distance2 = glm::dot(offset, offset);
        if (depth < 8.f || depth > 170.f || depth * depth < .20f * distance2)
            return;
        // Prefer vehicles in front over those at the edge of the wide FPV lens.
        float rank = 2.f * distance2 - depth * depth;
        if (size == count && rank >= cars.back().rank)
            return;
        int i = size < count ? size++ : count - 1;
        while (i > 0 && rank < cars[i - 1].rank) {
            cars[i] = cars[i - 1];
            --i;
        }
        cars[i] = {center, axis, rank, brake, instance, model};
    }

    // A brake value is in [0,1]. Pack the slot in a disjoint interval
    // without enlarging the shared 32-byte instance format or changing GL.
    static float encode(int slot, float brake) { return 2.f * float(slot + 1) + brake; }

    struct alignas(16) Sample {
        glm::vec4 flow{0};   // previous minus current UV, previous alpha code, confidence
        glm::vec4 bounds{0}; // centre UV, squared radius in pixels, unused
    };
    using Samples = std::array<Sample, count>;
};
} // namespace ik::gpu
