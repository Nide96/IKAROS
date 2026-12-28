// CPU only. Keep the geometry checks active in release builds.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "perth.hpp"
#include "terrace_render.hpp"
#include <cassert>
#include <iostream>
#include <set>

using namespace ik;
namespace lescot = cafe::lescot;

namespace {
bool finite3(F p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
void geometry(const Mesh &m) {
    assert(!m.v.empty() && m.idx.size() % 3 == 0);
    using Triangle = std::array<std::array<float, 3>, 3>;
    std::set<Triangle> triangles;
    for (const auto &v : m.v) {
        assert(finite3(v.p) && finite3(v.n) && finite3(v.c));
        assert(std::abs(glm::length(v.n) - 1.f) < .001f);
    }
    for (size_t j = 0; j < m.idx.size(); j += 3) {
        Triangle triangle;
        F p[3];
        for (int k = 0; k < 3; ++k) {
            assert(m.idx[j + k] < m.v.size());
            p[k] = m.v[m.idx[j + k]].p;
            triangle[k] = {p[k].x, p[k].y, p[k].z};
        }
        // Mesh::tubeBetween repeats the two cap roots at 2 pi. The existing
        // bases and settings use that helper. Allow only its closing fan
        // triangles with coincident cap endpoints, no other collapsed face.
        if (glm::length(glm::cross(p[1] - p[0], p[2] - p[0])) <= 1.e-10f) {
            unsigned lo = std::min(m.idx[j + 1], m.idx[j + 2]), hi = std::max(m.idx[j + 1], m.idx[j + 2]);
            assert(hi == lo + 4 && hi > m.idx[j] && (hi - m.idx[j]) % 4 == 0);
            assert(glm::distance(p[0], m.v[hi].p) < 1.e-6f);
            assert(m.v[hi].n == m.v[lo].n && m.v[hi].n == m.v[m.idx[j]].n);
        }
        std::sort(triangle.begin(), triangle.end());
        assert(triangles.insert(triangle).second);
    }
}
// Exercise the district rendering path with and without moving traffic.
// A direct call to furniture alone cannot detect omission by the visitor.
void district(F eye, unsigned table) {
    auto same = [](const Vertex &a, const Vertex &b) {
        return a.p == b.p && a.n == b.n && a.c == b.c && a.mat == b.mat;
    };
    const auto &target = lescot::bank<2>(table).v;
    for (bool quiet : {true, false}) {
        Mesh scene;
        const unsigned guests = cafe::append(scene, true, eye, 9.5, 0, 2, {}, 1, false, quiet);
        assert(guests >= 38);
        auto first = std::search(scene.v.begin(), scene.v.end(), target.begin(), target.end(), same);
        assert(first != scene.v.end());
        auto more = std::search(first + target.size(), scene.v.end(), target.begin(), target.end(), same);
        assert(more == scene.v.end());
    }
}
} // namespace
int main() {
    const auto &map = perthMap(true);
    unsigned tables = 0, guests = 0, parasols = 0, feet = 0;
    size_t triangles[3]{}, vertices[3]{}, bytes = 0;
    double gap = 0.;
    for (unsigned i = 0; i < std::size(cafe::rambuteauTables); ++i) {
        const auto &t = cafe::rambuteauTables[i];
        assert(lescot::index(t) == (i < 19 ? int(i) : -1));
        if (i >= 19)
            continue;
        auto moved = t;
        moved.center.x += 1.f;
        assert(lescot::index(moved) == -1);
        parasols += t.parasol;
        auto at = [&](V p) { return V(t.center) + glm::dmat3(t.basis()) * p; };
        auto hit = [&](V p) { return cafe::contact(t, at(p), V(.025)).cause != nullptr; };
        assert(hit({.42, .755, 0}) && hit({.17, .43, .81}) && hit({.11, .8, -.94}) && hit({.18, .2, .62}));
        assert(hit({0, 1.75, 0}) == t.parasol && hit({.6, 2.41, 0}) == t.parasol);
        assert(!hit({1.47, 1.45, .05}) && !hit({0, 2.91, 0}));
        cafe::legs(t, [&](F a, F, float) {
            const V foot = at(a);
            auto floor = map.below(foot + .36 * up, .72);
            assert(floor.supports());
            gap = std::max(gap, std::abs(floor.point.y - foot.y - .034));
            ++feet;
        });
        cafe::visit(
            true, t.center, .018f, 9.5,
            [&](const cafe::Table &measured, unsigned vacant) {
                assert(!vacant && t.seed == measured.seed);
                ++tables;
            },
            [&](const paris_walk::Place &p, double, unsigned, bool covered) {
                auto floor = map.below(V(p.point) + .36 * up, .72);
                assert(floor.supports() && p.manner.seated && covered);
                gap = std::max(gap, std::abs(floor.point.y - p.point.y - p.manner.floorOffset));
                ++guests;
            },
            0, 1, false, true);
        for (unsigned lod = 0; lod < 3; lod++) {
            Mesh m;
            cafe::furniture(m, t, true, lod > 0, lod > 1);
            geometry(m);
            const auto &cache = lod == 0   ? lescot::bank<0>(i)
                                : lod == 1 ? lescot::bank<1>(i)
                                           : lescot::bank<2>(i);
            bytes += cache.v.capacity() * sizeof(Vertex) + cache.idx.capacity() * sizeof(unsigned);
            assert(m.v.size() == cache.v.size() && m.idx == cache.idx);
            vertices[lod] += m.v.size();
            triangles[lod] += m.idx.size() / 3;
            const size_t v = m.v.size(), n = m.idx.size();
            cafe::furniture(m, t, true, lod > 0, lod > 1);
            assert(m.v.size() == 2 * v && m.idx.size() == 2 * n);
            for (size_t j = 0; j < n; ++j)
                assert(m.idx[n + j] == v + m.idx[j]);
        }
    }
    assert(tables == 19 && guests == 38 && parasols == 7 && feet == 152 && gap < .055);
    district({4340.7, 9.52, -564.8}, 12);
    district({4270.3, 9.97, -589.4}, 2);
    // Compare the same set of tables at each imposed level with the previous model.
    constexpr size_t oldFaces[]{3906, 21032, 24428}, oldPoints[]{5376, 28304, 30200};
    for (int lod = 0; lod < 3; ++lod) {
        assert(triangles[lod] < oldFaces[lod] && vertices[lod] < oldPoints[lod]);
        std::cout << triangles[lod] << " triangles, " << vertices[lod] << " sommets.\n";
    }
    std::cout << tables << " tables, " << guests << " clients, " << parasols << " parasols, " << feet
              << " pieds. Décalage maximal au sol " << 1000 * gap << " mm. Cache de " << bytes
              << " octets.\n";
}
