#include "blackbox.hpp"
#include "paris_population.hpp"
#include "paris_life.hpp"
using namespace ik;

static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}
static void valid(const Mesh &m) {
    check(!m.idx.empty() && m.idx.size() % 3 == 0, "Objet sans faces");
    for (auto i : m.idx) {
        check(i < m.v.size(), "Indice de dessin invalide");
        auto &v = m.v[i];
        check(std::isfinite(glm::length(v.p)) && std::abs(glm::length(v.n) - 1.f) < .02f, "Sommet invalide");
    }
}
// Keep the sampled foot heights and clearances in sync with the collision
// mesh when a landmark, a pavement or a gallery changes.
static void checkWalks(const Perth &map) {
    using namespace paris_walk;
    int total = 0, samples = 0;
    double worst = 0;
    const V deck(2337.66472, 234.59, 1656.34599);
    for (const auto &course : courses) {
        total += course.people;
        const float perimeter = 2.f * (course.length + float(pi) * course.radius);
        const Place start = locate(course, 0), end = locate(course, perimeter);
        check(glm::length(start.point - end.point) < .002f && glm::dot(start.forward, end.forward) > .999f,
              "Boucle piétonne ouverte");
        for (double s = 0; s < perimeter; s += .12) {
            V point(locate(course, float(s)).point);
            if (point.y > 220.) {
                // Keep the entire takeoff disc clear even at the turns.
                check(glm::length(point - deck) > 6.03, "Circuit sur le disque de départ");
            }
            // Start the vertical probe below the vaulted ceiling at Rivoli.
            Surface ground = map.below(point + 3. * up, 3.8);
            check(ground.supports() && ground.kind != Site::Roof, "Trottoir absent");
            double height = abs(point.y - ground.point.y);
            check(height <= .022, "Pieds au-dessus du sol ou enterrés");
            check(!map.intersects(point + .235 * up, point + 2.36 * up, {.565, .175, .565}),
                  "Obstacle sur le circuit piéton");
            worst = max(worst, height);
            ++samples;
        }
    }
    // Sample the actual trip planner too. Passing and turning in the
    // short gallery must not put a visitor on the launch mark.
    for (int i = 0; i < 180; ++i) {
        int present = 0;
        visit(F(deck), .41 * i, 26.f, false, [&](const Place &p, double, unsigned, bool) {
            ++present;
            auto at = V(p.point);
            check(glm::length(at - deck) > 6.03, "Visiteur sur le disque de départ");
            check(!map.intersects(at + .235 * up, at + 2.36 * up, {.565, .175, .565}),
                  "Visiteur sous un obstacle à Montparnasse");
        });
        check(present == paris_population::montparnasse, "Visiteurs manquants à Montparnasse");
    }
    check(total == paris_population::streets,
          "Nombre de piétons, dont 17 sur la terrasse de Montparnasse");
    std::cout << total << " piétons, " << samples << " positions, écart maximal au sol " << worst << " m\n";
}
static void checkVaultDepth() {
    ParisActivity scene;
    for (int level : {0, 1, 2})
        for (bool merge : {true, false}) {
            scene.resetMeshes();
            scene.people.box(F(0), F(1), ink);
            scene.crossings.box(F(0), F(1), ink);
            scene.local.box(F(0), F(1), ink);
            const F eye = F(ienaPier + 15.58 * acrossIena + 3. * up);
            scene.environment({eye, F(upstream), 1., F2(0), level, false});
            scene.finish(merge);
            std::vector<unsigned> indices(scene.indexCount());
            std::vector<Vertex> vertices(scene.vertexCount());
            scene.writeIndices(indices.data());
            scene.writeVertices(vertices.data());
            const auto [first, end] = scene.iena;
            Mesh expected;
            quais_iena::append(expected, eye, level);
            check(first >= 72 && end < indices.size() && end - first == expected.idx.size() && end > first,
                  "Plage de la voûte incorrecte");
            for (unsigned i = first; i < end; i++) {
                const auto &v = vertices.at(indices.at(i));
                const auto &original = expected.v.at(expected.idx.at(i-first));
                check(v.p == original.p && v.mat == original.mat && v.p.y > .0f &&
                          (v.mat == 0.f || v.mat == 8.f || v.mat == 15.f),
                      "Sommet de voûte non opaque ou sous le fleuve");
            }
            scene.resetMeshes();
            check(scene.iena.first == 0 && scene.iena.end == 0, "Plage conservée après un changement de vue");
        }
}
static void checkQuayIronwork() {
    using namespace quais_margelles;
    for (const auto &f : fittings) {
        const auto &r = reaches.at(f.bank);
        Mesh mesh;
        ironwork(mesh, f);
        valid(mesh);
        const V aircraft(.197, .079, .197);
        for (float u : {f.ladder, f.left, f.right}) {
            check(u > .6f && u < r.length() - .6f, "Fixation hors de la margelle");
            check(!contact(r.at(u, -.52f, r.height(u) - .19f), aircraft).cause &&
                      !contact(r.at(u, 0, r.height(u) + .2f), aircraft).cause,
                  "Obstacle invisible devant le quai ou sur le chemin");
            for (const auto &s : quais_ports::sites) {
                if (s.kiosk() || s.bank != f.bank)
                    continue;
                auto gap = [&](F point) { return abs(glm::dot(r.axis(), s.at(point) - r.p) - u); };
                check(gap({s.bridge, 0, s.edge(s.bridge)}) > 1.5f && gap(s.bollard(1)) > 1.f &&
                          gap(s.bollard(-1)) > 1.f, "Fixation dans une passerelle ou une amarre");
            }
        }
        ladder(f, [&](F a, F b, float radius, Iron part) {
            if (part != Iron::Rail && part != Iron::Rung)
                return;
            F c = (a + b) * .5f;
            auto hit = contact(r.at(c.x, c.z - radius - .18f, c.y), aircraft);
            check(hit.cause && glm::dot(hit.normal, -V(r.inward())) > .99, "Contact d’échelle mal orienté");
        });
        for (float u : {f.left, f.right}) {
            F c = ringCentre(r, u);
            check(!contact(r.at(c.x, c.z, c.y), V(.015)).cause, "Anneau d’amarrage obturé");
            for (int i = 0; i < 16; ++i) {
                float a = float(i * pi / 8.);
                F p = c + ringRadius * F(cosf(a), sinf(a), 0);
                check(contact(r.at(p.x, p.z - .025f, p.y), V(.01)).cause, "Anneau sans contact");
            }
        }
    }
}
static void checkMooredDepth() {
    ParisActivity scene;
    unsigned festoon[2]{};
    for (unsigned id = 0; id < quais_ports::sites.size(); ++id) {
        const auto &site = quais_ports::sites[id];
        if (site.kiosk())
            continue;
        for (int light : {1, 2})
            for (bool merge : {true, false}) {
                scene.resetMeshes();
                scene.people.box(F(0), F(1), ink);
                scene.local.box(F(0), F(1), ink);
                ParisMoment frame{site.origin + F(0, 8, 0), F(upstream), 1., F2(0), 2, false};
                frame.light = light;
                scene.environment(frame);
                scene.finish(merge);
                std::vector<unsigned> indices(scene.indexCount());
                std::vector<Vertex> vertices(scene.vertexCount());
                scene.writeIndices(indices.data());
                scene.writeVertices(vertices.data());
                auto [first, end] = scene.moored;
                check(first >= 36 && first % 3 == 0 && end <= indices.size(), "Plage de bateau incorrecte");
                for (auto *part : {&quais_ports::hullSkin(id, 2, light == 2), &quais_ports::cached(id, 2)}) {
                    for (auto index : part->idx) {
                        const auto &v = vertices.at(indices.at(first));
                        const auto &original = part->v.at(index);
                        check(v.p == original.p && v.mat == original.mat, "Maillage de bateau décalé");
                        // The depth shader clips all three vertices of a light together.
                        // actor.vert rounds kind to the nearest integer for the
                        // depth pass. Only the glass bulbs use the 8.25 variant.
                        const bool bulb = v.mat == 8.25f;
                        if (bulb) {
                            check(int(v.mat + .5f) == 8 && v.c == F(1.f, .82f, .47f) &&
                                      part == &quais_ports::cached(id, 2),
                                  "Ampoule de guirlande incompatible avec la prépasse");
                            ++festoon[light - 1];
                        }
                        check((v.mat == 0 || v.mat == 1 || v.mat == 4 || v.mat == 8 || bulb || v.mat == 13 ||
                               v.mat == 14) && v.mat == vertices.at(indices.at(first - first % 3)).mat,
                              "Matériau de bateau incompatible avec la prépasse");
                        ++first;
                    }
                }
                check(first == end, "Plage de bateau incomplète ou prolongée");
            }
    }
    check(festoon[0] > 0 && festoon[0] == festoon[1], "Guirlande absente ou différente selon la lumière");
    scene.resetMeshes();
    check(!scene.moored.first && !scene.moored.end, "Ancienne coque conservée");
    scene.environment({quais_ports::sites[5].origin + F(0, 54, 0), F(upstream), 1., F2(0), 2, false});
    scene.finish(false);
    check(!scene.moored.first && !scene.moored.end, "Coque distante en prépasse");
}
static void checkPlatformContacts() {
    ParisActivity scene;
    scene.resetMeshes();
    ParisMoment f{{4473.f, 42.f, -2962.f}, {1.f, 0.f, 0.f}, 7., {}, 2, false};
    scene.footTraffic(f, true);
    scene.finish(false);
    const auto &contact = scene.platformContacts;
    valid(contact);
    check(scene.parts().back() == &contact, "Ombres de quai à dessiner en dernier");
    check(contact.idx.size() == scene.stats.passengers * 24u, "Ombres des voyageurs dissociées");
    for (auto &v : contact.v)
        check(v.mat == 5.f, "Corps de voyageur dans le lot translucide");
    std::vector<unsigned> indices(scene.indexCount());
    scene.writeIndices(indices.data());
    const size_t base = scene.vertexCount() - contact.v.size();
    const size_t first = indices.size() - contact.idx.size();
    for (size_t i = 0; i < indices.size(); ++i)
        check(i < first ? indices[i] < base : indices[i] == base + contact.idx[i - first],
              "Indice de contact sur le mauvais quai");
    scene.resetMeshes();
    check(scene.platformContacts.idx.empty() && !scene.indexCount(), "Ombres persistantes");
    scene.footTraffic(f, true);
    scene.finish(true);
    valid(scene.people);
    check(scene.platformContacts.idx.empty() && scene.people.idx == indices,
          "Ordre des voyageurs après fusion CPU");
}
int main() {
    checkPlatformContacts();
    checkVaultDepth();
    checkQuayIronwork();
    checkMooredDepth();
    const auto &map = perthMap(true);
    checkWalks(map);
    int boats = 0;
    for (const Car &c : map.metro.cars) {
        if (!c.barge()) {
            for (double t : {0., 4.5, 65.})
                check(map.metro.carHit(V(c.motion(t, true).position), t, .15), "Contact automobile décalé");
            continue;
        }
        ++boats;
        auto at = [&](double meters) { return c.motion(meters / -c.speed, true); };
        check(glm::length(at(0).position - at(c.circuit()).position) < .002, "Boucle non fermée");
        for (double s = 0; s < c.circuit(); s += 1.) {
            auto a = at(s), b = at(s + 1);
            check(glm::length(a.position - b.position) < 1.01 && glm::dot(a.axis, b.axis) > .996f,
                  "Saut de position ou de cap sur la Seine");
            V p(a.position), v(a.axis);
            check(map.metro.carHit(p + up, s / -c.speed, .15), "Contact de la vedette décalé");
            for (double d = -10; d <= 10; d += 2) {
                V q = p + d * v;
                for (double side : {-1.6, 0., 1.6}) {
                    V o = q + side * glm::cross(v, up) + 1.2 * up;
                    check(!map.intersects(o, o, V(1.13, 1.08, 1.13)), "Coque contre la rive ou une pile");
                }
                if (d > -10 && d < -4) {
                    V o = q + 2.8 * up;
                    check(!map.intersects(o, o, V(2.2, .7, 2.2)), "Cabine sous un tablier");
                }
            }
        }
    }
    check(boats == 14, "Nombre de vedettes");
    auto passes = [&](V a, V b) { return !map.intersects(a, b) && !map.intersects(b, a); };
    check(passes({3469.85, 12, -399.14}, {3524, 12, -378.37}), "Traversée Sully bloquée");
    check(passes({3393.23, 12, -484.22}, {3428.32, 12, -575.72}), "Traversée Richelieu bloquée");
    for (bool high : {false, true}) {
        for (int i = 0; i < 4; i++)
            valid(parisCar(i, slate, high));
        for (int i = 0; i < 2; i++)
            valid(parisCruise(i, high));
    }
    Flight f;
    f.launchParis();
    for (int i = 0; i < 960; ++i)
        f.tick({});
    check(f.flying == 0 && abs(f.streetTime() - 2.) < .001, "Horloge au sol");
    Log log;
    for (int i = 0; i < 70; ++i) {
        f.tick({1.});
        log.push(f, {}, true);
    }
    log.play = log.duration();
    check(abs(log.at(f).streetTime() - f.streetTime()) < .001, "Synchronisation du trafic en relecture");
    for (int t = 0; t < 180; t++) {
        auto v = parisForecast(3, t);
        check(v.x >= 0 && v.y >= 0 && v.x + v.y <= 1 && v.x * v.y == 0 && v == parisForecast(3, t + 180),
              "Cycle météo invalide");
    }
    ParisWorker worker;
    auto frame = [&](int weather, double time) {
        worker.submit({{4281.7, 10.8, 402.4}, {1, 0, 0}, time, parisForecast(weather, time), 2, false},
                      map.metro.cars);
        worker.wait();
        valid(worker.result.people);
    };
    frame(0, 5);
    check(worker.result.drops.empty(), "Pluie par temps sec");
    frame(1, 5);
    auto rain = worker.result.drops;
    check(!rain.empty(), "Pluie absente");
    frame(2, 5);
    check(!worker.result.drops.empty() && rain != worker.result.drops, "Neige absente");
    frame(1, 6);
    check(worker.result.drops != rain, "Précipitations figées");
    frame(1, 5);
    check(worker.result.drops == rain, "Précipitations non répétables");
    // SDL GPU generates the particles in a compute pass. Keep the forecast
    // for the walkers and invalidate the preceding frame's CPU particles.
    const auto crowds = worker.result.people.idx;
    ParisMoment gpuWeather{{4281.7, 10.8, 402.4}, {1, 0, 0}, 5, parisForecast(1, 5), 2, false};
    gpuWeather.cpuDrops = false;
    worker.submit(gpuWeather, map.metro.cars);
    worker.wait();
    check(worker.result.drops.empty() && worker.result.people.idx == crowds,
          "Météo GPU doublée sur CPU ou parapluies perdus");
    for (int quality = 0; quality <= 2; ++quality) {
        check(ParisActivity::dropBudget({0, 0}, quality) == 0, "Calcul de pluie par beau temps");
        check(ParisActivity::dropBudget({1, 0}, quality) == 7500 * (quality + 2) / 4, "Budget de pluie");
        check(ParisActivity::dropBudget({0, 1}, quality) == 4600 * (quality + 2) / 4, "Budget de neige");
    }
    std::cout << boats << " circuits, passages, modèles, météo et relecture vérifiés\n";
}
