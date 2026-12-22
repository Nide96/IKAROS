#pragma once
#include "gpu/indirect.hpp"

namespace ik::gpu {
// Fragment slot 1. Do not extend Scene: the lake and the vegetation append
// their own data after it. Both depths are in Vulkan's [0,1] range.
struct alignas(16) LightField {
    M closeVP{1};
    glm::vec4 grid{}, params{};
    void configure(const indirect::Domain &d) {
        grid = {d.center, 1.f / d.inner, 1.f / d.outer};
        params = {255.f * d.heightStep, d.id == indirect::lake.id ? 14.f : 28.f, .65f,
                  std::min(1.75f, d.inner / indirect::side * .52f)};
    }
};
static_assert(sizeof(LightField) == 96 && offsetof(LightField, grid) == 64);

inline constexpr int nearSide = 1536;
inline constexpr float nearRadius = 48.f, recenterDistance = 14.f;
inline M solarMatrix(F eye, F sun, float radius = 320.f, int resolution = 3072) {
    M orientation = glm::lookAt(F(0), -sun, F(0, 1, 0));
    float step = 2.f * radius / resolution;
    F p = glm::round((glm::mat3(orientation) * eye) / step) * step;
    return glm::orthoRH_ZO(-radius, radius, -radius, radius, 0.f, 2600.f) *
           glm::translate(M(1), -p - F(0, 0, 1300)) * orientation;
}
} // namespace ik::gpu
