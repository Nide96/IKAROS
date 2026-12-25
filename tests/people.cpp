// CPU checks. No graphics context or timer.
#include "terrace_render.hpp"
#include "voyageurs.hpp"
#include <iostream>
using namespace ik;
using namespace ik::paris_walk;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void valid(const Mesh &mesh) {
    check(!mesh.idx.empty() && mesh.idx.size() % 3 == 0, "Empty pedestrian");
    for (auto v : mesh.v) {
        check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.c)), "Invalid geometry");
        check(std::abs(glm::length(v.n) - 1.f) < .001f, "Invalid normal");
    }
    for (unsigned index : mesh.idx)
        check(index < mesh.v.size(), "Invalid vertex index");
}

static bool same(const Mesh &a, const Mesh &b) {
    return a.idx == b.idx && a.v.size() == b.v.size() &&
           std::equal(a.v.begin(), a.v.end(), b.v.begin(), [](auto l, auto r) {
               return l.p == r.p && l.n == r.n && l.c == r.c && l.mat == r.mat;
           });
}

static void idle() {
    // At a stop, moving the upper body must not unplant the feet on a hill.
    for (unsigned seed = 0; seed < 64; ++seed) {
        F slope(.072f, 0, -.083f);
        float phase = phaseFor(11., seed);
        F last{}, ankles[2];
        float travel = 0;
        for (int i = 0; i < 360; ++i) {
            auto pose = manner(seed, i / 60., 0.);
            F hip = hipAt(phase, pose), head = headAt(hip, pose);
            for (int j : {0, 1}) {
                auto p = limbs(j, hip, phase, strideFor(seed), slope, false, pose);
                if (i == 0)
                    ankles[j] = p.ankle;
                check(ankles[j] == p.ankle, "Foot drift at rest");
            }
            if (i) {
                float d = glm::distance(head, last);
                check(d < .006f, "Abrupt weight transfer");
                travel += d;
            }
            last = head;
        }
        check(travel > .06f, "Frozen upper body");
    }
}

static void stride() {
    float worst = 0;
    for (unsigned seed = 0; seed < 32; ++seed) {
        float length = strideFor(seed);
        F slope(.082f, 0, -.066f);
        for (int j : {0, 1}) {
            F start{};
            for (int i = 0; i < 100; ++i) {
                float phase = i / 100.f;
                Manner pose = manner(seed, phase, 1.);
                auto limb =
                    limbs(j, hipAt(phase - .5f * j, pose), phase - .5f * j, length, slope, false, pose);
                if (i <= 57) {
                    F planted = limb.ankle + (Z + slope.z * U) * (phase * length);
                    if (i == 0)
                        start = planted;
                    worst = std::max(worst, glm::distance(start, planted));
                }
                Mesh m;
                Dress foot{m, F(0), X, U, Z, 1.f};
                foot.leg(Outfit(seed, 0, false), limb, pose, phase, slope);
                float low = 1.f;
                for (auto v : m.v)
                    low = std::min(low, v.p.y - glm::dot(slope, v.p));
                check(low > .001f && (i > 57 || low < .005f), "Sole above or below grade");
            }
        }
    }
    check(worst < .00001f, "Planted foot slid during a step");
}

static void variety() {
    size_t maxVertices = 0, maxTriangles = 0;
    unsigned styles = 0;
    F point{4757.612f, 8.29f, -2930.811f};
    for (unsigned seed = 0; seed < 256; ++seed) {
        float angle = 6.28f * float(unit(seed));
        F direction(cosf(angle), 0.f, sinf(angle));
        for (int weather : {0, 1, 2}) {
            Place place{point, direction, F(.032f, 0, -.065f), 1.23, manner(seed, 15. + seed, seed % 2)};
            Aircraft drone{point + 1.8f * U + .42f * X, direction * 11.f, bool(seed % 3)};
            Mesh first, replay;
            for (Mesh *mesh : {&first, &replay})
                drawWalker(*mesh, point, place, 20, seed * .28, seed, weather, 1, false, drone);
            valid(first);
            check(same(first, replay), "Non-reproducible crowd");
            maxVertices = std::max(maxVertices, first.v.size());
            maxTriangles = std::max(maxTriangles, first.idx.size() / 3);
            styles |= 1u << Outfit(seed, weather, false).style;
        }
    }
    check(styles == 15u, "Missing outfits");
    check(maxVertices < 1600 && maxTriangles < 2600, "Excessive detail on one pedestrian");
    std::cout << "Near pedestrian maximum " << maxVertices << " vertices, " << maxTriangles << " triangles\n";
}

