#include "perth.hpp"
#include "paris_promeneurs.hpp"
using namespace ik;
static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
int main() {
    namespace r = ik::promenade;
    const auto &map = perthMap(true);
    auto &m = map.metro;
    std::vector<F> lamps, trees;
    auto near = [](F p) {
        return abs(glm::dot(p - r::origin, r::axis)) < 391 &&
               abs(glm::dot(p - r::origin, r::side) + 15.4f) < 8;
    };
    for (auto v : m.lampPositions)
        if (near(v))
            lamps.push_back(v);
    for (unsigned i = 0; i < m.blocks.size(); ++i)
        if (m.blocks[i].layer == 3 && m.blocks[i].distance2(r::origin) < 440.f * 440.f)
            for (auto &t : m.treeInstances(i))
                if (near(t.pos))
                    trees.push_back(t.pos);
    check(!trees.empty() && !lamps.empty(), "Mobilier urbain absent");
    int n = 0, total = 0;
    for (const auto &c : r::courses) {
        float perimeter = 2 * (c.end - c.start + float(pi) * r::radius);
        check(glm::length(r::locate(c, 0).point - r::locate(c, perimeter).point) < .002f,
              "Boucle non fermée");
        float maxDiff = 0, minLamp = 100, minTree = 100, minKerb = 100, worst = 0;
        int contacts = 0;
        total += c.people;
        for (double d = 0; d < perimeter; d += .05) {
            F p = r::locate(c, float(d)).point;
            float s = glm::dot(p - r::origin, r::axis);
            minKerb = min(minKerb, -11.91f + .00089f * s - glm::dot(p - r::origin, r::side));
            auto sep = [&](F q) { return glm::length((p - q) * F(1, 0, 1)); };
            for (auto q : lamps)
                minLamp = min(minLamp, sep(q));
            for (auto q : trees)
                minTree = min(minTree, sep(q));
            auto h = map.below(V(p) + 3. * up, 3.8);
            check(h.supports() && h.kind != Site::Roof, "Chaussée absente");
            if (map.intersects(V(p) + .23 * up, V(p) + 2.36 * up, {.74, .17, .74}))
                ++contacts;
            float diff = abs(float(h.point.y) - p.y);
            if (diff > maxDiff)
                worst = float(d);
            maxDiff = max(maxDiff, diff);
            ++n;
        }
        std::cout << c.start << " à " << c.end << " m, écart sol " << maxDiff << " à d=" << worst
                  << ", lampes " << minLamp << ", arbres " << minTree << ", bordure " << minKerb
                  << ", contacts " << contacts << std::endl;
        check(maxDiff < .021 && minLamp > 1.3 && minTree > 1.4 && minKerb > 2.5 && !contacts,
              "Trajet mal dégagé");
        for (int q = 0; q < 3; q++) {
            Mesh people;
            r::append(people, r::locate(c, 0).point, 12.42, q, q);
            check(!people.idx.empty(), "Passants absents");
            for (auto i : people.idx)
                check(i < people.v.size(), "Indice de dessin invalide");
            for (auto v : people.v) {
                check(std::isfinite(glm::length(v.p)) && abs(glm::length(v.n) - 1.f) < .001f,
                      "Posture invalide");
                check(glm::dot(v.p - r::origin, r::side) < -12.65f, "Passant sur la piste cyclable");
            }
        }
    }
    std::cout << n << " échantillons, " << total << " promeneurs" << std::endl;
}
