#include "perth.hpp"
#include "paris_life.hpp"
#include "city_routes.hpp"

using namespace ik;
namespace swan = ik::perth_life;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void checkRoutes() {
    const auto &map = perthMap();
    double gap = 0;
    for (const auto &walk : swan::walks) {
        for (double d = 0; d < walk.path.length(); d += .10) {
            V p = walk.at(d).point;
            auto hit = map.below(p + 2.7 * up, 3.);
            gap = max(gap, abs(hit.point.y - p.y));
            check(hit.supports() && gap < .016, "Pieds hors du quai");
            check(!map.intersects(p + .54 * up, p + 1.73 * up, V(.54, .44, .54)), "Passant dans un obstacle");
        }
    }
    for (const auto &boat : swan::fleet) {
        auto &c = boat.path;
        for (double d = .0; d < c.length(); d += .5) {
            auto pose = c.at(d);
            V p = pose.point;
            // Conservative swept volume covers the ferry's bow and the
            // tallest mast at full heel, including between half-metre samples.
            check(!map.intersects(p, p, V(13, 15, 13)), "Bateau dans le décor");
            check(glm::length(p - pontoon) > 18., "Bateau au départ du huit");
            check(glm::length(c.at(d + .1).point - c.at(d - .1).point - .2f * pose.forward) < .001f,
                  "Discontinuité de sillage");
            for (const auto &other : swan::fleet) {
                if (&boat == &other)
                    continue;
                auto &line = other.path;
                F2 v = line.b - line.a, r = F2(p.x, p.z) - line.a;
                r -= v * clamp(glm::dot(v, r) / glm::dot(v, v), 0.f, 1.f);
                check(glm::length(r) > line.radius + 22.f, "Croisement des couloirs de navigation");
            }
        }
    }
    for (auto &site : swan::gulls)
        for (int i = 0; i < site.count; ++i)
            for (int j = 0; j < 360; ++j) {
                V p = paris_birds::pose(site, i, j * site.period / 360., F(500)).center;
                check(!map.intersects(p, p + 4. * up, V(1.6, .9, 1.6)), "Mouette dans un obstacle");
            }
    std::cout << "Perth • écart maximal au sol " << 1000. * gap << " mm\n";
}

static void checkScene() {
    ParisMoment frame{F(pontoon), glm::normalize(F(quay - pontoon)), 0., F2(0), 1, false};
    frame.paris = false;
    frame.dynamic = true;
    frame.christmas = true;
    ParisActivity scene;
    scene.update(frame, {});
    check(scene.stats.walkers && scene.stats.birds && scene.stats.boats && scene.stats.festive,
          "Quai désert");
    check(scene.wakeCount > 0 && scene.wakeCount <= int(scene.wakes.size()), "Sillage absent");
    auto first = scene.wakes[0];
    check(glm::length(F2(first.z, first.w)) > .999f, "Orientation de sillage invalide");
    auto plain = scene.people.idx.size() - 3 * scene.stats.festive;
    frame.christmas = false;
    scene.update(frame, {});
    check(!scene.stats.festive && scene.people.idx.size() == plain, "Décorations persistantes");
    frame.sky = worldForecast(false, false, 3, 120);
    check(frame.sky.x > 0 && frame.sky.y == 0, "Neige à Perth");
    frame.elapsed = .25;
    scene.update(frame, {});
    check(glm::distance(first, scene.wakes[0]) > 1.f, "Ferry immobile");
    frame.elapsed = 0.;
    scene.update(frame, {});
    check(first == scene.wakes[0], "Sillage différent en relecture");
    frame.dynamic = false;
    scene.update(frame, {});
    check(!scene.wakeCount && scene.people.v.empty(), "Activité de Perth encore visible");
    frame.dynamic = true;
    frame.eye = F(4000);
    scene.update(frame, {});
    check(!scene.wakeCount && scene.people.v.empty(), "Acteurs hors de portée");
}

static void checkRace() {
    Mesh mesh;
    std::array<glm::vec4, 4> wakes{};
    size_t peak = 0;
    for (int j = 0; j < 120; ++j) {
        double angle = 1.5 * pi + 2. * pi * j / 120.;
        F eye = eight(angle);
        F view = glm::normalize(F(eight(angle + .001) - eight(angle - .001)));
        mesh.v.clear();
        mesh.idx.clear();
        int count = 0;
        swan::append(mesh, wakes, count, eye, view, 22. * j / 120., F2(j % 2, 0), 1, true);
        for (auto &v : mesh.v) {
            check(glm::length(v.p - eye) > 1.f, "Acteur sur le parcours du huit");
            check(std::isfinite(glm::length(v.p)) && abs(glm::length(v.n) - 1.f) < .001f, "Sommet invalide");
        }
        for (auto index : mesh.idx)
            check(index < mesh.v.size(), "Indice invalide");
        peak = max(peak, mesh.idx.size() / 3);
    }
    std::cout << "Perth • " << peak << " triangles au maximum sur le huit en moyen\n";
}

