#include "street_route.hpp"
#include "train_route.hpp"
#include "blue_route.hpp"
#include "gpu/pilot.hpp"
#include "navigation.hpp"
#include "navigation_favorites.hpp"
#include <filesystem>
#include "gpu/hud.hpp"
#include "render.hpp" // The reference camera is CPU-only. No GL context is created here.

using namespace ik;
using ik::gpu::Pilot;

static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
static void contactWindow() {
    Pilot p(true, 0, false, false);
    check(!p.contactWindow(), "Stationary pad prefetch");
    p.startTrial(20);
    const V origin = p.f.a.p;
    const auto radius = p.f.actorRadius();
    p.f.a.v = V(-10., 0., 0.);
    auto west = p.contactWindow();
    check(west && west->lo == F(origin - V(.8, 0., 0.) - V(radius.x, 2.5, radius.z)) &&
              west->hi == F(origin + radius),
          "Short approach changed the contact window");
    p.warmContacts();
    check(p.f.a.p == origin && p.f.a.v == V(-10., 0., 0.) && !p.f.crashed && !p.f.done &&
              p.f.rush.nextMark() == 0, "Speculation changed the flight");
    p.f.a.v = V(0., 0., 70.);
    auto fast = p.contactWindow();
    check(fast && fast->hi == F(origin + V(0., 0., 2.) + radius), "Unbounded contact prefetch");
    p.f.a.v = V(0., -5., 0.);
    auto dive = p.contactWindow();
    check(dive && dive->lo.y == float(origin.y - .4 - 2.5) && dive->hi.y == float(origin.y + radius.y),
          "Future ground effect query outside the contact window");
    p.paused = true;
    check(!p.contactWindow(), "Paused contact prefetch");
    p.paused = false;
    p.f.crashed = true;
    check(!p.contactWindow(), "Crashed contact prefetch");
}
static void trialSight() {
    // Exercise both actual Sport lenses, without a graphics context. Use an
    // independent pinhole calculation to catch the same sign bug in both.
    Pilot p(true, 0, false, false);
    p.startTrial(20);
    const auto &track = p.f.rush.route();
    check(track.cathedral() && track.markCount() == 12 && p.f.mode == SPORT, "Missing Notre-Dame trial");
    constexpr float aspect = 1920.f / 1200;
    int samples = 0, opposed = 0;
    Camera gl;
    for (int i = 0; i < track.markCount(); ++i) {
        p.f.rush.checkpoint = i;
        const V axis = track.markNormal(i), lateral = glm::cross(axis, up);
        for (int roll : {-60, -30, 0, 30, 60}) {
            Pose pose{};
            pose.p = track.mark(i) - 3.2 * axis - .42 * lateral - .72 * up;
            pose.v = 17. * axis;
            pose.q = glm::angleAxis(atan2(-axis.x, -axis.z), up) * glm::angleAxis(-.39, right) *
                     glm::angleAxis(glm::radians(double(roll)), -ahead);
            p.observePose(pose, 2.);
            gl.aim(pose, 2.f, aspect, false, 1, {}, {}, true, SPORT, true);
            trial::CircuitCue cue(p.f.rush, pose.p, Flight::flatForward(pose.q));
            check(!cue.waypoint && cue.target == track.mark(i), "Close approach lost the timing gate");
            const F delta = F(cue.target) - p.eye;
            const F side = glm::normalize(glm::cross(p.dir, p.vertical));
            const F2 expected = F2(glm::dot(delta, side) / aspect, -glm::dot(delta, p.vertical)) /
                                (glm::dot(delta, p.dir) * tanf(.5f * glm::radians(p.fov)));
            for (const M &vp : {p.vpReverse(aspect), gl.vp}) {
                const trial::Sight sight(vp, cue.target);
                check(sight.visible() && glm::length(sight.ndc - expected) < .001f,
                      "Sport FPV cue differs from optical projection");
                check(sight.side == (abs(expected.x) <= .045f ? 0 : expected.x > 0.f ? 1 : -1),
                      "Sport steering contradicts the lens");
                if (cue.turn > 6. && sight.side < 0) {
                    check(std::string_view(sight.label(cue)) == tr("Porte à gauche", "Gate left"),
                          "Aircraft heading overrode a projected left gate");
                    ++opposed;
                }
                ++samples;
            }
        }
    }
    check(samples == 120 && opposed > 0, "Missing bank-induced steering reversal");
    std::cout << "FPV Sport • 12 balises × 5 roulis × 2 projections sur CPU • " << opposed
              << " inversions de côté par rapport au cap\n";
}
static void tap(Pilot &p, SDL_Keycode key) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = key;
    p.event(e);
}
static void compare(const Pilot &p) {
    Camera gl;
    constexpr float aspect = 1920.f / 1200;
    for (bool reverse : {false, true}) {
        // Compare the same lens in both engines. The demo supplies authored
        // poses, while a flown GPS camera uses the aircraft's trim.
        gl.aim(p.f.a, 0, aspect, false, 1, {}, {}, p.f.perth, p.f.mode, p.f.paris, reverse, {}, p.f.acro,
               p.demo ? nullptr : &p.f.c);
        check(glm::length(gl.eye - p.eye) < 1.e-5f && glm::length(gl.dir - p.dir) < 1.e-5f &&
                  glm::length(gl.vertical - p.vertical) < 1.e-5f && gl.fov == p.fov,
              "Décalage de caméra FPV");
        M vp = reverse ? p.vpReverse(aspect) : p.vp(aspect);
        if (p.alpine()) {
            // GL forms (eye + dir) - eye on the lake. Compare at the lens
            // so that roundoff in its axes is not multiplied by distance.
            vp = glm::translate(vp, p.eye);
            gl.vp = glm::translate(gl.vp, gl.eye);
        }
        for (int i = 0; i < 4; ++i)
            check(glm::length(vp[i] - gl.vp[i]) < .001f, "Projection FPV différente du rendu de référence");
    }
}
static void route(bool paris, bool rivoli) {
    const unsigned start = rivoli ? 16u : 0u;
    Pilot p(paris, start, true, rivoli);
    check(p.rivoli() == rivoli && p.f.paris == paris && !p.alpine() && p.f.perth, "Mauvais parcours");
    tap(p, SDLK_F6);
    check(!p.traffic && !p.f.liveTraffic && p.christmas, "F6 hors profil dynamique");
    for (double t : {0., 4.5, 15., 19.999, 20., 21.999, 22., 29.99, 0.}) {
        p.route(t);
        check(p.f.flying == t && !p.f.grounded && p.f.started && p.f.a.rpm == 10800, "Horloge du parcours");
        if (rivoli)
            check(abs(p.f.a.p.y - (16. + 4. * cos(t * pi / 10.))) < 1.e-7, "Trajectoire de Rivoli");
        else if (paris && t == 20.)
            check(p.f.a.p == V(-248, 83, -66), "Transition vers la tour Eiffel");
        else if (!paris && t == 22.)
            check(p.f.a.p == V(220, 98, 130), "Transition vers Perth");
        compare(p);
        tap(p, SDLK_V);
        check(p.downView && p.dir == -F(up) && p.eye == F(p.f.a.p) &&
                  glm::dot(p.vertical, F(Flight::flatForward(p.f.a.q))) > .9999f,
              "Vue verticale en démo");
        tap(p, SDLK_V);
        compare(p);
    }
    tap(p, SDLK_RETURN);
    check(!p.demo && p.f.grounded && !p.f.started && p.f.unlimited && p.f.departure == start,
          "Retour de démonstration");
    for (unsigned i = 1; i <= p.f.sites().size(); ++i) {
        tap(p, SDLK_N);
        check(!p.streetPad && p.f.departure == (i + start) % p.f.sites().size(), "Site de lancement");
    }
    tap(p, SDLK_F5);
    tap(p, SDLK_L);
    check(p.weather == 1 && p.lighting == 2, "Éclairage et météo");
    if (paris) {
        tap(p, SDLK_F5);
        check(p.weather == 2, "Neige à Paris");
    }
    tap(p, SDLK_F5);
    check(p.weather == 3, "Météo variable et absence de neige à Perth");
    tap(p, SDLK_F5);
    check(p.weather == 0, "Retour au temps dégagé");
    tap(p, SDLK_ESCAPE);
    check(p.quit, "Sortie de vol");
}
static void barbes() {
    Pilot p(true, 0, false, false, true, false, true);
    p.startBarbes();
    const auto here = p.f.a.p;
    check(p.streetPlan && p.f.mode == GPS && p.navigation.customHome &&
              std::abs(here.x - 4410.) < .02 && std::abs(here.z + 2944.) < .02 &&
              here.y > 45. && here.y < 48. && p.dir.x > .85f, "Barbès • départ vers le métro");
    p.f.env.breeze = false;
    for (int i = 0; i < int(2. / step) && !p.f.crashed; ++i)
        p.f.tick(Sticks{0, 0, 0, .45});
    check(!p.f.crashed && p.f.a.p.x > here.x + 1., "Barbès • approche du parvis");
    tap(p, SDLK_R);
    check(glm::distance(p.f.a.p, here) < .02, "Barbès • retour au métro");
}
static void clignancourt() {
    Pilot p(true, 0, false, false, true, false, true);
    p.startClignancourt();
    const auto here = p.f.a.p;
    check(p.streetPlan && p.f.mode == GPS && p.navigation.customHome &&
              std::abs(here.x - 4079.59) < .02 && std::abs(here.z + 4449.15) < .02 &&
              here.y > 28. && here.y < 38. && p.dir.z < -.85f, "Porte de Clignancourt • départ vers le métro");
    p.f.env.breeze = false;
    for (int i = 0; i < int(2. / step) && !p.f.crashed; ++i)
        p.f.tick(Sticks{0, 0, 0, .45});
    check(!p.f.crashed && p.f.a.p.z < here.z - 1., "Porte de Clignancourt • approche du parvis");
    tap(p, SDLK_R);
    check(glm::distance(p.f.a.p, here) < .02, "Porte de Clignancourt • retour au métro");
}
static void joffrin() {
    Pilot p(true, 0, false, false, true, false, true);
    p.startJoffrin();
    const auto here = p.f.a.p;
    check(p.streetPlan && p.f.mode == GPS && p.navigation.customHome &&
              std::abs(here.x - 4050.) < .02 && std::abs(here.z + 3933.) < .02 &&
              here.y > 36. && here.y < 40. && p.dir.z < -.85f, "Jules Joffrin • départ vers le métro");
    p.f.env.breeze = false;
    for (int i = 0; i < int(2. / step) && !p.f.crashed; ++i)
        p.f.tick(Sticks{0, 0, 0, .45});
    check(!p.f.crashed && p.f.a.p.z < here.z - 1., "Jules Joffrin • approche du parvis");
    tap(p, SDLK_R);
    check(glm::distance(p.f.a.p, here) < .02, "Jules Joffrin • retour au métro");
}

