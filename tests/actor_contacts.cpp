#include "impact.hpp"
#include <string_view>

using namespace ik;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}
static void expect(ActorHit hit, std::string_view message) {
    check(hit.cause && hit.cause == message, "Obstacle absent ou mal identifié");
    check(abs(glm::length(hit.normal) - 1.) < 1.e-5 && std::isfinite(glm::length(hit.velocity)),
          "Repère de contact invalide");
}
static void streets() {
    Flight f;
    f.launchParis();
    const V r = f.actorRadius();
    unsigned base = 0, extras = 0, umbrellas = 0, bikes = 0;
    for (double t : {0., 7.999, 8., 48.51}) {
        auto checkPerson = [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
            double scale = paris_walk::scaleFor(seed);
            V hip(paris_walk::hipAt(paris_walk::phaseFor(walk, seed)));
            V center = V(p.point) + scale * (hip.y + .25) * up;
            expect(streetContact(center, r, t, true, f.liveTraffic, false, 0), "Impact avec un passant");
            if (covered) {
                check(!streetContact(center, r, t, true, false, true, 0).cause,
                      "Piéton invisible dans la course");
            }
            if (paris_walk::hasUmbrella(seed, 1, covered)) {
                V peak = V(p.point) + scale * ((hip.y + 1.201) * up + .131 * V(p.forward) +
                                               (.075 + hip.x) * glm::cross(V(p.forward), up));
                expect(streetContact(peak, r, t, true, f.liveTraffic, false, 1), "Impact avec un passant");
                check(!streetContact(peak, r, t, true, f.liveTraffic, false, 0).cause,
                      "Parapluie par temps sec");
                ++umbrellas;
            }
        };
        f.liveTraffic = false;
        paris_walk::visit(F(0), t, 8000, false, [&](auto &p, double walk, unsigned seed, bool covered) {
            if (!base) {
                V target = V(p.point) + 1.12 * up;
                f.grounded = false;
                f.started = true;
                f.a.p = target;
                f.contact(target);
                check(f.crashed && f.cause == "Impact avec un passant" && !f.inWater(),
                      "Passant traversé à Rivoli");
                f.crashed = false;
                f.a.v = 21. * V(p.forward);
                f.a.rpm = 11700.;
                f.a.p = target + V(p.forward);
                f.contact(target - V(p.forward));
                check(f.crashed && f.impactRpm == 11700. && glm::dot(f.a.p - target, f.a.v) < 0.,
                      "Traversée rapide ou choc enregistré après la traversée");
            }
            checkPerson(p, walk, seed, covered);
            ++base;
        });
        f.liveTraffic = true;
        promenade::visit(F(0), t, 8000, [&](auto &p, double walk, unsigned seed, bool covered) {
            checkPerson(p, walk, seed, covered);
            ++extras;
        });
        cycles::visit(F(0), t, 8000, [&](F p, F dir, F gradient, double, unsigned) {
            for (V target : {V(p) + up, V(p) + .53 * V(dir) + (.34 + .53 * glm::dot(dir, gradient)) * up}) {
                expect(streetContact(target, r, t, true, true, false, 0), "Impact avec un cycliste");
                check(!streetContact(target, r, t, true, false, false, 0).cause, "Vélo absent du rendu");
            }
            check(!streetContact(V(p) + 2.4 * up, r, t, true, true, false, 0).cause,
                  "Volume au-dessus du vélo");
            ++bikes;
        });
    }
    check(base == 4 * 181 && extras && umbrellas && bikes == 4 * cycles::count, "Échantillons manquants");
    std::cout << base + extras << " passants, " << umbrellas << " parapluies, " << bikes << " vélos\n";
}
static void vehicles() {
    Flight f;
    f.launchPerth();
    const auto &map = perthMap(false);
    const auto &car = map.metro.cars.front();
    V pos(car.motion(.5).position);
    f.a.p = map.below(pos, 2.).point + up * foot;
    f.started = true;
    check(!f.actorAt(f.a.p, f.actorRadius(), 0.).cause, "Drone déjà dans le véhicule");
    for (int tick = 0; tick < 240 && !f.crashed; ++tick)
        f.tick({});
    check(f.crashed && f.cause == "Impact avec un véhicule" && f.flying == 0. && f.streetTime() < .5 &&
              f.impactRpm == 0. && glm::dot(f.impactVelocity, f.impactNormal) > 2.,
          "Voiture traversée à l’arrêt");
    Impact hit;
    hit.start(f);
    check(hit.valid() && hit.intensity > .1 && glm::dot(hit.at(.025).v, f.impactNormal) > 1.,
          "Le véhicule doit communiquer une impulsion au drone immobile");
    // Approach the roof in the same frame as the moving vehicle. A
    // short-lived contact plane used to drop the drone through the cabin.
    f.reset();
    f.launchPerth();
    f.started = true;
    f.grounded = false;
    f.flying = .4;
    auto roof = car.motion(f.flying);
    f.a.p = V(roof.position) + (.79 + foot - .0003) * up;
    f.a.v = V(roof.axis) * double(car.speed) - .25 * up;
    f.contact(f.a.p + .001 * up);
    check(f.crashed && f.impactNormal.y > .99, "Contact sur le toit absent");
    hit.start(f);
    for (double t : {.04, .3, .5, 1., 1.4}) {
        V local = hit.at(t).p - V(car.motion(f.flying + t).position);
        check(local.y > .84 && local.y < .91 && horiz(local) < .5, "Drone dans l’habitacle après rebond");
    }
    f.reset();
    f.launchParis();
    f.liveTraffic = true;
    unsigned moving = 0, parked = 0, tall = 0;
    const auto &net = parisTraffic();
    net.visit(F(2048, 0, 0), 7.37, 5000, [&](const ParisTraffic::Pose &q, float) {
        auto contact = f.actorAt(V(q.position), f.actorRadius(), 7.37);
        expect(contact, q.parked ? "Impact avec une voiture garée" : "Impact avec un véhicule");
        if (q.parked) {
            check(contact.velocity == V(0), "Vitesse de stationnement");
            ++parked;
        } else {
            check(glm::dot(contact.velocity, V(q.axis)) > 0., "Vitesse du trafic");
            ++moving;
        }
        if (q.tall()) {
            expect(f.actorAt(V(q.position) + up, f.actorRadius(), 7.37), "Impact avec un véhicule");
            ++tall;
        }
        check(!net.hit(V(q.position) + 2. * up, 7.37, .2), "Contact fantôme au-dessus d'un toit");
    });
    check(parked == net.parked() && moving == net.moving() && tall > 0, "Trafic incomplet");
    for (const Car &boat : perthMap(true).metro.cars)
        if (boat.barge()) {
            auto pose = boat.motion(3., true);
            expect(f.actorAt(V(pose.position) + up, f.actorRadius(), 3.), "Impact avec un bateau");
        }
    std::cout << moving << " véhicules en mouvement et " << parked << " garés\n";
}
static void waterfront() {
    Flight f;
    f.launchPerth();
    const V r = f.actorRadius();
    for (double t : {0., 12.45, 46., 67.7}) {
        unsigned count = 0;
        perth_life::visit(F(0), t, 1000, [&](const paris_walk::Place &p, double, unsigned, bool) {
            f.liveWaterfront = true;
            expect(f.actorAt(V(p.point) + up, r, t), "Impact avec un passant");
            f.liveWaterfront = false;
            check(!f.actorAt(V(p.point) + up, r, t).cause, "Passant sans couche dynamique");
            ++count;
        });
        check(count == 44, "Promeneurs de Perth absents");
        for (unsigned i = 0; i < std::size(perth_life::fleet); ++i) {
            auto pose = perth_life::vesselPose(i, t);
            auto world = [&](V local) { return V(pose.center) + glm::dmat3(pose.basis) * local; };
            V point = world(i ? V(0, 5, .68) : V(0, 2, 0));
            f.liveWaterfront = true;
            expect(f.actorAt(point, r, t), i ? "Impact avec un voilier" : "Impact avec un ferry");
            V clear = world(i ? V(1.4, 6, 3) : V(0, .4, 0));
            check(!f.actorAt(clear, r, t).cause, "Passage sous le ferry ou à côté d’une voile bloqué");
            f.liveWaterfront = false;
            check(!f.actorAt(point, r, t).cause, "Navire invisible");
        }
        for (const auto &route : alpine_life::routes) {
            auto boat = alpine_life::position(route, t);
            auto stroke = alpine_life::stroke(boat, t);
            for (V p :
                 {V(boat.center) + .12 * up, V(stroke.chest), V(stroke.center) + 1.08 * V(stroke.shaft)}) {
                Flight lake;
                check(!lake.actorAt(p, r, t).cause, "Kayak invisible");
                lake.liveWaterfront = true;
                expect(lake.actorAt(p, r, t), "Impact avec un kayak");
            }
        }
        expect(waterContact(V(alpine_life::buoyAt(t)) + up, r, t, true, 0.f), "Impact avec une bouée");
    }
}
static void launches() {
    for (bool paris : {true, false}) {
        Flight f;
        f.launchCity(paris);
        for (unsigned i = 0; i < f.sites().size(); i++) {
            f.launchCity(paris, i);
            for (bool dynamic : {true, false}) {
                f.liveTraffic = paris && dynamic;
                f.liveWaterfront = !paris && dynamic;
                for (int k = 0; k < 900; ++k)
                    check(!f.actorAt(f.a.p, f.actorRadius(), k * .1).cause, f.sites()[i].name);
            }
        }
    }
}
int main() {
    streets();
    vehicles();
    waterfront();
    launches();
}
