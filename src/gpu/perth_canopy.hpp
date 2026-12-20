#pragma once
#include "paris_arbres.hpp"

namespace ik::gpu::perthCanopy {
// The six detailed IKG1 broadleaves contain a solid hull per crown lobe
// and small six-triangle fans on its surface. Each fan carries the native
// leaf colour, normal, centre and spread. No need to fit a generic tree.
inline bool fan(const QuayVertex *v) {
    for (unsigned j = 0; j < 6; ++j) {
        const auto *face = v + 3 * j;
        if (face->id != 6 || face->p != v->p || face[2].p != v[3 * ((j + 1) % 6) + 1].p)
            return false;
    }
    return true;
}

inline void openCrown(std::vector<QuayVertex> &mesh, unsigned type) {
    canopy::Branches model{{}, 0, type, true};
    auto &out = model.vertices;
    out.reserve(mesh.size());
    for (const auto &v : mesh)
        if (!v.id)
            out.push_back(v);
    const size_t wood = out.size();
    if (!wood)
        return;
    for (size_t i = 0; i + 18 <= mesh.size(); i += 3) {
        const auto *v = mesh.data() + i;
        if (!fan(v))
            continue;
        i += 15;
        // Attach the two sprays at the nearest vertex of the original
        // branch. Crossing their planes keeps coverage from above in FPV.
        const F center = v->p;
        float distance2 = std::numeric_limits<float>::max();
        F base{};
        for (size_t j = 0; j < wood; ++j) {
            F d = center - out[j].p;
            if (float dd = glm::dot(d, d); dd < distance2) {
                base = out[j].p;
                distance2 = dd;
            }
        }
        if (distance2 < 1.e-6f)
            continue;
        float radius = 0.f;
        for (int j = 0; j < 6; ++j)
            radius += glm::length(v[3 * j + 1].p - center) / 6.f;
        F axis = glm::normalize(center - base);
        F side = glm::normalize(glm::cross(axis, abs(axis.y) > .89f ? F(1, 0, 0) : canopy::U));
        F across = glm::cross(axis, side);
        float twist = float(unit(unsigned(i) + type * 231) * pi);
        F normal = F(v->n[0], v->n[1], v->n[2]) / 127.f;
        F tint = F(v->rgb[0], v->rgb[1], v->rgb[2]) * F(1.33f, 1.48f, 1.13f);
        const float reach = std::sqrt(distance2) + .89f * radius;
        for (int j = 0; j < 2; ++j) {
            float a = twist + j * 1.43f;
            F lateral = side * cosf(a) + across * sinf(a);
            F tip = base + axis * reach + (j ? .15f : -.15f) * radius * glm::cross(axis, lateral);
            auto vertex = [&](float u, float t) {
                float x = u * 2.f - 1.f;
                F p = glm::mix(base, tip, t) + lateral * (x * radius * 1.04f);
                F n = glm::normalize(normal + .32f * x * lateral + .23f * t * axis);
                return canopy::Branches::vertex(p, n, tint * (.68f + t * .43f), u, t,
                                                canopy::firstSpray + type, 0.f);
            };
            model.quad(vertex(0, 0), vertex(1, 0), vertex(0, 1), vertex(1, 1));
        }
    }
    // Unknown template revisions keep their original, complete crown.
    if (out.size() > wood)
        mesh.swap(out);
}
} // namespace ik::gpu::perthCanopy