static void lachaise() {
    Pilot p(true, 0, false, false, true, false, true);
    p.startLachaise();
    const auto here = p.f.a.p;
    check(p.streetPlan && p.f.mode == GPS && p.navigation.customHome &&
              std::abs(here.x - 7281.031) < .02 && std::abs(here.z + 284.073) < .02 &&
              here.y > 31. && here.y < 32., "Père-Lachaise • départ devant la grille");
    p.f.env.breeze = false;
    for (int i = 0; i < int(12. / step) && !p.f.crashed && p.f.a.p.x < 7301.; ++i)
        p.f.tick(Sticks{0, 0, 0, .49});
    check(!p.f.crashed && p.f.a.p.x >= 7301., "Père-Lachaise • passage sous la grille");
    tap(p, SDLK_R);
    check(glm::distance(p.f.a.p, here) < .02, "Père-Lachaise • retour au boulevard");
}

static void gambetta() {
    Pilot p(true, 0, false, false, true, false, true);
    p.startGambetta();
    const auto here = p.f.a.p;
    std::cout << "Gambetta " << here.x << " " << here.y << " " << here.z << "\n";
    check(p.streetPlan && p.f.mode == GPS && p.navigation.customHome &&
              std::abs(here.x - 7943.) < 10 && std::abs(here.z + 827.) < 10 &&
              here.y > 61. && here.y < 73. && p.dir.x > .87f && p.dir.z < -.25f,
          "Gambetta • départ face à la mairie");
    p.f.env.breeze = false;
    for (int i = 0; i < int(1.6 / step) && !p.f.crashed; ++i)
        p.f.tick(Sticks{0, 0, 0, .45});
    check(!p.f.crashed && p.f.a.p.x > here.x + 1., "Gambetta • approche de la fontaine");
    tap(p, SDLK_R);
    check(glm::distance(p.f.a.p, here) < .02, "Gambetta • retour place Gambetta");
}

static void lyonForecourt() {
    Pilot p(true, 0, false, false, true, false, true);
    p.startLyon();
    const auto here = p.f.a.p;
    check(p.streetPlan && p.f.mode == GPS && p.f.liveTraffic && p.navigation.customHome &&
              std::abs(here.x - 6090.8) < .02 && std::abs(here.z - 1360.6) < .02 &&
              here.y > 13.4 && here.y < 14.2 && p.dir.x > .7f && p.dir.z > .57f,
          "Gare de Lyon • départ face au hall 1");
    p.f.env.breeze = false;
    for (int i = 0; i < int(12. / step) && !p.f.crashed && p.f.a.p.x < 6126.; ++i)
        p.f.tick(Sticks{0, 0, 0, .82});
    check(!p.f.crashed && p.f.a.p.x >= 6126., "Gare de Lyon • entrée sous la halle");
    tap(p, SDLK_R);
    check(glm::distance(p.f.a.p, here) < .02, "Gare de Lyon • retour au parvis");
}

static void streetDepartures() {
    Pilot p(true, int(parisSites.size()), false, false, true, false, true);
    for (unsigned i = 0; i < Pilot::streetPads.size(); ++i) {
        const auto &site = Pilot::streetPads[i];
        const V origin = p.f.a.p;
        check(p.streetPad == i && p.f.departure < p.f.sites().size() && p.f.liveTraffic &&
                  horiz(origin - site.probe) < .02 &&
                  (i == street_pads::panoramas ? abs(origin.y - 9.95) < .20 :
                   i == street_pads::verdeau ? abs(origin.y - 5.92) < .20 :
                   i == street_pads::louvre ? abs(origin.y - 9.) < .25 : origin.y > 6. && origin.y < 8.) &&
                  glm::dot(glm::normalize(V(p.dir.x, 0, p.dir.z)),
                           glm::normalize(V(site.target.x - site.probe.x, 0, site.target.z - site.probe.z))) > .99,
              "Orientation du départ piéton");
        if (i >= street_pads::dussoubs) {
            // A direct CLI launch, before any input or camera update. Check
            // that it points at the same landmark as the shortcut reached with N.
            Pilot direct(true, int(parisSites.size() + i), false, false, true, false, true);
            check(direct.streetPad == i && direct.viewId() == 1 && !direct.external() &&
                      direct.f.grounded && direct.f.mode == GPS && direct.f.a.p == origin &&
                      direct.eye == p.eye && direct.dir == p.dir,
                  "Départ FPV devant le repère");
            compare(direct);
            if (i != street_pads::turbigo && i != street_pads::louvre) {
                tap(direct, SDLK_F4);
                check(direct.f.rush.active && direct.f.rush.route().site == int(direct.f.departure) &&
                          direct.f.rush.route().site >= passage_site::grandCerf,
                      "Défi de quartier absent depuis le raccourci de rue");
                tap(direct, SDLK_F4);
                check(!direct.f.rush.active && direct.f.a.p == origin, "Retour au porche depuis le défi");
            }
            // Climb to the reported observation heights before crossing the
            // stone planter or parapet. The covered passages are entered low.
            const double level = i == street_pads::turbigo ? 11. : i == street_pads::louvre ? 12.4 : origin.y + 1.8;
            check(!perthMap(true).intersects(V(origin.x, level, origin.z), site.target, V(hull, foot, hull)),
                  "Approche obstruée depuis le départ");
        }
        check(!perthMap(true).intersects(origin + .42 * up, origin + 18. * up, V(.19)),
              "Colonne de décollage obstruée");
        for (double t : {0., 8., 26.}) {
            p.f.streetOffset = t;
            for (int j = 0; j < 480; ++j)
                p.f.tick({.52, 0, 0, 0});
            check(!p.f.crashed && p.f.started && !p.f.grounded, "Décollage dans la rue");
            tap(p, SDLK_R);
            check(p.streetPad == i && p.f.a.p == origin, "Retour au départ piéton");
        }
        tap(p, SDLK_RETURN);
        tap(p, SDLK_RETURN);
        check(!p.demo && p.f.a.p == origin, "Retour de démo dans la rue");
        tap(p, SDLK_N);
    }
    check(!p.streetPad && p.currentSite() == 0, "Retour aux sites habituels");
}
static void alpineFlight() {
    Pilot p(false, 0, true, false, true, true);
    check(p.alpine() && !p.rivoli() && !p.f.perth && !p.f.paris && p.f.freeFly && p.f.unlimited,
          "Vol libre du Val d’Or");
    const Pose first = p.f.a;
    Flight judge = p.f;
    judge.freeFly = judge.countFreeGates = false; // Independent check with the original race judge.
    for (int i = 1; i <= 30 * 480; ++i) {
        const Pose prev = p.f.a;
        p.route(i * step);
        judge.a = p.f.a;
        judge.contact(prev.p);
        check(!judge.crashed && !judge.grounded, "Collision sur le parcours du lac");
        check(p.f.passed == (i == 30 * 480 ? 0 : judge.passed), "Progression des anneaux en démo");
        check(glm::length(p.f.a.p - prev.p) < 24. * step && glm::length(p.f.a.v - prev.v) < 30. * step,
              "Discontinuité du parcours du lac");
        if (i % 480 == 0)
            compare(p);
    }
    check(judge.passed == 3 && judge.accuracy > 2.999, "Passage des anneaux");
    check(p.f.a.p == first.p && glm::length(p.f.a.v - first.v) < 1.e-6, "Bouclage de la démo");
    p.route(17.);
    check(p.f.passed == 3, "Accès direct après les anneaux");
    p.route(3.);
    check(p.f.passed == 1, "Recul du parcours de mesure");
    tap(p, SDLK_RETURN);
    for (unsigned i = 0; i < alpineSites.size(); ++i) {
        check(p.f.departure == i && p.f.a.p == alpineSites[i].probe + foot * up && p.f.grounded &&
                  p.f.freeFly && p.f.mode == GPS && !p.f.passed && p.f.countFreeGates,
              "Ponton de départ");
        check(glm::dot(V(p.dir), alpineSites[i].target - p.f.a.p) > 0., "Orientation vers les anneaux");
        tap(p, SDLK_N);
    }
    check(p.f.departure == 0, "Bouclage des pontons");
    for (int state : {1, 2, 3, 0}) {
        tap(p, SDLK_F5);
        check(p.weather == state, "Météo du lac");
    }
    auto cross = [](Flight &f, V center, double direction = 1.) {
        f.grounded = false;
        f.started = true;
        f.a.p = center + direction * .01 * ahead;
        f.contact(center - direction * .01 * ahead);
    };
    Flight legacy;
    legacy.freeFly = true;
    cross(legacy, gate[0]);
    check(legacy.passed == 0, "Compteur activé hors du mode libre SDL GPU");
    cross(p.f, gate[1]);
    cross(p.f, gate[0], -1.);
    cross(p.f, gate[0] + right * 6.);
    check(!p.f.crashed && !p.f.passed, "Anneau hors ordre, à contresens ou manqué");
    for (int i = 0; i < int(gate.size()); ++i) {
        cross(p.f, gate[i]);
        check(!p.f.crashed && !p.f.done && p.f.passed == i + 1, "Compteur en vol libre");
    }
    p.f.a.p = finish + up * (foot - .001);
    p.f.a.v = -.2 * up;
    p.f.contact(p.f.a.p + up * .002);
    check(p.f.grounded && !p.f.done && !p.f.crashed && p.f.passed == 3, "Posé libre après le slalom");
    Sticks climb{};
    climb.gas = 1.;
    p.f.tick(climb);
    check(!p.f.grounded && !p.f.done && p.f.passed == 3, "Redécollage après le slalom");
    tap(p, SDLK_R);
    check(p.f.grounded && p.f.passed == 0 && p.f.accuracy == 0. && p.f.countFreeGates,
          "Remise à zéro des anneaux");
}
static void cameraViews() {
    int sites = 0;
    for (int map : {0, 1, 2}) {
        for (int site = 0; site < LaunchSettings::siteCounts[map]; ++site) {
            Pilot p(map == 0, site, false, false, true, map == 2);
            LaunchSettings s;
            s.map = map;
            s.site = site;
            s.camera = 0;
            p.configure(s);
            const auto pose = p.f.a;
            check(p.external() && p.viewId() == 0, "Poursuite au décollage");
            for (int camera : {0, 1, 2}) {
                check(p.viewId() == camera && p.cameraPreference() == camera, "Sélection de caméra");
                const auto eye = p.eye;
                const auto dir = p.dir;
                if (camera == 1)
                    compare(p);
                else {
                    check(p.external(), "Drone invisible au départ");
                    check(glm::dot(glm::normalize(F(pose.p) - eye), dir) > .91f, "Cadrage du départ");
                    if (p.f.perth)
                        check(!perthMap(p.f.paris).intersects(pose.p + .04 * up, V(eye), V(.08)),
                              "La caméra traverse le décor");
                }
                tap(p, SDLK_V);
                check(p.downView && !p.external() && p.viewId() == 4 && p.dir == -F(up), "Vue verticale");
                tap(p, SDLK_C);
                check(p.viewId() == camera && p.eye == eye && p.dir == dir, "Retour de la verticale");
                tap(p, SDLK_C);
            }
            check(p.viewId() == 0 && p.f.a.p == pose.p && p.f.a.q == pose.q && p.f.t == 0.,
                  "Changement de caméra sans déplacer le drone");
            ++sites;
        }
        Pilot p(map == 0, 0, true, false, true, map == 2);
        LaunchSettings s;
        s.map = map;
        s.camera = LaunchSettings::topDown;
        p.configure(s);
        check(p.viewId() == 4 && p.cameraPreference() == s.camera, "Démo verticale depuis le lanceur");
        tap(p, SDLK_V);
        compare(p);
        tap(p, SDLK_C);
        for (int view : {2, 0}) {
            check(p.camera == view, "Défilement en démo");
            for (int i = 0; i < 30 * 60; ++i) {
                p.route(i / 60.);
                auto clip = p.vpReverse(1.6f) * glm::vec4(F(p.f.a.p), 1.f);
                check(p.body.p == p.f.a.p && p.body.q == p.f.a.q && p.external() && clip.w > .2f &&
                          std::abs(clip.x) < clip.w * .91f && std::abs(clip.y) < clip.w * .91f,
                      "Drone hors cadre pendant la démo");
            }
            tap(p, SDLK_C);
        }
        p.selectCamera(2);
        tap(p, SDLK_RETURN);
        check(p.external() && p.viewId() == 2 && !p.demo, "Retour au pilotage en cinéma");
        tap(p, SDLK_P);
        tap(p, SDLK_C);
        tap(p, SDLK_V);
        check(p.viewId() == 2, "Caméra modifiée en pause");
        tap(p, SDLK_P);
        tap(p, SDLK_N);
        check(p.viewId() == 2 && p.f.departure == 1, "Caméra perdue au changement de site");
        tap(p, SDLK_R);
        check(p.viewId() == 2, "Caméra perdue au redémarrage");
    }
    for (int id = 0; id < int(cityTrials.size()); ++id) {
        const auto &track = cityTrials[id];
        Pilot pilot(!track.map, track.site, false, false, true, false, true);
        LaunchSettings cfg;
        cfg.map = track.map;
        cfg.activity = 3;
        cfg.trial = id;
        for (int sector : {0, 1, 2}) {
            cfg.trialSector = sector;
            pilot.configure(cfg);
            check(pilot.f.rush.course == id && pilot.f.rush.first == sector &&
                  pilot.f.a.p == track.startPosition(sector), "Wrong trial launch from map");
        }
    }
    check(sites == int(parisSites.size()) + 6 + 2, "Nombre de sites de lancement");
}
static void cameraObstacles() {
    Pilot p(false, 0, false, false, true, true);
    for (int view : {0, 2}) {
        // The chalet lies directly behind the chase lens or on the
        // right-hand side of the initial cinema orbit.
        p.f.a.p = stations[0] + 2. * up - 4.85 * (view == 0 ? V(Z) : V(X));
        p.f.a.q = Q(1, 0, 0, 0);
        p.selectCamera(view);
        const auto offset = V(p.eye) - p.f.a.p;
        check(p.external() && glm::length(offset) < 1., "Absence de repli devant le chalet");
        for (int i = 0; i <= 20; ++i)
            check(!cabinContact(p.f.a.p + offset * (i / 20.)), "La caméra traverse le chalet");
    }
}
// Even a failing test must never write the pilot's actual favourites.
struct NavigationProfile {
    const std::filesystem::path root = std::filesystem::current_path();
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / ("ikaros-pilot-nav-" + std::to_string(getpid()));
    NavigationProfile() {
        check(std::filesystem::create_directory(dir), "Profil temporaire de navigation");
        std::filesystem::create_directory(dir / "local");
        std::filesystem::current_path(dir);
    }
    ~NavigationProfile() {
        std::filesystem::current_path(root);
        std::filesystem::remove_all(dir);
    }
};