static void silhouettes() {
    // At a change of detail the stance, size, outerwear and bent knees
    // must stay in the same place. Probe the actual drawn vertices.
    size_t totals[3]{};
    for (unsigned seed = 0; seed < 256; ++seed) {
        float phase = phaseFor(seed * .28, seed);
        auto pose = manner(seed, 15. + seed, (seed % 3) * .5, seed % 4 == 2 ? 1 : 0);
        F slope{.032f, 0, -.065f};
        F hip = hipAt(phase, pose);
        auto suit = Outfit(seed, 0, false);
        float height = 0;
        for (int detail : {2, 1, 0}) {
            Mesh mesh;
            Figure body{mesh, {}, X, Z, slope, 1.f, detail};
            body.draw(seed, phase, strideFor(seed), 0, false, pose);
            valid(mesh);
            totals[detail] += mesh.idx.size() / 3;
            float peak = 0, sole = 1;
            bool coat = false, hair = false, planted = false;
            for (auto v : mesh.v) {
                peak = std::max(peak, v.p.y);
                float clearance = v.p.y - glm::dot(slope, v.p);
                sole = std::min(sole, clearance);
                planted |= std::abs(clearance - .003f) < .0001f;
                coat |= v.c == suit.coat;
                hair |= v.c == (suit.cap ? suit.accent : suit.hair);
            }
            if (detail == 2)
                height = peak;
            // A swinging toe may roll a fraction below the planted heel.
            check(std::abs(peak - height) < .04f && planted && sole > .001f, "Changing silhouette");
            check(coat && hair, "Changing clothes or hair");
            for (int j : {0, 1}) {
                auto l = limbs(j, hip, phase, strideFor(seed), slope, false, pose);
                for (auto joint : {l.knee, l.elbow}) {
                    float nearest = 1;
                    for (auto v : mesh.v)
                        nearest = std::min(nearest, glm::distance(v.p, joint));
                    check(nearest < .085f, "Bent joint absent at a detail level");
                }
            }
        }
    }
    check(totals[0] < 140 * 256 && totals[1] < 265 * 256, "Distant pedestrians too dense");
    std::cout << "Mean far and mid triangles " << totals[0] / 256 << " " << totals[1] / 256 << "\n";
}

static void cafePair(bool paris) {
    const auto &t = (paris ? cafe::rivoli : cafe::quay)[1];
    unsigned sipping = 0, talking = 0;
    for (int i = 0; i < 120; ++i) {
        Mesh actors;
        cafe::visit(
            paris, t.center, 1.f, i * .12, [&](auto &table) { cafe::furniture(actors, table, paris, true); },
            [&](auto &p, double walk, unsigned seed, bool covered) {
                auto pose = p.manner;
                check(pose.seated && !pose.moving && pose.seconds == i * .12, "Unshared clock at café");
                sipping += pose.sip > .9f;
                talking += pose.gesture > .6f;
                drawWalker(actors, t.center, p, 10, walk, seed, 0, 1, covered);
            });
        valid(actors);
    }
    check(sipping && talking, "No drinks or conversation");
}

// Count only the generated pedestrian meshes and café furniture. This is
// independent of any renderer or graphics driver and excludes their buffers.
static void streetScenes() {
    struct Sample {
        size_t views = 0, triangles = 0, bytes = 0;
        void add(const Mesh &m) {
            valid(m);
            ++views;
            triangles += m.idx.size() / 3;
            bytes += m.v.size() * sizeof(Vertex) + m.idx.size() * sizeof(unsigned);
        }
        void report(const char *label) const {
            check(views > 0, "Empty scene sample");
            std::cout << label << " " << views << " views, mean " << triangles / views << " triangles and "
                      << bytes / views << " bytes\n";
        }
    } platforms, terraces;
    constexpr int quality = 1;
    constexpr float range = 142.f;
    Mesh m;
    for (const auto &g : voyageurs::groups())
        for (double t : {0., 3.2, 17.4, 28.5})
            for (float height : {5.f, 34.f, 66.f}) {
                F eye = F(g.waiting) + height * U;
                m.v.clear();
                m.idx.clear();
                voyageurs::visit(true, eye, t, range,
                                 [&](const Place &p, double walk, unsigned seed, bool covered) {
                                     drawWalker(m, eye, p, range, walk, seed, 0, quality, covered);
                                 });
                platforms.add(m);
            }
    for (const auto *t : {&cafe::rivoli[1], &cafe::quay[1], &cafe::stravinsky[1], &cafe::tertre[7]})
        for (float height : {4.f, 15.f, 31.f, 56.f}) {
            F eye = t->center + height * U + 4.f * t->basis()[0];
            m.v.clear();
            m.idx.clear();
            cafe::append(m, t != &cafe::quay[1], eye, 17.4, 0, quality, {});
            terraces.add(m);
        }
    platforms.report("Platforms");
    terraces.report("Cafés");
}

int main() {
    idle();
    stride();
    variety();
    silhouettes();
    cafePair(true);
    cafePair(false);
    streetScenes();
}
