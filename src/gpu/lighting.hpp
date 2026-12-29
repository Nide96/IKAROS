#pragma once
#include "gpu/indirect.hpp"
#include "gpu/local_light.hpp"

namespace ik::gpu {
// Fragment slot 1. Do not extend Scene: the lake and the vegetation append
// their own data after it. Both depths are in Vulkan's [0,1] range.
struct alignas(16) LightField {
    M closeVP{1};
    glm::vec4 grid{}, params{};
    glm::vec4 origin{}, inverseExtent{}, halfExtent{};
    glm::vec4 quality{}; // Near relief, penumbra, local fade start and end (m)
    // The local texture covers a short section of a street. Don't switch
    // volumes while a pixel in the current one can still contribute.
    bool select(const local::Volume &v, F eye) {
        F outside = glm::max(glm::abs(v.coordinates(eye)) - v.halfSize(), F(0.f));
        const float bias = v.normalBias();
        // A visible receiver may lie just outside the box when its normal
        // moves the lookup inside. Leave that margin to the shader fade.
        if (glm::dot(outside, outside) >= (v.reach + bias) * (v.reach + bias)) {
            origin.w = 0.f;
            return false;
        }
        // Preserve the original 32 to 56 metre fade for every legacy zone.
        quality.z = v.reach * 4.f / 7.f;
        quality.w = v.reach;
        origin = {v.center, bias};
        inverseExtent = {1.f / (v.pitch * v.dimensions()), v.axis.x};
        halfExtent = {v.halfSize(), v.axis.y};
        return true;
    }
    void configure(const indirect::Domain &d) {
        origin.w = 0.f;
        grid = {d.center, 1.f / d.inner, 1.f / d.outer};
        params = {255.f * d.heightStep, d.id == indirect::lake.id ? 14.f : 28.f, .65f,
                  std::min(1.75f, d.inner / indirect::side * .52f)};
    }
};
static_assert(sizeof(LightField) == 160 && offsetof(LightField, quality) == 144 &&
              offsetof(LightField, grid) == 64 && offsetof(LightField, origin) == 96);

inline constexpr int nearSide = 1536;
inline constexpr float nearRadius = 48.f, recenterDistance = 14.f;
// The local cascade fades out at 32 m inside a 48 m half-width.
// Stagger the two static depth passes when there is still at least a
// metre for filter taps and texel snapping. Never defer a sun change.
inline constexpr float sharedFrameDistance = 15.f;
inline constexpr bool updateNearShadow(float offset, bool sunChanged, bool drawingFar) {
    return sunChanged || offset > (drawingFar ? sharedFrameDistance : recenterDistance);
}
inline M solarMatrix(F eye, F sun, float radius = 320.f, int resolution = 3072) {
    M orientation = glm::lookAt(F(0), -sun, F(0, 1, 0));
    float step = 2.f * radius / resolution;
    F p = glm::round((glm::mat3(orientation) * eye) / step) * step;
    return glm::orthoRH_ZO(-radius, radius, -radius, radius, 0.f, 2600.f) *
           glm::translate(M(1), -p - F(0, 0, 1300)) * orientation;
}
} // namespace ik::gpu