static void freeNavigation() {
    LaunchSettings settings;
    check(settings.destination == -1, "Destination inattendue au premier vol");
    const auto streets = nav::search("Rue Montorgueil", 1);
    check(!streets.empty(), "Rue Montorgueil absente de la carte");
    settings.destination = streets.front();
    settings.site = 16;
    Pilot p(true, settings.site, false, false, true, false, true);
    p.configure(settings);
    check(p.navigation.enabled && p.navigation.destination == settings.destination &&
              !p.navigation.expanded && !p.navigation.returning && p.f.departure == unsigned(settings.site),
          "Destination et départ de Paris confondus");
    check(nav::FlightMap::bearing({0,-1}) == 0 && nav::FlightMap::bearing({1,0}) == 90 &&
              nav::FlightMap::bearing({0,1}) == 180 && nav::FlightMap::bearing({-1,0}) == 270,
          "Orientation de la carte");
    gpu::HudLayout map;
    map.rasterize();
    check(map.hasPostcards, "Chargement des 50 vignettes dans le carnet de vol");
    NavigationProfile profile;
    map.navigation = &p.navigation;
    auto render = [&](int w, int h) {
        map.layout(p.f, w, h, 1, 0, false, p.paused, true, 60.f, false, true, false);
        check(!p.navigation.roads.empty() && p.navigation.large == p.paused &&
                  map.vertices.size() * sizeof(gpu::HudLayout::Point) <= gpu::Hud::capacity,
              "Carte absente ou trop lourde");
        for (auto v : map.vertices)
            check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= map.extent.x &&
                      v.position.y <= map.extent.y, "Carte hors écran");
    };
    render(1920, 1200);
    const auto stamp = p.navigation.stamp;
    p.f.flying += .1;
    render(1920, 1200);
    check(p.navigation.stamp == stamp, "Index recalculé avant 200 ms");
    p.f.flying += .11;
    render(1920, 1200);
    check(p.navigation.stamp > stamp, "Carte figée");
    p.f.flying = 0;
    tap(p, SDLK_M);
    render(960, 540);
    render(1024, 768);
    tap(p, SDLK_N);
    check(p.navigation.editing && p.navigation.expanded && p.paused, "N ouvre le sélecteur");
    for (auto k : {SDLK_M, SDLK_N, SDLK_H, SDLK_P, SDLK_B, SDLK_F4, SDLK_R})
        tap(p, k);
    check(p.navigation.editing && p.paused && p.hud && !p.muted && !p.quit && !p.f.rush.active &&
              p.f.departure == unsigned(settings.site),
          "Raccourci de vol déclenché par la saisie");
    auto type = [&](const char *name) {
        SDL_Event event{};
        event.type = SDL_EVENT_TEXT_INPUT;
        event.text.text = name;
        p.event(event);
    };
    type("Place du Châ");
    tap(p, SDLK_BACKSPACE);
    type("âtelet");
    render(960, 540);
    tap(p, SDLK_F2);
    nav::Favorites saved;
    check(saved.load() && saved.ids.size() == 1 && nav::places()[saved.ids.front()].name == "Place du Châtelet",
          "Saisie UTF-8 ou enregistrement du favori");
    tap(p, SDLK_ESCAPE);
    check(p.paused && p.navigation.expanded && !p.navigation.editing &&
              p.navigation.destination == settings.destination,
          "Échap doit annuler la destination sans reprendre le vol");
    tap(p, SDLK_N);
    tap(p, SDLK_TAB);
    render(1024, 768);
    tap(p, SDLK_RETURN);
    check(p.paused && !p.demo && p.navigation.expanded && !p.navigation.editing &&
              p.navigation.destination == saved.ids.front(),
          "Confirmer le favori sans lancer la démonstration");
    tap(p, SDLK_N);
    tap(p, SDLK_DELETE);
    check(!p.navigation.editing && p.navigation.destination == -1 && p.paused, "Retirer le guidage");
    tap(p, SDLK_N);
    type("rue montorgueil");
    tap(p, SDLK_RETURN);
    check(p.navigation.destination == settings.destination, "Retrouver la cible initiale");
    tap(p, SDLK_M);
    const auto pos = p.f.a.p;
    tap(p, SDLK_HOME);
    check(p.navigation.returning && p.f.a.p == pos, "Le retour doit guider sans déplacer le drone");
    tap(p, SDLK_HOME);
    check(!p.navigation.returning && p.navigation.destination == settings.destination, "Destination perdue");
    tap(p, SDLK_H);
    check(!p.hud, "Masquage de l’aide en navigation");
    for (auto close : {SDLK_M, SDLK_P, SDLK_ESCAPE}) {
        const double before = p.f.t;
        tap(p, SDLK_M);
        check(p.navigation.expanded && p.paused && !p.muted, "La carte doit suspendre le vol sans couper le son");
        p.advance(.125);
        check(p.f.t == before && p.f.a.p == pos, "La simulation avance sous la carte");
        tap(p, close);
        check(!p.navigation.expanded && !p.paused && !p.quit && !p.hud && !p.muted,
              "La fermeture de la carte doit restaurer le vol et le HUD");
    }
    tap(p, SDLK_H);
    tap(p, SDLK_ESCAPE);
    tap(p, SDLK_M);
    check(p.paused && !p.navigation.expanded && p.muted && p.hud, "M en pause doit garder la sourdine");
    tap(p, SDLK_ESCAPE);
    tap(p, SDLK_F4);
    tap(p, SDLK_M);
    check(p.f.rush.active && !p.navigation.expanded && !p.paused, "Carte de vol libre ouverte en défi");
}

