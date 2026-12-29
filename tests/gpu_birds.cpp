#include "perth.hpp"
#include "paris_life.hpp"

using namespace ik;
namespace birds = ik::paris_birds;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void checkRoutes() {
    const auto &map = perthMap(true);
    int samples = 0;
    for (const auto &site : birds::sites) {
        F eye = site.origin + 200.f * U;
        for (int i = 0; i < site.count; ++i) {
            F previous = birds::pose(site, i, 0, eye).center;
            for (int j = 1; j <= 360; ++j) {
                double t = (double(j) / 360) * site.period;
                auto bird = birds::pose(site, i, t, eye);
                F p = bird.center;
                check(glm::length(p - previous) < .85f, "Discontinuité de trajectoire");
                check(glm::dot(glm::normalize(p - previous), bird.forward) > .99f, "Cap incohérent");
                check(std::abs(glm::dot(bird.forward, bird.up)) < .001f, "Assiette invalide");
                check(glm::length(glm::cross(bird.forward, bird.right) - bird.up) < .001f,
                      "Roulis incohérent");
                for (int k = 0; k < i; ++k)
                    check(glm::length(birds::pose(site, k, t, eye).center - p) > 1.7f, "Oiseaux superposés");
                // All escape offsets stay inside this swept cylinder. Also test
                // from above, so a body entirely inside a solid is caught.
                V center(p);
                auto roof = map.below(center + 250. * up, 255.);
                if (roof.point.y > p.y - 1. || map.intersects(center, center + 3.8 * up, V(1.55, .8, 1.55))) {
                    std::cerr << "Site " << site.origin.x << " at " << p.x << ", " << p.y << ", " << p.z
                              << " roof " << roof.point.y << '\n';
                    throw std::runtime_error("Obstacle sur le passage des pigeons");
                }
                previous = p;
                ++samples;
            }
        }
    }
    std::cout << samples << " positions des pigeons vérifiées sur la carte de Paris\n";
}

static void checkGeometry() {
    auto site = birds::sites[0];
    auto bird = birds::pose(site, 0, 0., site.origin);
    auto evade = birds::pose(site, 0, 0., bird.center);
    check(evade.center.y > bird.center.y + 2.5f, "Envol de proximité");
    auto flap = birds::pose(site, 0, .04, bird.center);
    check(abs(flap.shoulder - evade.shoulder) > .3f, "Aile figée");
    // A close flyby should stay continuous even while the flock is climbing.
    auto previous = birds::pose(site, 0, -2., bird.center);
    for (int i = -119; i <= 120; ++i) {
        auto current = birds::pose(site, 0, i / 60., bird.center);
        F step = current.center - previous.center;
        check(glm::length(step) < .35f && glm::dot(glm::normalize(step), current.forward) > .99f,
              "Saut de position lors de l'évitement");
        previous = current;
    }
    Mesh close;
    birds::append(close, evade.center, 0., 1);
    for (auto &v : close.v)
        check(glm::length(v.p - evade.center) > 2.4f, "Oiseau devant la caméra");
    Mesh near, far, off;
    birds::append(near, site.origin, 2., 2);
    birds::append(far, site.origin + U * 86.f, 2., 1);
    birds::append(off, site.origin + U * 86.f, 2., 0);
    check(off.v.empty() && !far.v.empty() && near.v.size() > far.v.size(), "Niveaux de détail des pigeons");
    for (const auto *mesh : {&near, &far}) {
        for (const auto &v : mesh->v)
            check(std::isfinite(glm::length(v.p)) && abs(glm::length(v.n) - 1.f) < .001f, "Sommet invalide");
        for (auto index : mesh->idx)
            check(index < mesh->v.size(), "Indice invalide");
    }
    ParisMoment frame{site.origin, X, 2., F2(0), 2, false};
    ParisActivity scene;
    scene.update(frame, {}, false);
    const auto still = scene.waterfront.v.size();
    // At Iéna, the swimming birds share their layer with the moored
    // restaurants and walkers. Check the full contiguous vertex sequence.
    const auto pigeons = near.v.size();
    unsigned swimmers = quais_oiseaux::append(near, frame.eye, frame.elapsed, frame.weather(), frame.quality,
                                             frame.drone);
    check(swimmers > 0 && near.v.size() > pigeons, "Colverts absents à Iéna");
    const auto &shore = scene.waterfront.v;
    auto contains = [&](size_t start) {
        return std::search(shore.begin(), shore.end(), near.v.begin() + start, near.v.end(),
                           [](const auto &a, const auto &b) { return a.p == b.p; }) != shore.end();
    };
    check(scene.stats.birds == swimmers && contains(pigeons), "Colverts absents sans réseau routier");
    frame.dynamic = true;
    scene.update(frame, {}, false);
    check(scene.stats.birds == swimmers, "Nombre de nageurs de la scène animée");
    check(shore.size() == still + pigeons && contains(0), "Groupe absent de la scène animée");
    frame.paris = false;
    // Keep the new neighbourhood layer separate. Inspect all vertices and
    // indices of the actual animated quay, including its non-animated streets.
    scene.update(frame, {}, false);
    auto streetFrame = frame;
    streetFrame.dynamic = false;
    ParisActivity streets;
    streets.update(streetFrame, {}, false);
    Mesh quay;
    std::array<glm::vec4, 4> wakes{};
    int count = 0;
    perth_life::append(quay, wakes, count, frame.eye, frame.direction, frame.elapsed, frame.sky,
                       frame.quality, frame.christmas);
    const auto offset = quay.v.size();
    for (auto index : streets.waterfront.idx)
        quay.idx.push_back(offset + index);
    const auto first = scene.people.v.size();
    auto expected = scene.people.idx;
    for (auto index : scene.waterfront.idx)
        expected.push_back(first + index);
    check(first + scene.waterfront.v.size() == offset + streets.waterfront.v.size() && expected == quay.idx,
          "Pigeons parisiens dans Perth");
    for (size_t i = 0; i < offset; ++i)
        check((i < first ? scene.people.v[i] : scene.waterfront.v[i - first]).p == quay.v[i].p,
              "Position de la faune et de la foule du quai");
    for (size_t i = 0; i < streets.waterfront.v.size(); ++i)
        check(scene.waterfront.v[offset - first + i].p == streets.waterfront.v[i].p, "Position des passants de Perth");
    Mesh neighbourhood;
    city_walks::append(neighbourhood, false, frame.eye, frame.direction, frame.elapsed, frame.weather(),
                       frame.quality, frame.light, frame.variableWeather, frame.drone);
    check(neighbourhood.idx == scene.local.idx && neighbourhood.v.size() == scene.local.v.size(),
          "Faune étrangère aux promenades de Perth");
    frame.paris = true;
    scene.update(frame, {}, false);
    check(scene.stats.birds == swimmers && shore.size() == still + pigeons && contains(0),
          "Position non déterministe au retour à Paris");
}
int main() {
    checkRoutes();
    checkGeometry();
}
