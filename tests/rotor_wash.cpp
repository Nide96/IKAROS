#include "city_routes.hpp"
#include "rotor_wash.hpp"

using namespace ik;
using water::wash;

static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

int main() {
    Flight f;
    f.a.p = {0, 1, -20};
    f.a.rpm = 10800.;
    check(wash(f).jet.w == 0, "Drone posé");
    f.grounded = false;
    const auto still = wash(f);
    check(water::rotorLoads(f) == glm::vec4(1.f), "Pose avec régime moyen seulement");
    f.rpm = {10000., 5000., 0., 5000.};
    const auto loads = water::rotorLoads(f);
    check(loads.x == 4.f * loads.y && loads.z == 0.f && loads.w == loads.y &&
              abs(glm::dot(loads, glm::vec4(1.f)) - 4.f) < 1.e-6f,
          "Répartition quadratique de la poussée sur les quatre moteurs");
    f.rpm.fill(f.a.rpm);
    check(still.jet.x == 0 && still.jet.y == -20 && still.jet.w > .6f &&
              still.motion == glm::vec4(0, 0, 1, 0),
          "Stationnaire sur le lac");
    float previous = 1.f;
    for (double y : {.3, 1., 1.4, 2., 3., 3.49, 3.5}) {
        f.a.p.y = y;
        const auto w = wash(f).jet;
        check(w.w >= 0 && w.w < previous, "Atténuation en altitude");
        if (y <= 1.4)
            check(w.w > .5f, "Souffle trop faible près de la surface");
        if (y == 3.49)
            check(w.w < .001f, "Coupure brutale");
        previous = w.w;
    }
    check(previous == 0, "Portée du souffle");
    f.a.p.y = 1.;
    f.crashed = true;
    check(wash(f).jet.w == 0, "Collision");
    f.crashed = false;
    f.waterRpm = f.a.rpm;
    check(wash(f).jet.w == 0, "Animation d'immersion");
    f.waterRpm = -1;
    f.a.rpm = 0;
    check(wash(f).jet.w == 0, "Moteurs arrêtés");
    f.a.rpm = 5000.;
    check(wash(f).jet.w > 0 && wash(f).jet.w < still.jet.w, "Régime des moteurs");
    f.a.rpm = 10800.;
    f.c.arm *= 1.4;
    check(wash(f).jet.z > still.jet.z, "Envergure");
    f.a.v = {8, 0, -6};
    const auto moving = wash(f);
    check(moving.motion.x == 8 && moving.motion.y == -6 && moving.jet.w < still.jet.w, "Vitesse horizontale");
    f.a.v = V(0);
    f.wind = {3, 0, 0};
    check(wash(f).jet.x > 0 && wash(f).jet.w < still.jet.w, "Dérive sous le vent");
    f.wind = V(0);
    f.a.q = glm::angleAxis(pi / 6., right);
    check(abs(wash(f).jet.y + 20. + tan(pi / 6.)) < 1.e-5, "Projection suivant l'axe du souffle");
    f.a.q = glm::angleAxis(pi, right);
    check(wash(f).jet.w == 0, "Vol inversé");
    f.a.q = Q(1, 0, 0, 0);
    for (V p : {V(0, -.1, -20), V(53, 2, -20), stations[0] + up, start + .3 * up, finish + up}) {
        f.a.p = p;
        check(wash(f).jet.w == 0, "Immersion, relief, chalet ou ponton alpin");
    }
    f.a.p = {53, 2, -20};
    f.a.q = glm::angleAxis(-pi / 4., V(0, 0, 1));
    check(height(51., -20.) < 0 && wash(f).jet.w == 0, "Souffle à travers la berge");
    f.a.p.x = 51.;
    f.a.q = glm::conjugate(f.a.q);
    check(wash(f).jet.w == 0, "Jet incliné vers la terre");

    for (auto path : {CityRoute::Alpine, CityRoute::Quay, CityRoute::Paris}) {
        Flight demo;
        if (path != CityRoute::Alpine) {
            demo.launchCity(path == CityRoute::Paris);
            demo.a.rpm = 10800.;
            demo.grounded = false;
            demo.a.p = demo.port() + .6 * up;
            check(wash(demo).jet.w == 0, "Ponton urbain");
            demo.a.p = demo.paris ? V(105.98, 3., -375.43) : V(124., 3., -105.);
            check(demo.groundBelow(3.) && wash(demo).jet.w == 0, "Obstacle sur la rive");
        }
        cityRoute(demo, path, 11.);
        const auto low = wash(demo);
        check(demo.a.p.y == 2. && low.jet.w > .15f && low.jet.w < .5f, "Passage en rase-mottes");
        check(abs(sq(low.motion.z) + sq(low.motion.w) - 1.) < 1.e-6, "Axe de lacet non normalisé");
        cityRoute(demo, path, 25.);
        check(wash(demo).jet.w == 0, "Plan en altitude");
        cityRoute(demo, path, 11.);
        auto replay = wash(demo);
        check(replay.jet == low.jet && replay.motion == low.motion, "Retour arrière non déterministe");
        std::cout << (demo.paris   ? "Paris"
                      : demo.perth ? "Perth"
                                   : "Lac")
                  << " à 11 s, rayon " << low.jet.z << " m, intensité " << low.jet.w << '\n';
    }
}
