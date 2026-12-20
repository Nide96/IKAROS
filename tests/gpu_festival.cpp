#include "city_routes.hpp"
#include "paris_illuminations.hpp"
#include "paris_sapins.hpp"

using namespace ik;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void checkRoutes(const Perth &map) {
    auto &lamps = map.metro.lampPositions;
    int count = 0, rivoli = 0, avenue = 0;
    double lowest = 100.;
    festival::spans(F(2000, 0, 0), 6000.f, lamps, [&](const festival::Span &s, float) {
        ++count;
        bool cornice = s.crossing && !s.riser;
        rivoli += cornice;
        avenue += s.crossing && !cornice;
        for (F top : {s.a, s.b}) {
            if (top == s.b && cornice) {
                check(map.intersects(V(top), V(top), V(.23)), "Ancrage hors de la corniche de Rivoli");
                continue;
            }
            F support = top + U * ((cornice ? 1.24f : .36f) - s.riser);
            check(std::any_of(lamps.begin(), lamps.end(),
                              [&](F l) { return glm::length(l - support) < .001f; }),
                  "Guirlande sans lampadaire");
        }
        // Exclude the anchor bolts, sample both the cable and its hanging
        // ornaments against the same chart as the flight model.
        for (int i = 1; i < 100; ++i) {
            V p(s.at(i * .01f));
            if (glm::length(p - V(s.a)) < .8 || glm::length(p - V(s.b)) < .8)
                continue;
            int k = std::abs(i - 50);
            double clearance = k < 5                                ? (s.crossing ? 1.52 : 1.)
                               : s.crossing && std::abs(k - 26) < 5 ? .93
                                                                    : .32;
            auto floor = map.below(p + .33 * up, 22.);
            double gap = p.y - floor.point.y - clearance;
            lowest = min(lowest, gap);
            check(gap > 2., "Décoration au niveau des passants");
            check(!map.intersects(p, p - up * clearance, V(.18)), "Guirlande traversant la ville");
        }
    });
    check(count >= 100 && rivoli >= 16 && avenue >= 3, "Disparition d'un quartier décoré");
    std::cout << count << " guirlandes, dont " << rivoli << " traversées de Rivoli et " << avenue
              << " des Champs-Élysées, garde au sol minimale sondée " << lowest << " m\n";
}

// The scripted FPV route skims the hanging lights on the low section.
// Sample the full hanging geometry in both ribbon orientations.
static void checkFlight(const std::vector<F> &lamps) {
    Flight f;
    Mesh route;
    festival::spans(F(2911, 16, -842), 470.f, lamps, [&](const festival::Span &s, float) {
        if (s.crossing)
            festival::decorate(route, s, 1.f, 0., 1);
    });
    for (int i = 0; i <= 30 * 50; ++i) {
        cityRoute(f, CityRoute::Rivoli, i / 50.);
        F eye(f.a.p);
        for (auto &v : route.v)
            check(glm::length(v.p - eye) > .76f, "La caméra de Rivoli traverse le décor");
    }
}

static void checkMesh(const std::vector<F> &lamps) {
    F eye(2830, 16, -874);
    Mesh m, replay, later, off, low;
    festival::append(m, eye, 0., 1, lamps);
    festival::append(low, eye, 0., 0, lamps);
    festival::append(off, F(0, 2000, 0), 0., 2, lamps);
    festival::append(off, eye, 0., 2, {});
    check(off.v.empty() && off.idx.empty(), "Guirlande sans ancrages visibles");
    auto reversed = lamps;
    std::reverse(reversed.begin(), reversed.end());
    festival::append(replay, eye, 0., 1, reversed);
    festival::append(later, eye, 1., 1, lamps);
    check(m.v.size() > low.v.size() && m.v.size() == later.v.size() && m.v.size() == replay.v.size() &&
              m.idx == replay.idx && m.idx == later.idx,
          "Géométrie instable ou qualité ignorée");
    unsigned glow = 0, animated = 0;
    for (unsigned i = 0; i < m.v.size(); ++i) {
        auto &v = m.v[i];
        check(std::isfinite(glm::length(v.p)) && abs(glm::length(v.n) - 1.f) < .001f, "Sommet invalide");
        check(v.p == replay.v[i].p && v.c == replay.v[i].c && v.p == later.v[i].p,
              "Relecture non déterministe");
        check(v.mat == 0 || v.mat == 8, "Matériau incorrect");
        glow += v.mat == 8;
        animated += v.c != later.v[i].c;
    }
    check(glow > 500 && animated > 100, "Décor non lumineux ou figé");
    for (auto &row : festival::rows) {
        Mesh medium;
        festival::append(medium, row.first, 12., 1, lamps);
        check(!medium.v.empty() && medium.v.size() < 7000, "Budget moyen du décor");
        for (unsigned i : medium.idx)
            check(i < medium.v.size(), "Indice de décor invalide");
    }
}

