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

// Only the moving depth map is redrawn at every pose. All its receivers
// fade out by 32 m (sceneVisibility and hullVisibility). In the reflection
// a hull above y=-.01 is at most 2 cm closer to the reflected camera than
// to the real one. Keep another metre for that, the 5.5 cm normal offset,
// both PCF rings, bilinear filtering and roundoff. Orthographic projection
// preserves this bound along each light-space axis, at any caster depth.
struct MovingShadowArea {
    M culling;
    glm::ivec2 lo{}, hi;
    MovingShadowArea(const M &vp, F eye, int side) : culling(vp), hi(side) {
        if (eye.y < 0.f || side < nearSide)
            return;
        const F2 centre(vp * glm::vec4(eye, 1));
        if (!glm::all(glm::lessThan(glm::abs(centre), F2(.34f))))
            return; // Unexpected anchor. Keep the entire footprint.
        constexpr float radius = 33.f / nearRadius;
        const F2 uv = F2(.5f) + centre * F2(.5f, -.5f);
        lo = glm::max(glm::ivec2(0), glm::ivec2(glm::floor((uv - .5f * radius) * float(side))));
        hi = glm::min(glm::ivec2(side), glm::ivec2(glm::ceil((uv + .5f * radius) * float(side))));
        // Enclose the rounded scissor in the CPU clip volume. Never use
        // this matrix for drawing, as the static and moving texels coincide.
        const float scale = 1.f / (radius + 2.f / side);
        culling = glm::scale(M(1), F(scale, scale, 1)) * glm::translate(M(1), F(-centre, 0)) * vp;
    }
};
} // namespace ik::gpu
