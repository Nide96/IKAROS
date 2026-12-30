#include "paris_arbres.hpp"
#include <bitset>
#include <cstring>
#include <iostream>

using namespace ik;

static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

static std::vector<QuayVertex> crown(unsigned shape, bool near) {
    const auto mesh = canopy::tree(shape, near);
    check(!mesh.empty() && mesh.size() % 3 == 0 && mesh.size() <= 3u * (near ? 826 : 338),
          "Budget de triangles dépassé");
    std::vector<QuayVertex> leaves;
    std::bitset<256> phases;
    float height = 0.f;
    F centre{};
    unsigned ring = 0, roots = 0;
    for (size_t i = 0; i < mesh.size(); ++i) {
        const auto &v = mesh[i];
        check(glm::length(v.p - F(0, 5, 0)) <= 5.5f, "Sommet hors du volume de référence");
        const F normal = F(v.n[0], v.n[1], v.n[2]) / 127.f;
        check(std::abs(glm::length(normal) - 1.f) < .008f, "Normale invalide");
        height = std::max(height, v.p.y);
        if (i % 3 == 0)
            check(glm::length(glm::cross(mesh[i + 1].p - v.p, mesh[i + 2].p - v.p)) > 1.e-6f,
                  "Triangle dégénéré");
        if (v.id < canopy::firstSpray) {
            check(v.id == canopy::genus(shape) && v.params, "Rayon ou essence du bois incorrect");
            if (v.p.y > 0 && v.p.y < .25f && v.params >= 145)
                ++roots;
            if (v.p.y == 1.30f) {
                // Invert the normal offset used for the individual girth.
                const float radius = v.params / 255.f;
                const F axis = v.p - normal * radius;
                if (!ring)
                    centre = axis;
                check(std::abs(radius - .22f) < .002f && glm::distance(axis, centre) < .004f,
                      "Rayon de référence incorrect");
                ++ring;
            }
            continue;
        }
        check(v.id == canopy::firstSpray + canopy::forms[shape].mask, "Mauvais motif de feuillage");
        if (leaves.size() % 6 == 0) {
            check(!phases.test(v.params), "Deux rameaux ont la même phase");
            phases.set(v.params);
        } else
            check(v.params == leaves.back().params, "Cassure de phase sur un rameau");
        leaves.push_back(v);
    }
    check(!near || roots >= 6, "Départ des racines manquant");
    check(!near || ring >= 10, "Anneau de mesure manquant");
    check(std::abs(height - 10.f) < 1.e-4f && leaves.size() == 80 * 6, "Houppier incomplet");
    for (size_t i = 0; i < leaves.size(); i += 12) {
        auto hinge = [&](size_t j) { return .5f * (leaves[j].p + leaves[j + 1].p); };
        check(glm::distance(hinge(i), hinge(i + 6)) < 1.e-5f, "Rameaux détachés de leur branche");
    }
    return leaves;
}

int main() {
    for (unsigned k = 0; k < canopy::shapes; ++k) {
        auto near = crown(k, true), far = crown(k, false);
        check(!std::memcmp(near.data(), far.data(), near.size() * sizeof(QuayVertex)),
              "Le feuillage change avec la distance");
    }
    std::cout << "Paris • " << canopy::shapes << " silhouettes, 80 rameaux identiques aux deux distances\n";
}
