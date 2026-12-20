#pragma once
#include "paris_arbres.hpp"

namespace ik::perthBoughs {
// The IKS archive keeps the trunk and three icosahedra for each outer tree.
// Use their original centres, extents and colours as a scaffold. Keep these
// closed shapes in Metro::load for flight contacts and out of the near view.
constexpr float closeRange = 78.f, reflectionRange = 42.f;
inline std::vector<QuayVertex> build(const std::vector<QuayVertex> &source, unsigned type, bool close) {
    constexpr unsigned trunk = 18, lobe = 60;
    if (source.size() != trunk + 3 * lobe || source.front().id != 0 || source[trunk].id != 6)
        return source;
    using canopy::Branches;
    using canopy::U;
    Branches wood{{}, 0, type, close};
    Branches leaves{{}, 7253u + type * 173u, type, close};
    const F joint(.15f, 3.17f, -.013f);
    if (close)
        wood.trunk(joint);
    else
        wood.vertices.assign(source.begin(), source.begin() + trunk);
    for (unsigned k = 0; k < 3; ++k) {
        const auto *faces = &source[trunk + k * lobe];
        F tip(0.f), lo(1000.f), hi(-1000.f), green(0.f);
        for (unsigned j = 0; j < lobe; ++j) {
            const auto &v = faces[j];
            tip += v.p;
            lo = glm::min(lo, v.p);
            hi = glm::max(hi, v.p);
            green += F(v.rgb[0], v.rgb[1], v.rgb[2]);
        }
        tip /= float(lobe);
        green *= F(1.38f, 1.49f, 1.29f) / float(lobe);
        const F radius = (hi - lo) * .5f;
        const F lateral = Branches::radial(float(k) * 2.4f + .72f * type);
        if (close) {
            F bend = glm::mix(joint, tip, .47f) + lateral * .41f + .17f * U;
            wood.stem(joint, bend, .178f, .103f, 6);
            wood.stem(bend, tip, .108f, .063f, 5);
        } else {
            // A tapered limb in two triangles. Nine cutouts per lobe keep
            // the entire distant silhouette within the old 66 triangles.
            F across = glm::normalize(glm::cross(tip - joint, lateral));
            F n = glm::normalize(glm::cross(tip - joint, across));
            auto vertex = [&](float side, float t) {
                F p = glm::mix(joint, tip, t) + side * (.18f - .117f * t) * across;
                return Branches::vertex(p, n, wood.bark(), .5f + .5f * side, t, 0, 0.f);
            };
            wood.quad(vertex(-1, 0), vertex(1, 0), vertex(-1, 1), vertex(1, 1));
        }
        // A spiral wraps around each lobe, including the underside seen in
        // low FPV. Share every primary spray, down to its UVs, across LODs.
        for (unsigned j = 0; j < 9; ++j) {
            float y = (float(j) - 4.f) * .22f + .064f * leaves.signedUnit();
            float azimuth = 2.399963f * j + .77f * k + .46f * type + .21f * leaves.signedUnit();
            F radial = Branches::radial(azimuth);
            F dir = glm::normalize(radius * (radial * std::sqrt(1.f - y * y) + y * U));
            F x = glm::normalize(glm::cross(dir, U)), z = glm::cross(dir, x);
            float tilt = .84f * leaves.signedUnit();
            F side = std::cos(tilt) * x + std::sin(tilt) * z;
            float length = glm::length(radius * dir) * (1.01f + .07f * leaves.signedUnit());
            F color = green * (1.f + .11f * leaves.signedUnit());
            leaves.spray(tip, dir, side, length * .64f, length, color);
            if (close) {
                // Add a crossing, slightly weeping lateral fork inside the
                // silhouette instead of inflating the tree at the LOD switch.
                F twig = tip + length * (.23f * dir + .095f * side);
                wood.stem(tip, twig, .058f, .021f, 3);
                F out = glm::normalize(dir + .38f * side - .16f * U);
                leaves.spray(twig, out, glm::normalize(glm::cross(out, side)), length * .44f, length * .72f,
                             color * .97f);
                // This flag lets both shaders fade only the inner fork
                // before the mesh switches to the persistent outer sprays.
                for (auto v = leaves.vertices.end() - 6; v != leaves.vertices.end(); ++v)
                    v->params = 255;
            }
        }
    }
    for (auto &v : wood.vertices) {
        v.id = 0;
        v.params = 255;
    }
    auto &mesh = wood.vertices;
    mesh.insert(mesh.end(), leaves.vertices.begin(), leaves.vertices.end());
    return std::move(mesh);
}
} // namespace ik::perthBoughs
