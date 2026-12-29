#include "impact.hpp"
#include <string_view>

#include "traffic_fixture.hpp"
#include "paris_population.hpp"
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
static void cycling() {
    Flight f;
    f.launchParis(16);
    f.liveTraffic = f.started = true;
    f.grounded = false;
    const V r = f.actorRadius();
    unsigned elbows = 0, clear = 0;
    for (double t : {0., 7.999, 8., 48.51}) {
        cycles::visit(F(0), t, 8000, [&](F p, F dir, F gradient, double d, unsigned i) {
            V axis(dir), side = glm::cross(axis, up);
            // Independent Rivoli regression coordinates, on both sides of
            // every cyclist. The narrower old torso missed all 464 elbows.
            V center = V(p) + 1.16 * up + .187 * axis;
            for (double s : {-1., 1.}) {
                auto contact = [&](double offset, bool visible = true) {
                    return streetContact(center + offset * s * side, r, t, true, visible, false, 0);
                };
                expect(contact(.40), "Impact avec un cycliste");
                ++elbows;
                check(!contact(.60).cause && !contact(.40, false).cause, "Collision latérale invisible");
                ++clear;
            }
            // A small probe has to follow both knees and pedals on the
            // local slope. A large enclosing box would also hit empty air.
            auto pose = cycles::rider(cycles::riderSeed(i), d);
            for (auto limb : pose.sides) {
                for (F joint : {limb.knee, limb.foot, limb.pedal, limb.elbow, limb.hand}) {
                    joint.y += cycles::gradeOffset(joint.y, joint.z, glm::dot(dir, gradient));
                    V point = V(p) + double(joint.x) * side + double(joint.y) * up + double(joint.z) * axis;
                    expect(streetContact(point, V(.009), t, true, true, false, 0), "Impact avec un cycliste");
                }
            }
            check(!streetContact(V(p) - .72 * axis + 1.18 * up, r, t, true, true, false, 0).cause,
                  "Espace au-dessus du pneu arrière bloqué");
            if (i == 12 && t == 8.) {
                // Move past the arm in one long step with both endpoints clear.
                V line = center + .40 * side;
                f.streetOffset = t;
                f.a.v = 24. * axis;
                f.a.p = line + .6 * axis;
                check(f.actorContact(line - .6 * axis, .05) && f.crashed &&
                          f.cause == "Impact avec un cycliste" && glm::dot(f.a.p - line, axis) < 0.,
                      "Coude traversé à grande vitesse");
            }
        });
    }
    // At bottom dead centre the right pedal intersects this point.
    // Half a revolution later only the opposite side should touch.
    for (double side : {1., -1.}) {
        ActorProbe bottom{{.137 * side, .14, -.06}, V(.01)};
        double d = (pi - cycles::riderSeed(0)) * (4.64 / (2 * pi));
        check(touchesBike(bottom, 0, d, 0) == (side > 0) && touchesBike(bottom, 0, d + 2.32, 0) == (side < 0),
              "Mauvaise phase de pédalage");
    }
    check(elbows == 8 * cycles::count && clear == elbows, "Contrôles latéraux incomplets");
    std::cout << elbows << " contacts aux coudes, " << clear << " passages latéraux libres\n";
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
            if (covered && paris_walk::nearCourse(paris_walk::courses[0], p.point, 3.f)) {
                check(!streetContact(center, r, t, true, false, true, 0).cause,
                      "Piéton invisible dans la course");
            } else if (covered) {
                // A race at Rivoli does not close the Forum galleries.
                expect(streetContact(center, r, t, true, false, true, 0), "Impact avec un passant");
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
    check(base == 4 * paris_population::streets && extras == 4 * paris_population::promenade && umbrellas &&
              bikes == 4 * cycles::count,
          "Échantillons manquants");
    std::cout << base + extras << " passants, " << umbrellas << " parapluies, " << bikes << " vélos\n";
}
static void vehicles() {
    Flight f;
    f.launchPerth();
    const auto &map = perthMap(false);
    V pos(perthTestCar(.5).position);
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
    auto roof = perthTestCar(f.flying);
    f.a.p = V(roof.position) + (.79 + foot - .0003) * up;
    f.a.v = perthTraffic().vehicleContact(V(roof.position), f.flying, V(.15)).velocity - .25 * up;
    f.contact(f.a.p + .001 * up);
    check(f.crashed && f.impactNormal.y > .99, "Contact sur le toit absent");
    hit.start(f);
    for (double t : {.04, .3, .5, 1., 1.4}) {
        V local = hit.at(t).p - V(perthTestCar(f.flying + t).position);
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
            check(q.rate > 0. ? glm::dot(contact.velocity, V(q.axis)) > 0.
                              : contact.velocity == V(0) && q.brake > .99f,
                  "Vitesse du trafic");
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
        check(count == 62, "Promeneurs de Perth absents");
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
static void tunnelTraffic() {
    Flight f;
    constexpr double t = 19.25;
    const auto middle = F(tuileries::point(420.));
    const auto shortCourse = trialAt(0, louvrePad);
    const auto longCourse = shortCourse + 1;
    check(cityTrials.at(shortCourse).tunnel() && cityTrials.at(longCourse).cathedral(), "Tunnel routes");
    for (bool network : {false, true}) {
        std::vector<V> points;
        for (int id : {-1, shortCourse, longCourse, -1}) {
            if (id < 0)
                f.launchParis(tunnelPad);
            else
                f.launchTrial(id);
            f.liveTraffic = network;
            int bikes = 0, runners = 0;
            tuileries_mobility::visit(middle, t, 1100.f, f.streetDrone(),
                [&](F p, auto...) {
                    if (!bikes++) points.push_back(V(p) + .88 * up);
                },
                [&](const auto &runner) {
                    if (!runners++) points.push_back(V(runner.place.point) + up);
                });
            check(id < 0 ? bikes == 14 && runners == 20 : !bikes && !runners, "Tunnel population");
            for (V point : points)
                check(bool(f.actorAt(point, f.actorRadius(), t).cause) == (id < 0), "Invisible tunnel contact");
            check(!f.actorAt(f.a.p, f.actorRadius(), t).cause, "Occupied tunnel spawn");
        }
    }
}
int main() {
    tunnelTraffic();
    streets();
    cycling();
    vehicles();
    waterfront();
    launches();
}
