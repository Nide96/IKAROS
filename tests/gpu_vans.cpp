#include "paris_vans.hpp"
#include <stdexcept>

using namespace ik;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void inspect(int variant, bool detailed) {
    Mesh m = parisVan(variant, detailed);
    check(!m.idx.empty() && m.idx.size() % 3 == 0, "Maillage de véhicule vide ou tronqué");
    const size_t triangles = m.idx.size() / 3;
    std::cout << "Variante " << variant << (detailed ? " proche " : " lointaine ") << triangles
              << " triangles\n";
    check(triangles <= (detailed ? 1700 : 300), "Budget des véhicules dépassé");
    F lo(100), hi(-100);
    bool wheels[2][2]{}, bulbs[2][2]{}, glass = false;
    for (unsigned index : m.idx) {
        check(index < m.v.size(), "Indice de véhicule invalide");
        auto [p, n, c, mat] = m.v[index];
        check(std::isfinite(glm::length(p)) && std::isfinite(glm::length(c)) &&
                  abs(glm::length(n) - 1.f) < .001f,
              "Sommet non fini ou normale invalide");
        lo = glm::min(lo, p);
        hi = glm::max(hi, p);
        if (mat == 6 || mat == 7) {
            // Same rotation centre and radius as actor.vert at every wheel angle.
            float radius = glm::length(F2(p.y + .47f, p.z - (mat == 6 ? 1.29f : -1.29f)));
            check(radius <= .3201f && abs(p.x) > .74f, "Axe de roue décalé");
            if (radius > .319f)
                wheels[mat == 6][p.x > 0] = true;
        }
        if ((mat == 2 || mat == 3) && abs(p.x) > .37f && abs(p.y + .061f) < .10f &&
            abs(p.z - (mat == 2 ? 2.198f : -2.198f)) < .002f)
            bulbs[mat == 2][p.x > 0] = true;
        glass |= mat == 1;
    }
    for (size_t i = 0; i < m.idx.size(); i += 3) {
        const auto &a = m.v[m.idx[i]], &b = m.v[m.idx[i + 1]], &c = m.v[m.idx[i + 2]];
        check(glm::dot(glm::cross(b.p - a.p, c.p - a.p), a.n) > 1.e-7f && a.mat == b.mat && a.mat == c.mat,
              "Face dégénérée, inversée ou à matériaux multiples");
    }
    check(glass && lo.x >= -.99f && hi.x <= .99f && lo.z >= -2.24f && hi.z <= 2.24f && hi.z - lo.z > 4.39f &&
              abs(lo.y + .79f) < .001f && hi.y <= (variant == 2 ? .79f : 1.15f) &&
              (variant == 2 || hi.y >= 1.13f),
          "Gabarit incompatible avec les trajets IKS3");
    for (int end : {0, 1})
        for (int side : {0, 1})
            check(wheels[end][side] && bulbs[end][side], "Roue ou optique absente");
}

int main() {
    for (int variant : {0, 1, 2})
        for (bool detailed : {false, true})
            inspect(variant, detailed);
}
