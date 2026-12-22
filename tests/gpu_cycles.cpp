#include "city_routes.hpp"
#include "paris_cycles.hpp"

using namespace ik;
static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
// Compare the actual mesh with the simulation probe. Shadows cannot be hit.
static void elbowClearance() {
    Flight flight;
    flight.launchParis(16);
    flight.liveTraffic = true;
    flight.started = true;
    flight.grounded = false;
    V radii = flight.actorRadius();
    Mesh mesh;
    unsigned overlaps = 0;
    for (double t : {0., 7.999, 8., 48.51}) {
        cycles::visit(F(0), t, 8000, [&](F p, F dir, F, double, unsigned) {
            mesh.v.clear();
            mesh.idx.clear();
            cycles::append(mesh, p, t, 2);
            for (double lateral : {-.60, -.40, .40, .60}) {
                V center = V(p) + lateral * glm::cross(V(dir), up) + 1.16 * up + .187 * V(dir);
                bool inside = std::any_of(mesh.v.begin(), mesh.v.end(), [&](const Vertex &vertex) {
                    V v = (V(vertex.p) - center) / radii;
                    return vertex.mat == 0 && glm::dot(v, v) < 1.;
                });
                auto contact = flight.actorAt(center, radii, t);
                check(inside == (abs(lateral) < .5), "Géométrie du coude inattendue");
                check(inside ? contact.cause && std::string_view(contact.cause) == "Impact avec un cycliste"
                             : !contact.cause,
                      "Désaccord entre le cycliste affiché et le contact");
                overlaps += inside;
            }
        });
    }
    check(overlaps == 8 * cycles::count, "Échantillonnage des coudes incomplet");
    std::cout << overlaps << " recouvrements du maillage confirmés par la physique\n";
}
int main() {
    // All probes use the packaged terrain and cars, without any GPU state.
    elbowClearance();
    const auto &map = perthMap(true);
    for (const auto &car : map.metro.cars) {
        if (car.barge())
            continue;
        // The entire car centre trajectory must stay out of both lanes,
        // even at the junctions where side streets meet the gallery.
        F a = car.center - car.start * car.direction - cycles::origin;
        F b = a + car.period * car.direction;
        auto station = [](F p) { return glm::dot(p, cycles::axis); };
        auto across = [&](F p) { return glm::dot(p, cycles::side) + 9.865f - .00089f * station(p); };
        check(max(station(a), station(b)) < cycles::west - 4 ||
                  min(station(a), station(b)) > cycles::east + 4 || max(across(a), across(b)) < -3.8f ||
                  min(across(a), across(b)) > 3.8f,
              "Trajectoire de voiture sur la piste cyclable");
    }
    int samples = 0;
    double worst = 0;
    for (double d = 0; d < 2 * cycles::half; d += .125) {
        V p(cycles::at(d));
        auto h = map.below(p + 3. * up, 3.8);
        check(h.supports() && h.kind != Site::Roof, "Chaussée absente");
        worst = max(worst, abs(h.point.y - p.y));
        check(!map.intersects(p + .23 * up, p + 2. * up, {.51, .16, .51}), "Piste cyclable obstruée");
        float s = glm::dot(F(p) - cycles::origin, cycles::axis);
        float offset = glm::dot(F(p) - cycles::origin, cycles::side) + 9.865f - .00089f * s;
        check(abs(offset) < 1.01f, "Sortie de voie");
        ++samples;
    }
    std::cout << samples << " contacts, écart maximal au sol " << worst << " m" << std::endl;
    check(worst < .021, "Roue hors du sol");
    check(glm::length(cycles::at(0) - cycles::at(2. * cycles::half)) < .001f, "Boucle ouverte");
    unsigned slowed = 0, faster = 0, following = 0;
    for (double t = -1.; t < 2 * cycles::duration / 5.2; t += .1) {
        for (unsigned i = 0; i < cycles::count; i++) {
            double d = cycles::distanceAt(i, t), next = cycles::distanceAt(i, t + .01);
            double speed = (next - d) * 100.;
            double accel = (next - 2. * d + cycles::distanceAt(i, t - .01)) * 10000.;
            check(speed > .65 && speed < 7.5 && abs(accel) < 5., "Vitesse discontinue");
            check(glm::distance(cycles::at(d), cycles::at(next)) < .076f, "Saut de position");
            double free = cycles::progress(cycles::chosenClock(i, t));
            following += free - d > .02;
            slowed += speed < 3. && abs(cycles::chosenClock(i, t) - cycles::cruiseClock(i, t)) > .2;
            faster += speed > 5.7;
            double gap = cycles::distanceAt((i + 1) % cycles::count, t) - d;
            if (gap < 0)
                gap += 2. * cycles::half;
            check(gap > 2.7, "Cyclistes superposés");
        }
    }
    std::cout << "Cadences lentes " << slowed << ", rapides " << faster << ", suivis " << following << '\n';
    check(slowed && faster && following, "Pas de réaction au cycliste précédent ou de variation de cadence");
    Flight flight;
    Mesh m;
    size_t maxVertices = 0;
    for (int q = 0; q < 3; q++) {
        for (double t = 0; t <= 30; t += .5) {
            cityRoute(flight, CityRoute::Rivoli, t);
            m.v.clear();
            m.idx.clear();
            cycles::append(m, F(flight.a.p), t, q);
            check(!m.idx.empty() && m.idx.size() % 3 == 0, "Aucun vélo à Rivoli");
            maxVertices = max(maxVertices, m.v.size());
            for (auto i : m.idx)
                check(i < m.v.size(), "Indice de dessin invalide");
            for (auto &v : m.v) {
                check(std::isfinite(glm::length(v.p)) && abs(glm::length(v.n) - 1.f) < .001f,
                      "Géométrie invalide");
                check(v.mat == 0 || v.mat == 5, "Matériau du cycliste");
            }
        }
    }
    auto before = m.v.size();
    cycles::append(m, F(0), 11., 2);
    check(m.v.size() == before, "Cyclistes dessinés hors du quartier");
    Mesh replay;
    cycles::append(replay, F(flight.a.p), 30., 2);
    check(replay.idx == m.idx && replay.v.size() == m.v.size(), "Relecture");
    for (size_t i = 0; i < m.v.size(); ++i)
        check(m.v[i].p == replay.v[i].p, "Trajectoire non déterministe");
    std::cout << cycles::count << " cyclistes, maximum " << maxVertices << " sommets sur le parcours"
              << std::endl;
}