static void checkInstallations(const Perth &map) {
    // The branch tips determine the outline on approach. Every distant
    // crown vertex must survive both detail transitions, including its tint.
    Mesh coarse;
    for (int lod = 0; lod <= 2; ++lod) {
        Mesh crown;
        festival::sapin_detail::crown(crown, lod);
        for (auto &v : coarse.v)
            check(std::any_of(crown.v.begin(), crown.v.end(),
                              [&](auto &w) { return v.p == w.p && v.c == w.c; }),
                  "Discontinuité des branches au changement de détail");
        for (auto i : crown.idx) {
            const auto &v = crown.v.at(i);
            check(glm::length(F2(v.p.x, v.p.z)) <= .235f && v.p.y > .083f && v.p.y < .94f &&
                      abs(glm::length(v.n) - 1.f) < .001f,
                  "Branche hors gabarit ou normale invalide");
        }
        auto model = festival::sapin_detail::model(lod);
        check(model.idx.size() <= 3 * (lod == 2 ? 3100 : lod == 1 ? 1450 : 500), "Budget des sapins");
        coarse = std::move(crown);
    }
    for (auto tree : festival::sapins) {
        V p(tree.base);
        auto h = map.below({p.x, 300., p.z}, 300.);
        double r = .235 * tree.height + .30;
        check(h.kind == Site::Terrain && abs(h.point.y - p.y) < .002, "Sapin hors du sol");
        check(!map.intersects(p + .56 * up, p + (tree.height + .25) * up, V(r, .22, r)),
              "Sapin dans le volume d’un bâtiment");
        Mesh a, b;
        festival::appendFirs(a, tree.base, 0., 1);
        festival::appendFirs(b, tree.base, 1., 1);
        check(!a.v.empty() && a.v.size() < 5000 && a.idx == b.idx && a.v.size() == b.v.size(),
              "Sapin instable ou budget dépassé");
        unsigned glow = 0;
        for (size_t i = 0; i < a.v.size(); ++i) {
            check(a.v[i].p == b.v[i].p && std::isfinite(glm::length(a.v[i].n)), "Sapin mobile ou invalide");
            glow += a.v[i].c != b.v[i].c;
        }
        check(glow > 20, "Sapin éteint");
    }
    for (unsigned id = 0; id < 4; ++id) {
        auto &m = festival::fixture(id);
        check(!m.idx.empty() && m.idx.size() % 3 == 0, "Décoration instanciée vide");
        for (auto i : m.idx) {
            const auto &v = m.v.at(i);
            check((v.mat == 9 || v.mat == 10) && v.n.x >= 0 && v.n.x <= 1 && std::isfinite(glm::length(v.p)),
                  "Ancrage GPU incorrect");
        }
    }
    const auto &lights = map.metro.lampPositions;
    auto reverse = lights;
    std::reverse(reverse.begin(), reverse.end());
    const auto path = resource("assets/paris/hiver.ikx");
    festival::Districts spans(path, lights), swapped(path, reverse);
    // Each 128 m tile owns only the midpoints inside its half-open bounds.
    // Probe all tiles through the production culling path. A vertical view
    // removes the directional filter without bypassing the spatial index.
    unsigned singles = 0, cables = 0, peak = 0;
    for (int x = -2048; x < 6144; x += 128)
        for (int z = -4096; z < 4096; z += 128) {
            unsigned count = 0;
            spans.visit(F(x + 64, 56, z + 64), -U, 1, [&](unsigned id, glm::vec4 a, glm::vec4 d) {
                ++count;
                F p = F(a) + .5f * F(d);
                if (p.x >= x && p.x < x + 128 && p.z >= z && p.z < z + 128) {
                    if (id < 2)
                        ++cables;
                    else
                        ++singles;
                }
            });
            peak = std::max(count, peak);
        }
    check(cables >= 3500 && singles >= 10000 && peak < 600, "Couverture ou budget des illuminations");
    for (F p :
         {F(5808, 18, 456), F(3920, 104, -3240), F(3150, 14, -1400), F(478, 37, -1850), F(4502, 13, 67)}) {
        auto snapshot = [&](const festival::Districts &net) {
            std::vector<glm::vec4> out;
            net.visit(p, -U, 1, [&](unsigned, glm::vec4 a, glm::vec4 d) {
                out.push_back(a);
                out.push_back(d);
            });
            return out;
        };
        auto v = snapshot(spans);
        check(v.size() > 10 && v == snapshot(swapped), "Quartier absent ou sensible à l’ordre des mâts");
    }
    reverse.pop_back();
    bool rejected = false;
    try {
        festival::Districts mismatch(path, reverse);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    check(rejected, "Décor décalé sur un autre inventaire accepté");
    std::cout << cables << " guirlandes de quartier, " << singles << " étoiles, "
              << std::size(festival::sapins) << " sapins, pic sondé de " << peak << " instances\n";
}

int main() {
    const auto &map = perthMap(true);
    checkRoutes(map);
    checkInstallations(map);
    checkMesh(map.metro.lampPositions);
    checkFlight(map.metro.lampPositions);
}