static void checkCityPass() {
    const auto &map = perthMap();
    Flight f;
    f.launchCity(false, 0);
    ParisActivity scene;
    for (int i = 0; i < 240; ++i) {
        double seconds = 26. + i / 60.;
        cityRoute(f, CityRoute::Quay, seconds, true);
        check(!map.intersects(f.a.p, f.a.p + f.a.v / 60., V(.4)), "Obstacle sur la vue de rue");
        ParisMoment frame{F(f.a.p), F(glm::normalize(f.a.v)), seconds, F2(0), 1, false};
        frame.paris = false;
        frame.dynamic = true;
        scene.update(frame, map.metro.cars);
        check(scene.stats.cars >= 10 && scene.stats.vans == 0, "Circulation australienne absente");
        for (const auto &car : map.metro.cars)
            check(!car.touches(f.a.p, seconds, .4), "Voiture sur le passage");
    }
    for (int i = 0; i <= 180; ++i) {
        F2 summer = worldForecast(false, false, 3, i);
        check(summer.y == 0.f && summer.x >= 0.f && summer.x <= 1.f, "Météo de Perth");
        check(worldForecast(false, true, 3, i) == parisForecast(3, i), "Cycle alpin");
    }
    check(worldForecast(false, false, 2, 0) == F2(0), "Neige inattendue à Perth");
    check(worldForecast(false, false, 3, 45).x == 1.f && worldForecast(false, false, 3, 120).x > 0.f,
          "Averses d’été absentes");
}

// A camera at Elizabeth Quay alone cannot detect an empty suburb. Use
// the real elevation of each start and the same neighbourhood as the pilot.
static void suburbs() {
    const auto &map = perthMap();
    const auto &roads = perthTraffic();
    const auto &paths = swan::footpaths();
    check(roads.circuits() > 2000 && paths.circuits() >= 3000, "Réseau périphérique incomplet");
    std::cout << "Perth • " << roads.moving() << " voitures supplémentaires et " << paths.moving()
              << " piétons dans les rues\n";
    Flight f;
    ParisActivity scene;
    for (unsigned i = 0; i < perthSites.size(); ++i) {
        f.launchPerth(i);
        F eye(f.a.p), view(f.a.q * ahead);
        for (double t : {0., 6., 12., 18.}) {
            unsigned base = 0, extra = 0, walks = 0;
            for (const auto &car : map.metro.cars)
                base += glm::distance(eye, car.motion(t).position) < 180.f;
            roads.visit(eye, t, 180.f, [&](const ParisTraffic::Pose &q, float) {
                ++extra;
                if (extra != 1)
                    return;
                V p(q.position);
                const auto hit = f.actorAt(p, f.actorRadius(), t);
                check(hit.cause && glm::dot(hit.velocity, V(q.axis)) > 0., "Trafic sans contact");
                auto ground = map.below(p + up, 2.);
                check(ground && abs(p.y - .8 - ground.point.y) < .09, "Voiture hors chaussée");
            });
            swan::streets(eye, t, 180.f, [&](const paris_walk::Place &p, double, unsigned, bool) {
                ++walks;
                if (walks != 1)
                    return;
                auto hit = f.actorAt(V(p.point) + up, f.actorRadius(), t);
                check(hit.cause && glm::dot(hit.velocity, V(p.forward)) > 0., "Passant sans contact");
                auto ground = map.below(V(p.point) + up, 1.1);
                check(ground && abs(p.point.y - ground.point.y) < .05, "Piéton hors sol");
            });
            if (t == 0.)
                std::cout << "180 m • " << perthSites[i].name << " • " << base << " + " << extra
                          << " voitures et " << walks << " piétons de rue\n";
            if (i)
                check(extra >= 3 && walks >= 2, "Rue vide au départ");
            ParisMoment frame{eye, view, t, F2(0), 2, false};
            frame.paris = false;
            frame.dynamic = true;
            scene.update(frame, map.metro.cars);
            size_t visible = 0;
            for (const auto &list : scene.groups)
                visible += list.size();
            check(visible && scene.stats.walkers, "Aucun acteur soumis au rendu");
        }
    }
}

int main() {
    suburbs();
    checkCityPass();
    checkRoutes();
    checkScene();
    checkRace();
}