static void configuredFlight() {
    LaunchSettings s;
    s.map = 2;
    s.site = 1;
    s.mode = ACRO;
    s.wind = s.christmas = s.rumble = s.hud = 0;
    s.light = s.weather = 2;
    s.volume = 35;
    s.musicVolume = 45;
    s.music = int(Music::Constant);
    s.track = 8;
    s.muted = 1;
    Pilot p(false, s.site, false, false, true, true);
    p.radio.keyboardAcro.fov = 98;
    p.f.c.acroAero = true;
    p.f.c.acroTii = 2;
    p.radio.keyboardAcro.rate[1] = 460;
    p.configure(s);
    auto verify = [&] {
        check(p.f.mode == ACRO && p.fov == 98 && p.f.departure == 1 && p.f.grounded, "Mode Acro du lanceur");
        check(p.f.acroAirActive() == p.f.c.acroAero, "Aérodynamique du vol libre Acro");
        check(p.f.acro.rate == std::array<int, 3>{708, 460, 434} && !p.radio.keyboardAcro.rate[0],
              "Profil TII et réglages personnels");
        check(!p.hud && !p.f.env.breeze && !p.christmas && !p.radio.enableRumble && p.lighting == 2 &&
                  p.weather == 2,
              "Réglages de vol du lanceur");
        check(p.muted && p.music() == Music::Constant && abs(p.volume - .35) < 1.e-6, "Son du lanceur");
    };
    verify();
    tap(p, SDLK_ESCAPE);
    check(p.paused && !p.quit, "Échap doit préserver le vol lancé depuis le menu");
    tap(p, SDLK_ESCAPE);
    check(!p.paused && !p.quit, "Échap doit reprendre la même session");
    verify();
    tap(p, SDLK_RETURN);
    check(p.demo && p.f.mode == GPS, "La démo impose sa caméra et sa trajectoire");
    tap(p, SDLK_RETURN);
    verify();
    tap(p, SDLK_F);
    tap(p, SDLK_R);
    verify();
    english = true;
    tap(p, SDLK_P);
    check(std::string_view(p.soundInfo()) == "Muted", "Sourdine en anglais");
    tap(p, SDLK_M);
    check(std::string_view(p.soundInfo()) == "Constant", "Musique en anglais");
    check(std::string_view(gpu::HudLayout::flightTip(p.f, false, true, true)).find("Take off") !=
              std::string_view::npos,
          "Aide en anglais");
    s.muted = 0;
    p.configure(s);
    check(p.soundInfo() && std::string_view(p.soundInfo()) == FlightMusic::catalog[7].name,
          "Première piste du lanceur");
    tap(p, SDLK_B);
    check(p.quit && p.paused, "B en pause pour quitter le vol configuré");
    for (int quality : {0, 1, 2, 3, 4}) {
        s.vkQuality = quality;
        s.map = 1;
        Pilot perth(false, 5, false, false, s.dynamicWorld());
        check(perth.traffic == (quality > 0) && perth.f.liveWaterfront == perth.traffic,
              "Perth • rendu et contacts des profils Moyen et Standard");
    }
    english = false;
}
static void fpvPhysics() {
    Pilot p(false, 0, false, false, true, true);
    auto &f = p.f;
    LaunchSettings s;
    s.map = 2;
    s.mode = ACRO;
    s.wind = 0;
    f.c = Params{};
    p.radio.keyboardAcro = {};
    for (int profile : {LaunchSettings::Training, LaunchSettings::Freestyle, LaunchSettings::Racing}) {
        s.fpvProfile = profile;
        p.configure(s);
        const auto rig = preset(f.c, profile - 1);
        check(f.controller().motorTau == rig.motorTau && f.controller().maxN == rig.maxN &&
                  f.controller().rates == rig.rates && f.controller().acroWash && f.controller().acroRoll,
              "Acro presets use the requested motor, rate and aero settings");
        const int expected[]{0, 379, 0, 708};
        check(f.acro.rate[0] == expected[profile] && !p.radio.keyboardAcro.rate[0], "TII defaults");
    }
    s.fpvProfile = LaunchSettings::Expert;
    s.fpvRollP = 110;
    s.fpvPitchI = 85;
    s.fpvYawD = 120;
    s.fpvThrust = 115;
    s.fpvMotor = 80;
    s.fpvCurve = 1;
    s.fpvWash = 0;
    p.configure(s);
    auto verify = [&] {
        const auto &t = f.controller();
        check(t.kp == f.c.kp * V(1, 1, 1.1) && t.ki == f.c.ki * V(.85, 1, 1) && t.kd == f.c.kd * V(1, 1.2, 1),
              "Independent PID gains in body coordinates");
        check(t.motorTau == f.c.motorTau * .8 && t.maxN == f.c.maxN * 1.15 && t.acroRoll && !t.acroWash &&
                  f.acro.rate[1] == 358,
              "Expert motor and aero settings");
    };
    verify();
    tap(p, SDLK_RETURN);
    check(p.demo && &f.controller() == &f.c, "No Acro tuning during demo");
    tap(p, SDLK_RETURN);
    tap(p, SDLK_R);
    verify();
    // At 480 Hz compare the actual controller with the same coefficients
    // supplied directly and with a flight without any launcher settings.
    for (Mode mode : {GPS, ALT, ANGLE, SPORT, ACRO}) {
        Flight sample = f;
        sample.select(mode);
        sample.a.p = sample.anchor = V(0, 100, -110);
        sample.continuousTraffic = sample.liveWaterfront = false;
        Flight direct = sample, original = sample;
        if (mode == ACRO)
            direct.c = *sample.launchAcro;
        direct.launchAcro.reset();
        original.launchAcro.reset();
        original.acro = {};
        for (int tick = 0; tick < 480; ++tick) {
            const Sticks input{tick < 96 ? .25 : -.1, .05, tick < 140 ? .38 : -.12, .08};
            for (auto *flight : {&sample, &direct, &original})
                flight->tick(input);
            check(!sample.crashed && sample.a.p == direct.a.p && sample.w == direct.w &&
                      sample.rpm == direct.rpm,
                  "Controller matches direct physics");
        }
        check((sample.a.p != original.a.p) == (mode == ACRO), "Only manual Acro trajectory changes");
    }
    s.fpvAero = 0;
    p.configure(s);
    check(!f.acroAirActive() && !f.controller().acroDrive && !f.controller().acroRoll &&
              f.acro == AcroProfile{} && s.fpvCurve == 1,
          "Restore dependent controls only when available");
    s.fpvProfile = LaunchSettings::Original;
    p.configure(s);
    check(!f.launchAcro && &f.controller() == &f.c, "Remove all overrides");
}

