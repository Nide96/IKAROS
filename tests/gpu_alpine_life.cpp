#include "alpine_life.hpp"
#include <stdexcept>

using namespace ik;
namespace lake = ik::alpine_life;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void checkRoutes() {
    // Include both ends of each lap. Allow for the entire hull and blades,
    // the footings below the gates, the landing pads and the chalet piers.
    for (auto r : lake::routes) {
        double dt = r.lap() / 720.;
        for (int i = 0; i <= 720; ++i) {
            auto a = lake::position(r, i * dt), b = lake::position(r, (i + 1) * dt);
            V p(a.center), delta = V(b.center) - p;
            delta.y = 0;
            check(abs(horiz(delta) / dt - r.speed) < .002, "Saut de position du kayak");
            check(glm::dot(glm::normalize(delta), V(a.heading)) > .999, "Cap du kayak");
            for (float dx : {-2.4f, 0.f, 2.4f})
                for (float dz : {-2.4f, 0.f, 2.4f})
                    check(height(p.x + dx, p.z + dz) < -.3, "Kayak échoué");
            for (V obstacle :
                 {start, finish, gate[0], gate[1], gate[2], stations[0], stations[1], V(lake::buoy)})
                check(horiz(obstacle - p) > 10., "Kayak sur le parcours ou le ponton");
        }
    }
    for (auto site : lake::spirals)
        for (int i = 0; i < 720; ++i) {
            double t = i * site.period / 720.;
            F bird = lake::flight(site, t, F(start));
            check(bird.y > height(bird.x, bird.z) + 3, "Rapace dans le relief");
            for (unsigned j : nearby(V(bird))) {
                auto tree = trees()[j];
                check(horiz(V(tree.p - bird)) > tree.r + 1.5 || bird.y > tree.p.y + tree.h + 1.5,
                      "Rapace dans un sapin");
            }
            F escape = lake::flight(site, t, bird);
            check(escape.y > bird.y + 4 && glm::distance(escape, lake::flight(site, t + .016, bird)) < .3f,
                  "Évitement du rapace");
        }
}

static void checkWind() {
    World calm{false}, storm{true, 4.8};
    Mesh slack, same, full;
    lake::windsock(slack, lake::buoy, 4.f, 1., true, calm);
    lake::windsock(same, lake::buoy, 4.f, 2., true, calm);
    lake::windsock(full, lake::buoy, 4.f, 1., true, storm);
    check(slack.v.size() == full.v.size() && slack.v.size() == same.v.size(), "Géométrie de la manche à air");
    double reach = 0, angle = 0;
    for (size_t i = 0; i < slack.v.size(); ++i) {
        check(slack.v[i].p == same.v[i].p && horiz(V(slack.v[i].p - lake::buoy)) < .8, "Vent désactivé");
        V delta(full.v[i].p - lake::buoy);
        delta.y = 0.;
        if (horiz(delta) > reach) {
            auto wind = storm.wind(V(lake::buoy) + 4. * up, 1.);
            wind.y = 0.;
            reach = horiz(delta);
            angle = glm::dot(glm::normalize(delta), glm::normalize(wind));
        }
    }
    check(reach > 2.2 && angle > .97, "Vent fort et manche à air désynchronisés");
}

static void checkScene() {
    F eye(0, 7, -66);
    std::array<glm::vec4, 4> wakes{};
    Mesh base, low, snow, replay, distant, calm;
    int count = 0;
    auto stats = lake::append(base, wakes, count, eye, -Z, 0., F2(0), 2, false);
    check(stats.boats == 2 && stats.birds == 3 && !stats.festive && count == 2, "Activité initiale du lac");
    for (int i = 0; i < count; ++i) {
        auto boat = lake::position(lake::routes[i], 0.);
        check(wakes[i] == glm::vec4(boat.center.x, boat.center.z, boat.heading.x, boat.heading.z),
              "Sillage détaché du kayak");
    }
    auto winter = lake::append(snow, wakes, count, eye, -Z, 0., F2(0, 1), 2, true);
    check(count == 4 && winter.festive && snow.idx.size() == base.idx.size() + 3 * winter.festive,
          "Décorations de Noël");
    auto filled = wakes;
    lake::append(replay, wakes, count, eye, -Z, 0., F2(0), 2, false);
    check(count == 4 && wakes == filled && replay.idx == base.idx && replay.v.size() == base.v.size(),
          "Tampon de sillages");
    lake::append(calm, wakes, count, eye, -Z, 0., F2(0), 2, false, World{false});
    unsigned smoke = 0;
    bool drift = false;
    for (size_t i = 0; i < base.v.size(); ++i) {
        const auto &v = base.v[i];
        check(v.p == replay.v[i].p && v.n == replay.v[i].n, "Animation non déterministe");
        if (v.mat == 11) {
            ++smoke;
            check(abs(v.n.x) == 1 && abs(v.n.y) == 1 && v.n.z > 0 && v.n.z < 1,
                  "Densité ou coordonnées de fumée");
            if (i < calm.v.size() && glm::distance(v.p, calm.v[i].p) > .5f)
                drift = true;
        } else
            check(smoke == 0, "Fumée avant un objet opaque");
    }
    check(smoke && drift, "Les cheminées ne réagissent pas au vent");
    lake::append(low, wakes, count, eye, -Z, 0., F2(1, 0), 0, false);
    lake::append(distant, wakes, count, F(0, 420, 0), -U, 0., F2(0), 2, true);
    check(low.v.size() < base.v.size() && distant.v.empty(), "Niveaux de détail du lac");
    for (const Mesh *m : {&base, &snow, &low, &calm}) {
        for (auto index : m->idx)
            check(index < m->v.size(), "Indice hors limites");
        for (auto &v : m->v)
            check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.n)) &&
                      (v.mat == 11 || abs(glm::length(v.n) - 1) < .001f),
                  "Sommet invalide");
    }
    std::cout << "Lac alpin, " << base.idx.size() / 3 << " triangles animés, " << winter.festive
              << " de Noël\n";
}

int main() {
    checkRoutes();
    checkWind();
    checkScene();
}
