#pragma once
#include "mesh.hpp"

namespace ik::gpu {
inline Frustum railView(const M &vp) {
    Frustum view(vp);
    view.planes[4] = glm::transpose(vp)[2]; // Vulkan clip Z is [0,w].
    return view;
}

// A coach, cab or moving door leaf has its own mesh in each LOD. Keep
// the bounds in model space so the mirror and sun can test the same poses.
struct RailBounds {
    F center{}, half{};
    RailBounds() = default;
    explicit RailBounds(const Mesh &mesh) {
        F lo = mesh.v.front().p, hi = lo;
        for (const auto &v : mesh.v) {
            lo = glm::min(lo, v.p);
            hi = glm::max(hi, v.p);
            // actor.vert rotates wheels about the axle, then steers the
            // front pair. Bound both rotations by a sphere around the hub.
            const int material = int(v.mat + .5f);
            if (material == 6 || material == 7) {
                const bool vintage = v.mat == 6.25f || v.mat == 7.25f;
                const F hub(glm::sign(v.p.x) * (vintage ? .63f : .8475f), -.47f,
                            (material == 6 ? 1.f : -1.f) * (vintage ? 1.20f : 1.29f));
                const F span(glm::distance(v.p, hub));
                lo = glm::min(lo, hub - span);
                hi = glm::max(hi, hub + span);
            }
        }
        center = (lo + hi) * .5f;
        // Leave room for float rounding at city coordinates.
        half = (hi - lo) * .5f + F(.03f);
    }

    bool visible(const Frustum &view, const auto &pose) const {
        // Match worldPosition in actor.vert, including grade in axis.y.
        const F axis(pose.axis), side(axis.z, 0.f, -axis.x);
        F p = F(pose.pivot) + side * center.x + U * center.y + axis * center.z;
        F extent = glm::abs(side) * half.x + U * half.y + glm::abs(axis) * half.z;
        return view.intersects({p, extent, 0, 0});
    }
};
} // namespace ik::gpu
