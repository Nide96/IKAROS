#ifdef NDEBUG
#undef NDEBUG
#endif
#include "quais_rambuteau.hpp"
#include "mesh.hpp"
#include "quais_rambuteau_stores_render.hpp"
#include <cassert>
#include <iostream>
#include <set>

using namespace ik;
namespace rue = rambuteau;
using Triangle = std::array<std::array<float, 3>, 3>;
int main() {
    unsigned displays = 0, contacts = 0, lamps = 0;
    std::array<size_t, 2> counts{}, points{};
    size_t pieces = 0;
    for (const auto &s : rue::stores) {
        const auto inverse = glm::transpose(s.frame());
        for (auto c : s.title)
            assert(furniture::type::alphabet.find(c) != std::u32string_view::npos);
        for (int detail : {0, 1}) {
            auto m = rue::canvas(s, detail);
            std::set<Triangle> triangles;
            assert(m.idx.size() % 3 == 0);
            counts[detail] += m.idx.size() / 3;
            points[detail] += m.v.size();
            bool window = false, lit = false;
            for (const auto &v : m.v) {
                F local = inverse * (v.p - s.foot);
                assert(std::abs(glm::length(v.n) - 1.f) < .001f);
                assert(std::abs(local.x) < s.halfWidth + .032f);
                assert(local.y >= -.36f && local.y < 3.63f);
                assert(local.z >= -.12f && local.z < s.reach + .042f);
                assert(glm::all(glm::greaterThanEqual(v.c, F(0))) &&
                       glm::all(glm::lessThanEqual(v.c, F(1.1f))));
                if (local.y < 2.63f) {
                    assert(s.display && local.z < .187f);
                    lit |= v.mat == 8;
                    window |= v.mat == 1 && local.z < .05f;
                }
            }
            assert(window == bool(s.display));
            assert(lit == bool(s.display && detail));
            lamps += lit;
            for (size_t j = 0; j < m.idx.size(); j += 3) {
                Triangle t;
                F a[3];
                for (int l = 0; l < 3; ++l) {
                    a[l] = m.v.at(m.idx[j + l]).p;
                    t[l] = {a[l].x, a[l].y, a[l].z};
                }
                std::sort(t.begin(), t.end());
                assert(triangles.insert(t).second);
                assert(glm::length(glm::cross(a[1] - a[0], a[2] - a[0])) > 1.e-9f);
            }
            ++pieces;
        }
        const V r(.07, .06, .07);
        for (float k : {-.8f, 0.f, .8f}) {
            float x = k * s.halfWidth;
            assert(rue::storeContact(s.at(x, .5f * (s.hinge + s.lip), .5f * (.07f + s.reach)), r).cause);
            assert(!rue::storeContact(s.at(x, 2.13f, s.reach), r).cause);
            ++contacts;
            if (s.display)
                for (float h : {.2f, 1.3f, 2.32f}) {
                    assert(rue::storeContact(s.at(x, h, .185f), r).cause);
                    assert(!rue::storeContact(s.at(x, h, .4f), r).cause);
                    ++displays;
                }
        }
    }
    assert(pieces == 62 && contacts == 93 && displays == 99 && lamps == 11);
    assert(counts[0] < 6640 && counts[1] < 13799 && points[0] < 11792 && points[1] < 20887);
    for (int d : {0, 1})
        std::cout << d << " : " << counts[d] << " triangles, " << points[d] << " vertices\n";
    for (F eye : {F(4222.4, 10.5, -603.9), F(4161.5, 10.63, -625.92), F(4340.7, 9.52, -564.8),
                  F(4270.3, 9.97, -589.4), F(4560., 10.15, -487.)}) {
        Mesh m;
        rue::drawStores(m, eye);
        size_t expected = 0;
        for (const auto &s : rue::stores) {
            float d = glm::distance(s.foot, eye);
            if (d <= 130.f)
                expected += rue::canvas(s, d < 48.f).idx.size();
        }
        assert(m.idx.size() == expected);
        std::cout << eye.x << " : " << m.idx.size() / 3 << " triangles\n";
    }
    std::cout << contacts << " awning contacts, " << displays << " display contacts.\n";
}