static void manual(bool alpine) {
    Pilot p(!alpine, 0, false, false, true, alpine);
    check(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL Gamepad");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "IKAROS Test SDL GPU";
    desc.vendor_id = 0x045e;
    desc.product_id = 0x02ea;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && p.radio.open(id), "Manette de test");
    auto *js = SDL_GetGamepadJoystick(p.radio.dev);
    auto axis = [&](SDL_GamepadAxis channel, Sint16 value) {
        check(SDL_SetJoystickVirtualAxis(js, channel, value), "Axe virtuel");
        SDL_UpdateJoysticks();
    };
    auto button = [&](SDL_GamepadButton b, bool shoulder) {
        check(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, shoulder), "LB");
        SDL_UpdateJoysticks();
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    };
    axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    p.advance(.125);
    check(p.radio.needCentre && p.f.grounded, "Verrouillage initial");
    axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    p.advance(.125);
    check(!p.radio.needCentre && abs(p.f.streetTime() - .25) < 1.e-7, "Cadence de simulation au sol");
    button(SDL_GAMEPAD_BUTTON_RIGHT_STICK, true);
    check(p.music() == Music::Off && !p.muted, "LB + RS coupe uniquement la musique");
    button(SDL_GAMEPAD_BUTTON_LEFT_STICK, true);
    check(p.soundInfo() && std::string(p.soundInfo()) == musicLabel(Music::Off), "Piste en sourdine");
    SDL_Event score{};
    score.type = SDL_EVENT_KEY_DOWN;
    score.key.key = SDLK_M;
    score.key.mod = SDL_KMOD_SHIFT;
    p.event(score);
    check(p.music() == Music::Constant && !p.muted, "Maj + M et volume indépendant");
    tap(p, SDLK_M);
    check(p.muted && p.music() == Music::Constant, "M coupe le son général");
    tap(p, SDLK_M);
    p.event(score);
    check(!p.muted && p.music() == Music::Auto, "Retour au mix adaptatif");
    score.key.key = SDLK_N;
    p.event(score);
    check(p.f.departure == 0 && p.soundInfo() && std::string(p.soundInfo()) != musicLabel(Music::Auto),
          "Maj + N change la piste sans changer de départ");
    const std::string title = p.soundInfo();
    score.key.repeat = true;
    p.event(score);
    check(p.soundInfo() && title == p.soundInfo(), "Répétition de Maj + N");
    button(SDL_GAMEPAD_BUTTON_LEFT_STICK, true);
    check(p.soundInfo() && title != p.soundInfo() && p.music() == Music::Auto && !p.paused && !p.muted,
          "LB + LS change de piste en conservant le mode adaptatif");
    button(SDL_GAMEPAD_BUTTON_NORTH, true);
    check(p.downView && p.dir == -F(up), "LB + Y en vue verticale");
    button(SDL_GAMEPAD_BUTTON_NORTH, false);
    check(!p.downView, "Y revient au FPV");
    for (int view : {2, 0, 1}) {
        button(SDL_GAMEPAD_BUTTON_NORTH, false);
        check(p.viewId() == view, "Changement en vol avec Triangle ou Y");
        button(SDL_GAMEPAD_BUTTON_NORTH, true);
        check(p.downView && p.dir == -F(up), "Vue verticale manette");
        button(SDL_GAMEPAD_BUTTON_NORTH, false);
        check(p.viewId() == view, "Retour exact à la caméra précédente");
    }
    compare(p);
    tap(p, SDLK_V);
    button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true);
    check(!p.downView, "Le changement de site rétablit le FPV");
    button(SDL_GAMEPAD_BUTTON_SOUTH, false);
    check(p.demo && !p.f.grounded, "Démonstration avec A");
    button(SDL_GAMEPAD_BUTTON_SOUTH, false);
    check(!p.demo && p.f.grounded && p.f.departure == 1, "Retour au départ choisi avec A");
    tap(p, SDLK_R);
    button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true);
    button(SDL_GAMEPAD_BUTTON_DPAD_UP, true);
    check(p.f.mode == SPORT && p.weather == 1, "Météo ou sport sur manette");
    button(SDL_GAMEPAD_BUTTON_DPAD_LEFT, false);
    check(!p.hud, "Masquage HUD");
    axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    for (int i = 0; i < 60; ++i)
        p.advance(1. / 60.);
    check(p.f.a.p.y > (alpine ? finish : p.f.port()).y + .5 && !p.f.crashed && abs(p.f.flying - 1.) < 1.e-7,
          "Décollage Sport");
    compare(p);
    tap(p, SDLK_P);
    double t = p.f.t;
    p.advance(.125);
    check(p.paused && p.f.t == t, "Temps pendant la pause");
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(!p.paused && p.f.grounded && p.f.mode == GPS, "Retour au départ");
    p.radio.padAcro.fov = 92;
    p.radio.padAcro.tilt = 38;
    for (int i = 0; i < 3; ++i)
        button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, false);
    axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    p.advance(.02);
    check(p.f.mode == ACRO && p.fov == 92, "Profil Acro");
    compare(p);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    check(!p.quit, "Sortie intempestive pendant le vol");
    tap(p, SDLK_P);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    check(p.quit, "Retour au lanceur depuis la pause");
    p.quit = false;
    tap(p, SDLK_P);
    LaunchSettings settings;
    settings.map = alpine ? 2 : 0;
    settings.hud = 0;
    p.configure(settings);
    if (!alpine) {
        NavigationProfile profile;
        // Let SDL translate the virtual joystick. Route the emitted gamepad events,
        // including releases, rather than calling Pilot::button directly.
        auto set = [&](SDL_GamepadButton b, bool down) {
            check(SDL_SetJoystickVirtualButton(js, b, down), "Bouton virtuel de navigation");
            SDL_UpdateJoysticks();
            SDL_Event e{};
            const auto type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
            bool delivered = false;
            while (SDL_PeepEvents(&e, 1, SDL_GETEVENT, type, type) == 1) {
                if (e.gbutton.which == id && e.gbutton.button == b) {
                    p.event(e);
                    delivered = true;
                }
            }
            check(delivered, "Événement SDL absent pour la manette virtuelle");
        };
        auto press = [&](SDL_GamepadButton b) {
            set(b, true);
            set(b, false);
        };
        axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
        p.advance(.05);
        axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
        p.advance(.15);
        axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
        check(!p.f.grounded && p.f.flying > 0., "Décoller avant de changer de destination");
        auto &map = p.navigation;
        const auto pos = p.f.a.p;
        const auto before = p.f.flying;
        const auto site = p.f.departure;
        const auto mode = p.f.mode;
        const auto view = p.viewId();
        const int weather = p.weather;
        set(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
        press(SDL_GAMEPAD_BUTTON_BACK);
        set(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
        check(map.expanded && p.paused && map.destination == -1, "LB + Back sans destination");
        press(SDL_GAMEPAD_BUTTON_WEST);
        check(map.editing && map.selected() >= 0, "X ouvre les lieux disponibles");
        const int first = map.selected();
        press(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(map.selected() != first, "Page de destinations suivante");
        press(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        check(map.selected() == first, "Retour à la première page");
        press(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        const int second = map.selected();
        check(second >= 0 && second != first, "Deuxième destination");
        press(SDL_GAMEPAD_BUTTON_DPAD_UP);
        check(map.selected() == first, "Retour à la première ligne");
        press(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        press(SDL_GAMEPAD_BUTTON_NORTH);
        nav::Favorites saved;
        check(saved.load() && saved.ids == std::vector<int>{second}, "Y ajoute un favori persistant");
        press(SDL_GAMEPAD_BUTTON_EAST);
        check(!map.editing && p.paused && map.expanded && map.destination == -1, "B annule le choix");
        press(SDL_GAMEPAD_BUTTON_WEST);
        press(SDL_GAMEPAD_BUTTON_WEST);
        check(map.editing && map.favoriteOnly && map.selected() == second, "X filtre les favoris");
        press(SDL_GAMEPAD_BUTTON_SOUTH);
        check(!map.editing && map.expanded && map.destination == second && p.paused,
              "A applique la destination");
        press(SDL_GAMEPAD_BUTTON_NORTH);
        check(map.returning, "Y guide vers le départ");
        press(SDL_GAMEPAD_BUTTON_NORTH);
        press(SDL_GAMEPAD_BUTTON_WEST);
        press(SDL_GAMEPAD_BUTTON_NORTH);
        check(saved.load() && saved.ids.empty(), "Y retire le favori sans retirer la cible");
        press(SDL_GAMEPAD_BUTTON_EAST);
        p.advance(.125);
        press(SDL_GAMEPAD_BUTTON_EAST);
        check(!map.expanded && !map.returning && map.destination == second && !p.paused && !p.quit &&
                  !p.hud && !p.demo && p.f.flying == before && p.f.a.p == pos && p.f.departure == site &&
                  p.f.mode == mode && p.viewId() == view && p.weather == weather,
              "La manette a déclenché une commande de vol pendant la navigation");
        p.advance(.05);
        check(p.f.flying > before && !p.f.crashed, "Reprise du vol après changement de cible");
    }
    tap(p, SDLK_B);
    check(p.f.mode == SPORT && !p.quit, "B hors pause reste le raccourci Sport");
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(!p.quit && !p.paused && p.f.grounded && p.f.mode == GPS, "Carré ou X en vol repart du départ");
    button(SDL_GAMEPAD_BUTTON_START, false);
    check(p.paused && !p.quit, "Options ou Start ouvre la pause même sans HUD");
    button(SDL_GAMEPAD_BUTTON_DPAD_UP, true);
    check(p.paused && !p.quit, "Le raccourci Sport ne doit pas quitter le vol en pause");
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(p.paused && p.quit, "Carré ou X en pause revient aux paramètres sans réinitialiser le vol");
    p.quit = false;
    tap(p, SDLK_ESCAPE);
    tap(p, SDLK_RETURN);
    tap(p, SDLK_ESCAPE);
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(p.quit && p.demo && p.paused, "Retour aux paramètres depuis une démo en pause");
    p.quit = false;
    tap(p, SDLK_P);
    check(SDL_DetachVirtualJoystick(id), "Déconnexion manette");
    SDL_Event e{};
    e.type = SDL_EVENT_GAMEPAD_REMOVED;
    e.gdevice.which = id;
    p.event(e);
    check(p.paused && !p.radio.dev, "Pause après déconnexion");
    // Both calls to manual() must construct their Pilot before SDL can
    // auto-select a physical controller instead of the next virtual one.
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}
static void trafficClock() {
    gpu::HudLayout hud;
    gpu::HudLayout::fromLauncher = true;
    hud.rasterize();
    for (auto path : {CityRoute::Paris, CityRoute::Quay, CityRoute::Alpine}) {
        bool paris = path == CityRoute::Paris;
        Pilot p(paris, 0, false, false, true, path == CityRoute::Alpine);
        check(p.traffic && p.f.liveTraffic == paris && p.christmas, "Profil dynamique au départ");
        for (bool en : {false, true}) {
            english = en;
            check(std::string_view(pauseSettingsKeys(false, false)).starts_with("B"),
                  "Touche clavier en pause");
            for (bool xbox : {false, true}) {
                std::string_view keys = pauseSettingsKeys(true, xbox);
                check(keys.starts_with("B") && keys.ends_with(xbox ? "X"
                                                              : en ? "Square"
                                                                   : "Carré"),
                      "Afficher le clavier et la manette ensemble");
                hud.vertices.clear();
                hud.label(keys, 0, 0, 15, hud.mint, 1, 1);
                for (const auto &v : hud.vertices)
                    check(v.position.x >= -216, "Raccourcis trop larges pour le bandeau des paramètres");
                hud.vertices.clear();
                hud.label(hud.flightTip(p.f, false, true, xbox), 0, 0, 13, hud.white, 0, .5f);
                for (const auto &v : hud.vertices)
                    check(abs(v.position.x) < hud.tipWidth(true) * .5f - 10, "Aide manette trop large");
            }
            for (int view : {0, 1, 2, 4})
                for (bool paused : {false, true}) {
                    hud.layout(p.f, 1280, 800, 2, 3, false, paused, true, 60.f, false, true, false, true, 2,
                               16.f, view, "01234567890123456789");
                    if (!paused) {
                        const bool reticle =
                            std::any_of(hud.vertices.begin(), hud.vertices.end(), [&](const auto &v) {
                                return glm::length(v.position - F2(hud.extent) * .5f) < 5.f;
                            });
                        check(reticle == (view == 1 || view == 4), "Réticule sur le drone");
                    }
                    check(!hud.vertices.empty() &&
                              hud.vertices.size() * sizeof(gpu::HudLayout::Point) <= gpu::Hud::capacity,
                          "Capacité du HUD");
                    for (const auto &v : hud.vertices)
                        check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= hud.extent.x &&
                                  v.position.y <= hud.extent.y,
                              "Débordement du HUD");
                }
        }
        english = false;
        p.advance(.125);
        check(abs(p.sceneTime() - .125) < 1.e-7 && p.f.flying == 0, "Ville figée au départ");
        p.f.started = true;
        p.f.flying = 3.;
        p.advance(.125);
        check(abs(p.sceneTime() - 3.25) < 1.e-7 && p.f.flying == 3., "Ville figée après le retour au sol");
        tap(p, SDLK_P);
        p.advance(.125);
        check(abs(p.sceneTime() - 3.25) < 1.e-7, "Trafic en pause");
        SDL_Event toggle{};
        toggle.type = SDL_EVENT_KEY_DOWN;
        toggle.key.scancode = SDL_SCANCODE_F6;
        p.event(toggle);
        toggle.key.repeat = true;
        p.event(toggle);
        check(!p.christmas && p.paused, "F6 en pause ou répétition clavier");
        tap(p, SDLK_R);
        check(p.sceneTime() == 0., "Horloge au redémarrage");
        check(p.f.liveTraffic == paris && !p.christmas, "Réglages perdus au redémarrage");
        tap(p, SDLK_RETURN);
        tap(p, SDLK_F6);
        check(p.demo && p.f.liveTraffic == paris && p.christmas, "F6 en démonstration");
        for (int i = 0; i < 241; ++i)
            p.advance(.125);
        check(abs(p.sceneTime() - 30.125) < 1.e-7 && p.f.flying == .125, "Horloge au retour de boucle");
    }
    gpu::HudLayout::fromLauncher = false;
}
// Exercise the actual manual update loop, pause, impact camera and restart.
// The previous Rue du Louvre spawn lies in an active traffic lane.
static void movingObstacles() {
    Pilot p(true, 17, false, false, true);
    for (int i = 0; i < 80; ++i)
        p.advance(.125);
    check(!p.f.crashed && !p.f.started, "Site 18 sur une voie active");
    tap(p, SDLK_R);
    const auto &map = perthMap(true);
    p.f.a.p = map.below({3745, 390, -434}, 400).point + foot * up;
    p.f.started = true;
    tap(p, SDLK_P);
    p.advance(.15);
    check(p.sceneTime() == 0. && !p.f.crashed, "Choc pendant la pause");
    tap(p, SDLK_P);
    for (int i = 0; i < 60 && !p.f.crashed; ++i)
        p.advance(1. / 60.);
    check(p.f.crashed && p.f.cause == "Impact avec un véhicule" && p.f.flying == 0.,
          "Véhicule traversé après un posé à Paris");
    const auto eye = p.eye;
    p.advance(.05);
    check(glm::length(p.eye - eye) > .01f, "Pas de mouvement après l’impact");
    tap(p, SDLK_R);
    check(!p.f.crashed && p.f.impactVelocity == V(0), "Choc résiduel au départ");
    for (bool alpine : {false, true}) {
        Pilot waterfront(false, 0, false, false, true, alpine);
        auto &f = waterfront.f;
        f.grounded = false;
        f.started = true;
        f.a.p = alpine ? V(alpine_life::position(alpine_life::routes[0], 0.).center) + up * .14
                       : V(perth_life::fleet[0].at(0.).point) + up * 2.;
        waterfront.advance(step);
        check(f.crashed && f.cause == (alpine ? "Impact avec un kayak" : "Impact avec un ferry"),
              "Obstacle nautique absent en vol manuel");
    }
}
static void collision(bool paris, bool alpine = false) {
    Pilot p(paris, 0, false, false, false, alpine);
    for (int view : {1, 0, 2})
        for (bool water : {false, true}) {
            p.selectCamera(view);
            p.f.grounded = false;
            p.f.started = true;
            const V pad = alpine ? start : p.f.port();
            p.f.a.p = water ? (alpine ? V(0., 0., -15.) : paris ? seineLap(0.) : quay) : pad;
            p.f.a.p.y = (water ? 0. : pad.y) + .09;
            p.f.a.v = -up * 6.;
            p.advance(1. / 60.);
            check(p.f.crashed && p.f.inWater() == water, "Contact avec le ponton ou l’eau");
            tap(p, SDLK_C);
            check(p.viewId() == view, "Changement de caméra pendant un choc");
            F initial = p.eye;
            const auto impactTime = p.sceneTime();
            for (int i = 0; i < 10; ++i)
                p.advance(1. / 60.);
            check(p.sceneTime() > impactTime && p.f.streetTime() == impactTime,
                  "Ville figée pendant une collision");
            check(glm::length(p.eye - initial) > .005f && p.eye.y > 0, "Caméra figée après collision");
            tap(p, SDLK_R);
            check(!p.f.crashed && p.f.grounded && p.viewId() == view, "Redémarrage après collision");
        }
}
static void predictiveCuts() {
    for (auto path : {CityRoute::Paris, CityRoute::Rivoli, CityRoute::Quay, CityRoute::Alpine}) {
        Pilot p(path == CityRoute::Paris || path == CityRoute::Rivoli, 0, true, path == CityRoute::Rivoli,
                true, path == CityRoute::Alpine);
        for (double t : {16.9, 17., 19.9, 20., 21.9, 22., 23., 25.9, 26., 27., 29.99}) {
            p.route(t);
            const V pos = p.f.a.p;
            const auto future = p.upcomingCut();
            check(p.f.flying == t && pos == p.f.a.p, "Préchargement destructif");
            double goal = -1.;
            if (path == CityRoute::Paris && t >= 17. && t < 20.)
                goal = 20.;
            if (path == CityRoute::Quay && t >= 19. && t < 22.)
                goal = 22.;
            if (path == CityRoute::Quay && t >= 23. && t < 26.)
                goal = 26.;
            if (t >= 27. && path != CityRoute::Alpine)
                goal = 0.;
            check(future.has_value() == (goal >= 0.), "Fenêtre de préchargement incorrecte");
            if (future) {
                p.route(goal);
                check(*future == F(p.f.a.p), "Mauvaise position future");
            }
        }
        p.demo = false;
        p.f.flying = 29.;
        check(!p.upcomingCut(), "Saut de démonstration en vol libre");
    }
}
static void blueHourFlight() {
    LaunchSettings s;
    s.engine = LaunchSettings::vulkan;
    s.activity = LaunchSettings::blueHour;
    s.camera = 2;
    s.mode = ACRO;
    s.wind = s.weather = 1;
    s.christmas = 0;
    Pilot p(true, 1, false, false, true, false, true);
    gpu::HudLayout hud;
    hud.rasterize();
    hud.photo = &p.photo;
    auto preview = [&] {
        for (auto size : {F2(960, 540), F2(1024, 768), F2(1920, 1200)}) {
            hud.layout(p.f, int(size.x), int(size.y), p.lighting, p.weather, false, p.paused, true, 60.f,
                       false, true, false);
            check(!hud.vertices.empty() && hud.vertices.size() * sizeof(gpu::HudLayout::Point) <=
                  gpu::Hud::capacity, "Vue photo absente");
            for (auto v : hud.vertices)
                check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= hud.extent.x &&
                      v.position.y <= hud.extent.y, "Mission photo hors écran");
        }
    };
    std::vector<V> reference;
    for (int pass = 0; pass <= 1; ++pass) {
        p.startFree(1, GPS);
        p.configure(s);
        if (!pass) {
            p.photo.start(false);
            p.photo.referenceLens = true;
        } else {
            for (auto k : {SDLK_F12, SDLK_RETURN, SDLK_F4, SDLK_F5, SDLK_C, SDLK_F, SDLK_L, SDLK_N})
                tap(p, k);
            check(!p.photo.request && !p.demo && !p.f.rush.active && p.f.departure == 1 &&
                  p.photo.active() && !p.navigation.enabled, "Déclenchement prématuré");
            preview();
        }
        check(p.f.mode == GPS && !p.f.env.breeze && p.lighting == 2 && !p.weather && p.fov == 46.f,
              "Réglages de L’heure bleue");
        for (int i = 0; i < 2160; ++i) {
            p.advanceSticks(blue::input(p.f), 8);
            check(!p.f.crashed && !p.f.grounded, "Trajectoire photo bloquée");
            if (!pass)
                reference.push_back(p.f.a.p);
            else {
                check(p.f.a.p == reference[i], "Trajectoire photo différente");
                p.photo.mission.sample(p.f, p.eye, p.dir, p.vertical, p.fov, 1.6f);
            }
        }
    }
    preview();
    check(p.photo.mission.ready() && p.photo.mission.score.total() >= 90, "Photo de référence non prête");
    check(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL Gamepad");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "IKAROS Test SDL GPU";
    desc.vendor_id = 0x045e;
    desc.product_id = 0x02ea;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && p.radio.open(id), "Manette de test");
    auto action = [&](SDL_GamepadButton b) {
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    };
    action(SDL_GAMEPAD_BUTTON_SOUTH);
    check(p.photo.request && !p.photo.result, "Déclencheur manette");
    p.photo.request = false;
    tap(p, SDLK_F12);
    check(p.photo.request && !p.photo.result, "Pas de bilan avant écriture");
    p.finishPhoto();
    const auto pos = p.f.a.p;
    p.advance(.125);
    check(p.paused && p.photo.result && p.f.a.p == pos, "Bilan photo en mouvement");
    preview();
    tap(p, SDLK_RETURN);
    check(!p.paused && !p.photo.result && !p.photo.mission.ready() && p.f.a.p == pos, "Nouvelle prise");
    p.finishPhoto();
    action(SDL_GAMEPAD_BUTTON_SOUTH);
    check(!p.paused && !p.photo.result && p.f.a.p == pos, "Reprise photo à la manette");
    p.finishPhoto();
    action(SDL_GAMEPAD_BUTTON_WEST);
    check(!p.paused && !p.photo.result && p.f.grounded, "Redémarrage depuis le bilan");
    tap(p, SDLK_ESCAPE);
    check(p.paused, "Pause photo");
    action(SDL_GAMEPAD_BUTTON_WEST);
    check(!p.paused && !p.quit && p.f.grounded, "Redémarrage à la manette depuis la pause");
    check(SDL_DetachVirtualJoystick(id), "Déconnexion manette photo");
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    check(p.f.grounded && p.f.departure == 1 && p.photo.active(), "Repartir du Trocadéro");
}

static void trainFlight() {
    LaunchSettings s;
    s.engine = LaunchSettings::vulkan;
    s.activity = LaunchSettings::trainFollow;
    s.vkQuality = LaunchSettings::Extreme110;
    s.camera = 2;
    s.wind = s.weather = 1;
    s.christmas = 0;
    Pilot p(true, train::site, false, false, true, false, true);
    gpu::HudLayout hud;
    hud.rasterize();
    auto preview = [&](Pilot &p) {
        hud.follow = &p.follow;
        for (auto size : {F2(960, 540), F2(1024, 768), F2(1920, 1200)}) {
            hud.layout(p.f, int(size.x), int(size.y), p.lighting, p.weather, false, p.paused, true, 60.f,
                       false, true, false);
            check(!hud.vertices.empty() && hud.vertices.size() * sizeof(gpu::HudLayout::Point) <=
                  gpu::Hud::capacity, "Vue train absente");
            for (auto v : hud.vertices)
                check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= hud.extent.x &&
                      v.position.y <= hud.extent.y, "Mission train hors écran");
        }
    };
    check(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation manette train");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "IKAROS Test Saint-Lazare";
    desc.vendor_id = 0x045e;
    desc.product_id = 0x02ea;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && p.radio.open(id), "Manette train");
    auto action = [&](SDL_GamepadButton b) {
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    };
    std::vector<Pose> poses;
    for (int pass = 0; pass <= 1; ++pass) {
        p.configure(s);
        p.follow.reference = !pass;
        const auto start = p.f.a.p;
        p.advance(.125);
        p.advanceSticks({}, 8);
        p.followFrame(1.6f);
        check(p.follow.waiting && p.f.flying == 0. && p.f.a.p == start && p.f.mode == SPORT &&
                  !p.f.grounded && p.f.liveTraffic && !p.weather && p.lighting == 1 && p.fov == 60 &&
                  !p.navigation.enabled && !p.photo.active(), "Attente du départ train");
        if (pass) {
            check(p.follow.mission.visible, "Cabine invisible");
            preview(p);
            for (auto k : {SDLK_M, SDLK_F4, SDLK_F5, SDLK_C, SDLK_F, SDLK_L, SDLK_N})
                tap(p, k);
            action(SDL_GAMEPAD_BUTTON_SOUTH);
        } else
            tap(p, SDLK_RETURN);
        check(!p.follow.waiting && !p.paused && p.f.mode == SPORT, "Départ train impossible");
        for (int i = 0; i < train::frames; ++i) {
            p.advanceSticks(train::input(p.f), 8);
            p.followFrame(1.6f);
            check(!p.f.crashed && !p.f.grounded, "Trajectoire train bloquée");
            if (!pass)
                poses.push_back(p.f.a);
            else {
                check(p.f.a.p == poses[i].p && p.f.a.q == poses[i].q, "Pose train différente");
                if (i == 643) {
                    preview(p);
                    action(SDL_GAMEPAD_BUTTON_START);
                    preview(p);
                    const auto t = p.f.streetTime();
                    p.advance(.125);
                    p.followFrame(1.6f);
                    check(p.paused && p.f.streetTime() == t, "Horloge train en pause");
                    action(SDL_GAMEPAD_BUTTON_START);
                }
            }
        }
    }
    const auto &m = p.follow.mission;
    check(p.paused && m.done && m.tracked >= 24.9 && m.score.total() >= 90, "Bilan train");
    preview(p);
    action(SDL_GAMEPAD_BUTTON_WEST);
    check(p.follow.waiting && !m.done && !p.paused && !p.quit && m.score.total() == 0 &&
          p.f.flying == 0, "Relance train");
    action(SDL_GAMEPAD_BUTTON_START);
    action(SDL_GAMEPAD_BUTTON_EAST);
    check(p.quit, "Retour au lanceur");
    // Enter the direct M2 challenge, with no saved launcher settings.
    Pilot m2(true, train::site, false, false, true, false, true);
    m2.startLastTrain();
    m2.followFrame(1.6f);
    const auto &last = m2.follow.mission;
    const auto start = m2.f.a.p;
    check(m2.follow.waiting && last.elevated && last.visible && !last.elapsed && m2.f.mode == SPORT &&
              m2.lighting == 2 && m2.traffic && !m2.weather && m2.fov == 60, "Départ M2");
    preview(m2);
    tap(m2, SDLK_RETURN);
    for (int i = 0; i < 5400 && !last.done; ++i) {
        m2.advanceSticks(train::elevatedInput(m2.f), 8);
        m2.followFrame(1.6f);
        if (i == 2180) {
            check(last.visible && m2.f.flying > train::duration, "Arrêt prématuré à Saint-Lazare");
            preview(m2);
            tap(m2, SDLK_ESCAPE);
            const auto time = m2.f.streetTime();
            m2.advanceSticks({}, 8);
            check(m2.paused && m2.f.streetTime() == time, "Pause M2");
            tap(m2, SDLK_ESCAPE);
        }
    }
    check(m2.paused && last.done && !last.interrupted() && last.tracked > 83. && last.score.total() >= 90,
          "Arrivée à La Chapelle");
    const auto atRest = m2.f.a.p;
    const auto score = last.score.total();
    const auto elapsed = m2.f.flying;
    const auto observed = last.tracked;
    {
        NavigationProfile profile;
        check(m2.follow.finish(true) && m2.follow.improved && m2.follow.reviewable() &&
                  m2.follow.reward.first && passport::load().lastTrain.score == score,
              "Le vol M2 complet doit produire une médaille et une relecture");
        check(!m2.follow.finish(true), "Double récompense M2");
        preview(m2);
        // Review the saved poses, not the live player's RAM copy.
        m2.follow.best = passport::LastTrain::load();
        tap(m2, SDLK_SPACE);
        check(m2.follow.reviewing && !m2.paused && m2.renderFlight().a.p == start &&
                  m2.f.a.p == atRest && !m2.external(), "Début de relecture M2");
        for (int i = 0; i < 4; ++i)
            tap(m2, SDLK_RIGHT);
        for (int i = 0; i < 120; ++i)
            m2.advance(1. / 60.);
        m2.followFrame(1.6f);
        check(std::abs(m2.sceneTime() - m2.f.streetOffset - 22.) < 1.e-8 &&
                  glm::distance(m2.renderFlight().a.p, m2.follow.best.frames[660].p) < 1.e-7 &&
                  m2.f.a.p == atRest && m2.f.flying == elapsed && last.score.total() == score &&
                  last.tracked == observed, "La relecture ne doit pas repiloter le vol ni modifier la note");
        preview(m2);
        tap(m2, SDLK_P);
        m2.advance(.12);
        check(m2.paused && std::abs(m2.follow.cursor - 22.) < 1.e-8, "Pause de relecture M2");
        tap(m2, SDLK_LEFT);
        check(m2.paused && std::abs(m2.follow.cursor - 17.) < 1.e-8, "Rebobinage M2");
        tap(m2, SDLK_ESCAPE);
        check(!m2.follow.reviewing && m2.paused && m2.renderFlight().a.p == atRest, "Retour au bilan M2");
        check(m2.radio.open(id), "Manette virtuelle M2");
        auto pad = [&](SDL_GamepadButton b) {
            SDL_Event e{};
            e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            e.gbutton.which = id;
            e.gbutton.button = b;
            m2.event(e);
        };
        pad(SDL_GAMEPAD_BUTTON_NORTH);
        pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        pad(SDL_GAMEPAD_BUTTON_START);
        check(m2.follow.reviewing && m2.paused && m2.follow.cursor == 5., "Relecture M2 à la manette");
        pad(SDL_GAMEPAD_BUTTON_SOUTH);
        pad(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        check(!m2.paused && m2.follow.cursor == 0., "Retour au départ du film M2 à la manette");
        pad(SDL_GAMEPAD_BUTTON_EAST);
        check(!m2.follow.reviewing && m2.paused && !m2.quit && last.done, "Retour au bilan à la manette");
        pad(SDL_GAMEPAD_BUTTON_WEST);
        check(m2.follow.reviewable() && !m2.follow.improved && !m2.follow.reward.active() &&
                  m2.follow.current.frames.size() == 1, "Nouveau départ avec record conservé");
        preview(m2);
        tap(m2, SDLK_SPACE);
        for (int i = 0; i < 440; ++i)
            m2.advance(.2);
        check(!m2.follow.reviewing && !m2.paused && m2.follow.waiting && m2.f.a.p == start &&
                  m2.f.flying == 0., "Retour automatique au départ M2");
        pad(SDL_GAMEPAD_BUTTON_SOUTH);
        check(!m2.follow.waiting && !m2.follow.finish(true), "Départ et abandon sans crédit M2");
        pad(SDL_GAMEPAD_BUTTON_NORTH);
        check(!m2.follow.reviewing, "Pas de relecture pendant un vol M2");
        m2.advanceSticks({}, 8);
        m2.f.crashed = true;
        m2.followFrame(1.6f);
        check(last.interrupted() && !m2.follow.finish(true) && passport::readLastTrain().score == score,
              "Record préservé après collision");
    }
    s.activity = LaunchSettings::lastTrain;
    s.christmas = 1;
    m2.configure(s);
    check(m2.follow.waiting && m2.follow.launched && m2.follow.mission.elevated && m2.traffic &&
              m2.f.mode == SPORT && m2.fov == 60 && m2.lighting == 2 && !m2.christmas && !m2.weather &&
              m2.f.a.p == start && !m2.navigation.enabled, "Départ M2 depuis le lanceur");
    tap(m2, SDLK_R);
    check(m2.follow.waiting && last.elevated && !last.done && !last.score.total() && m2.f.a.p == start, "Relance M2");
    tap(m2, SDLK_ESCAPE);
    tap(m2, SDLK_B);
    check(m2.quit, "Sortie M2");
    check(SDL_DetachVirtualJoystick(id), "Déconnexion manette train");
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

static void charonneFlight() {
    Pilot p(true, 0, false, false, true, false, true);
    for (int site : {1, 2, 3}) {
        p.startCharonne(site);
        check(p.streetPlan && p.f.mode == GPS && !p.f.crashed, "Charonne GPS departure");
        auto start = p.f.a.p;
        check(glm::length(start - p.navigation.customHome.value()) < .01, "Charonne custom home");
        if (site == 2) {
            check(p.downView && p.dir.y < -.999f && std::abs(start.z - 354.47) < .01, "Garden camera");
            tap(p, SDLK_V);
            check(!p.downView, "Return to FPV from the garden");
        }
        p.f.env.breeze = false;
        for (int i = 0; i < int(2. / step) && !p.f.crashed; ++i)
            p.f.tick(Sticks{0, 0, 0, .49});
        check(!p.f.crashed && glm::length(start - p.f.a.p) > 1., "Charonne clear flight");
        tap(p, SDLK_R);
        check(glm::length(start - p.f.a.p) < .02 && p.downView == (site == 2), "Charonne reset");
    }
}
static void streetFlight() {
    auto s = street_route::settings();
    s.destination = nav::search("Rue de Rivoli", 1).front();
    s.mode = ACRO;
    Pilot p(true, 0, false, false, true, false, true);
    std::vector<Pose> poses;
    gpu::HudLayout hud;
    hud.rasterize();
    auto preview = [&]() {
        hud.navigation = &p.navigation;
        hud.streetName = p.streetPlan->label.c_str();
        for (auto size : {F2(960, 540), F2(1920, 1200)}) {
            hud.layout(p.f, int(size.x), int(size.y), p.lighting, p.weather, false, p.paused, true, 60.f,
                       false, true, false);
            check(!hud.vertices.empty() && hud.vertices.size() * sizeof(gpu::HudLayout::Point) <=
                      gpu::Hud::capacity, "Vue rue absente");
        }
    };
    for (int pass = 0; pass <= 1; ++pass) {
        p.configure(s);
        const auto origin = p.f.a;
        check(p.streetPlan && p.navigation.customHome && p.navigation.homePosition(p.f) == origin.p &&
                  p.navigation.destination == s.destination && p.f.mode == GPS && !p.f.grounded &&
                  p.f.liveTraffic && p.f.freeFly && p.f.flying == 0., "Départ rue Montorgueil");
        check(glm::distance(origin.p, V(4176.8, 11.716, -833.)) < .1, "Altitude au-dessus du sol");
        p.navigation.enabled = pass != 0;
        for (int i = 0; i < street_route::frames; ++i) {
            p.advanceSticks(street_route::input(i), 8);
            check(!p.f.crashed && !p.f.grounded, "Collision sur le trajet GPS");
            if (!pass)
                poses.push_back(p.f.a);
            else {
                check(p.f.a.p == poses[i].p && p.f.a.q == poses[i].q, "Pose différente avec carte");
                if (i == 719) {
                    check(horiz(p.f.a.p - origin.p) > 15., "Trajet en rue trop court");
                    tap(p, SDLK_M);
                    tap(p, SDLK_HOME);
                    preview();
                    check(p.navigation.returning && p.navigation.homePosition(p.f) == origin.p && p.paused,
                          "La carte doit pointer vers la rue de départ");
                    tap(p, SDLK_M);
                    check(!p.paused && p.f.a.p == poses[i].p, "Position en sortie de carte");
                }
            }
        }
        check(horiz(p.f.a.p - origin.p) < 2. && p.f.a.p.y > origin.p.y + 1., "Montée et retour GPS");
        tap(p, SDLK_R);
        check(p.f.a.p == origin.p && p.f.a.q == origin.q && !p.f.grounded && p.f.flying == 0. &&
                  p.navigation.destination == s.destination, "Reprise du vol dans la rue");
        if (pass) {
            tap(p, SDLK_F4);
            check(p.f.rush.active && !p.navigation.customHome, "Passage en défi");
            tap(p, SDLK_F4);
            check(!p.f.rush.active && p.f.a.p == origin.p && p.navigation.customHome, "Retour du défi");
        }
    }
    s.streetX += 20000;
    bool refused = false;
    try {
        p.configure(s);
    } catch (const std::runtime_error &) {
        refused = true;
    }
    check(refused, "Plan de vol déplacé sans validation");
    s.streetId = -1;
    p.startFree(1, GPS);
    p.configure(s);
    check(!p.streetPlan && !p.navigation.customHome && p.f.grounded, "Retour au site standard");
}

static void mysteryFlight() {
    Pilot p(true, 1, false, false, true, false, true);
    auto s = street_route::settings();
    s.activity = LaunchSettings::parisMystery;
    auto &session = p.mysteryGame;
    auto &m = session.mission;
    auto sample = [&] { m.sample(p.f, p.eye, p.dir, p.vertical, p.fov, 1.6f); };
    check(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL Gamepad");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "IKAROS Test SDL GPU";
    desc.vendor_id = 0x045e;
    desc.product_id = 0x02ea;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && p.radio.open(id), "Manette de test");
    auto action = [&](SDL_GamepadButton b) {
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    };
    auto sportChord = [&] {
        auto *js = SDL_GetGamepadJoystick(p.radio.dev);
        check(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true), "L1 appuyé");
        SDL_UpdateJoysticks();
        action(SDL_GAMEPAD_BUTTON_DPAD_UP);
        check(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false), "L1 relâché");
        SDL_UpdateJoysticks();
    };
    struct View : gpu::HudLayout {
        bool reminder = false;
        void label(std::string_view text, float, float, float, glm::vec4, int, float = 0.f) {
            reminder |= text.starts_with(tr("GPS conseillé", "GPS suggested"));
        }
    };
    auto reminder = [&] {
        View view;
        gpu::mysteryHud(view, p.f, session, p.paused, true, false, 982, 660, false, 0);
        return view.reminder;
    };
    for (int i = 0; i < session.count; ++i) {
        const auto &place = mystery::places[i];
        s.mysteryId = i;
        s.mysteryLevel = 2;
        p.configure(s);
        check(p.f.grounded && p.f.departure == unsigned(place.site) && !p.paused && p.f.mode == GPS &&
              !p.navigation.enabled && p.f.liveTraffic && p.hud && session.active() && m.id == i &&
              m.effectiveLevel() == 2 && !p.photo.active(), "Départ Mystère");
        tap(p, SDLK_B);
        check(p.f.mode == SPORT && !reminder(), "Sport au départ");
        action(SDL_GAMEPAD_BUTTON_EAST);
        action(SDL_GAMEPAD_BUTTON_DPAD_UP);
        check(!p.quit && p.f.mode == SPORT, "Changement de mode sans combinaison");
        sportChord();
        check(p.f.mode == GPS, "Retour GPS à la manette");
        tap(p, SDLK_F12);
        check(!session.request, "Déclenchement prématuré");
        // Keyboard shortcuts must still work while the virtual gamepad is attached.
        if (i % 2) {
            tap(p, SDLK_I);
            tap(p, SDLK_R);
        } else {
            action(SDL_GAMEPAD_BUTTON_NORTH);
            action(SDL_GAMEPAD_BUTTON_WEST);
        }
        check(m.effectiveLevel() == 1, "Indice effacé au redémarrage");
        auto &f = p.f;
        f.a.p = place.eye;
        const V v = place.target - place.eye;
        f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z), up);
        f.grounded = false;
        f.started = f.unlimited = true;
        f.resting = Site::None;
        f.select(GPS);
        f.a.rpm = f.c.maxRPM * std::sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
        f.rpm.fill(f.a.rpm);
        sportChord();
        for (double gap : {35., 25.1, 24.9, 26., 20.}) {
            f.a.p = place.eye + up * (std::max(12., 1.5 * place.radius) + gap);
            p.advanceSticks({}, 0);
            sample();
            check(reminder() == (gap <= 25.) && f.mode == SPORT, "Seuil du rappel GPS");
        }
        m.gap = 25.; // Check the inclusive boundary without camera float rounding.
        check(reminder(), "Rappel à 25 m");
        m.hints = 0;
        check(!reminder(), "Position révélée en Photographe");
        m.hint();
        f.a.p = place.eye;
        p.advanceSticks({}, 8);
        sample();
        check(m.ready() && m.score.stability == 0 && reminder() && f.mode == SPORT,
              "Déclenchement immédiat en Sport");
        tap(p, SDLK_B);
        check(f.mode == GPS && !reminder() && m.ready(), "Retour GPS au clavier");
        if (i == 14) {
            sportChord();
            tap(p, SDLK_F12);
            tap(p, SDLK_B);
            check(session.request && f.mode == SPORT, "Mode modifié pendant la prise");
            p.finishPhoto();
            sportChord();
            check(session.credited() && !p.quit && f.mode == SPORT, "Bilan Sport");
            tap(p, SDLK_RETURN);
            check(f.mode == SPORT, "Mode perdu après le bilan");
            tap(p, SDLK_B);
            f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z) + glm::radians(180.), up);
            p.advanceSticks({}, 0);
            sample();
            action(SDL_GAMEPAD_BUTTON_SOUTH);
            check(!m.ready() && session.request, "Off-target shutter blocked");
            p.finishPhoto();
            check(session.result && !session.credited(), "Off-target photo awarded progress");
            tap(p, SDLK_N);
            action(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
            check(p.paused && session.suggested < 0 && m.id == 14, "Échec traité comme une découverte");
            tap(p, SDLK_RETURN);
            f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z), up);
            p.advanceSticks({}, 0);
            sample();
        }
        for (int j = 0; j < 125; ++j) {
            p.advanceSticks({}, 8);
            sample();
        }
        check(m.ready() && m.score.total() >= 85, "Pose indisponible");
        tap(p, SDLK_ESCAPE);
        tap(p, SDLK_RETURN);
        sportChord();
        check(!session.request && p.paused && !p.quit && f.mode == GPS, "Action en pause");
        tap(p, SDLK_ESCAPE);
        if (i % 3 == 0)
            tap(p, SDLK_RETURN);
        else if (i % 3 == 1)
            tap(p, SDLK_F12);
        else
            action(SDL_GAMEPAD_BUTTON_SOUTH);
        check(session.request && !session.result, "Déclenchement clavier ou manette");
        p.finishPhoto();
        check(session.result && p.paused && !session.request, "Bilan");
        if (i % 2)
            tap(p, SDLK_RETURN);
        else
            action(SDL_GAMEPAD_BUTTON_SOUTH);
        check(!p.paused && !m.ready() && !session.result && m.hints == 1, "Nouvelle prise");

        // A successful save updates the journal in record(). Keep this input test profile-free.
        session.visited.fill(false);
        session.visited[i] = true;
        tap(p, SDLK_B);
        sample();
        tap(p, SDLK_RETURN);
        tap(p, SDLK_M);
        check(session.request && !session.browsing(), "Carnet ouvert pendant la prise");
        p.finishPhoto();
        const int next = (i + 1) % session.count;
        check(session.credited() && session.suggested == next, "Ordre du carnet sans guidage");
        const auto pos = f.a.p, speed = f.a.v;
        const auto rotation = f.a.q;
        const auto time = f.flying;
        const auto score = m.score.total();
        action(SDL_GAMEPAD_BUTTON_LEFT_STICK);
        check(session.cursor == next && p.paused, "Carte proposée au bilan");
        action(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(session.cursor == (next + 1) % session.count, "Défilement à la manette");
        action(SDL_GAMEPAD_BUTTON_EAST);
        check(p.paused && !p.quit && session.credited() && !session.browsing() && m.score.total() == score,
              "Annuler doit rétablir le bilan");
        if (i % 2)
            tap(p, SDLK_N);
        else
            action(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        check(!p.paused && m.id == next && !m.hints && m.level == 2 && !session.result &&
                  !session.request && !m.ready() && m.score.total() == 0 && m.stable == 0.,
              "Enchaînement des missions");
        F eye, dir, top;
        float fov;
        mystery::aim(f, next, eye, dir, top, fov);
        check(p.dir == dir && p.eye == eye && p.vertical == top && f.mode == SPORT && f.a.p == pos &&
                  f.a.v == speed && f.a.q == rotation && f.flying == time, "Vol réinitialisé entre deux lieux");
        tap(p, SDLK_M);
        tap(p, SDLK_LEFT);
        p.advance(.1);
        check(p.paused && session.cursor == i && f.flying == time && f.a.p == pos, "Carnet sans pause");
        action(SDL_GAMEPAD_BUTTON_SOUTH);
        check(!p.paused && m.id == i && m.hints == 1 && session.progress() == 1 && !session.request,
              "Indice ou progression perdu en revenant sur une carte");
        tap(p, SDLK_P);
        tap(p, SDLK_M);
        tap(p, SDLK_RIGHT);
        tap(p, SDLK_ESCAPE);
        check(p.paused && !session.browsing() && m.id == i, "Annuler doit rétablir la pause");
        tap(p, SDLK_P);
        tap(p, SDLK_M);
        tap(p, SDLK_ESCAPE);
        check(!p.paused && m.id == i && !session.browsing(), "Retour en vol depuis le carnet");
    }
    s.mysteryStreet = 1;
    p.configure(s);
    check(p.streetPlan && p.navigation.customHome && !p.f.grounded && session.active(), "Ma rue et énigme");
    const auto home = p.f.a.p;
    sportChord();
    check(p.f.mode == SPORT, "Sport depuis ma rue");
    tap(p, SDLK_M);
    action(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    tap(p, SDLK_RETURN);
    check(m.id == session.count - 2 && !p.paused && p.f.mode == SPORT && p.f.a.p == home &&
              p.navigation.customHome == home, "Origine personnalisée perdue");
    tap(p, SDLK_I);
    tap(p, SDLK_R);
    check(p.f.a.p == home && m.hints == 1 && session.active() && p.f.mode == GPS, "Retour à ma rue");
    action(SDL_GAMEPAD_BUTTON_START);
    action(SDL_GAMEPAD_BUTTON_EAST);
    check(p.quit, "Retour carnet");
    check(SDL_DetachVirtualJoystick(id), "Déconnexion manette mystère");
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

int main() {
    for (int map : {0, 1, 2}) {
        LaunchSettings settings;
        settings.map = map;
        settings.normalize();
        for (int t = 0; t <= 360; ++t) {
            check(worldForecast(map == 0, map == 2, settings.weather, t) == F2(0), "Ciel dégagé en vol libre");
            check(worldForecast(map == 0, map == 2, settings.weather, 6. * t) == F2(0), "Ciel dégagé en démo");
        }
    }
    contactWindow();
    trialSight();
    predictiveCuts();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    blueHourFlight();
    trainFlight();
    charonneFlight();
    streetFlight();
    mysteryFlight();
    alpineFlight();
    configuredFlight();
    freeNavigation();
    fpvPhysics();
    cameraViews();
    streetDepartures();
    lyonForecourt();
    gambetta();
    lachaise();
    barbes();
    clignancourt();
    joffrin();
    cameraObstacles();
    route(true, true);
    route(true, false);
    route(false, false);
    trafficClock();
    movingObstacles();
    collision(true);
    collision(false);
    collision(false, true);
    manual(false);
    manual(true);
    SDL_Quit();
    std::cout
        << "4 caméras • 4 parcours, départs, matrices, commandes et manette virtuelle vérifiés sur CPU\n";
}
