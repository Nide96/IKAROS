#include "screens.hpp"
#include "traffic_fixture.hpp"
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void trajectory(const Impact &hit) {
    require(hit.valid(), "Trajectoire absente");
    double speed = glm::length(hit.poses.front().v), rpm = hit.poses.front().rpm;
    for (auto &p : hit.poses) {
        require(std::isfinite(glm::length(p.p) + glm::length(p.v)) && abs(glm::length(p.q) - 1) < 1.e-7,
                "Pose instable");
        require(p.rpm >= 0 && p.rpm <= rpm && glm::length(p.v) < speed + 15., "Énergie ou régime divergent");
        rpm = p.rpm;
    }
}
void city() {
    // Same approach used for the rendered comparison on the west face of the hotel.
    Flight f;
    f.launchParis();
    f.grounded = false;
    f.started = true;
    f.unlimited = true;
    f.env.breeze = false;
    V dir = glm::normalize(V(56.5, 0., 39.2));
    f.a.p = V(-463., 15.2, 793.) - 50. * dir;
    f.a.v = dir * 15.;
    f.a.q = glm::angleAxis(atan2(-dir.x, -dir.z), up);
    f.rpm.fill(13400.);
    f.select(SPORT);
    Log log;
    for (int i = 0; i < 3 * 480 && !f.crashed; i++) {
        Sticks u{0, 0, 0, 1.};
        f.tick(u);
        log.push(f, u);
    }
    require(f.cause == "Impact urbain" && glm::dot(dir, f.impactNormal) < -.98 && f.impactRpm > 10000,
            "Face du Novotel ou régime d’entrée");
    auto &hit = log.impact;
    trajectory(hit);
    require(!hit.water.valid() && hit.intensity > .95 && glm::dot(hit.at(.08).v, hit.normal) > 2. &&
                hit.at(.4).rpm < 100 && hit.at(.6).p.y < f.a.p.y - 1.,
            "Rupture du vol et chute sur la dalle");
    require(hit.at(1.45).p.y > 11.74 && hit.at(1.45).p.y < 11.9 && glm::length(hit.poses.back().v) < .3,
            "Atterrissage sur la dalle");
    for (auto &p : hit.poses)
        require(glm::dot(hit.normal, p.p - f.a.p) > -.01, "Drone derrière la façade");
    for (int cam : {0, 1, 2, 3, 4}) {
        Camera eye;
        for (double time : {0., .1, .55, .95, 1.44}) {
            eye.aim(hit.at(time), float(time), 1.6f, false, cam, {}, {}, true, SPORT, true, true,
                    {&hit, time});
            require(std::isfinite(glm::length(eye.eye) + glm::length(eye.dir) + glm::length(eye.vp[1])) &&
                        glm::length(eye.dir) > .99,
                    "Caméra de collision invalide");
        }
    }
    f.reset();
    f.launchPerth();
    f.grounded = false;
    auto roof = perthMap().below({24.862, 400, -153.873}, 500.);
    f.a.p = roof.point + .2 * up;
    f.a.v = {15, -4, 0};
    for (int k = 0; k < 50 && !f.crashed; ++k) {
        V old = f.a.p;
        f.a.p += f.a.v * step;
        f.contact(old);
    }
    Impact edge;
    edge.start(f);
    trajectory(edge);
    for (size_t i = 1; i < edge.poses.size(); ++i)
        require(glm::distance(edge.poses[i].p, edge.poses[i - 1].p) < .055, "Saut de position au rebond");
}
void drop(Session &s) {
    s.reset(true);
    s.f.grounded = false;
    s.f.started = true;
    s.f.env.breeze = false;
    s.f.a.p = start + 1.6 * up;
    s.f.a.v = {2, -7, 0};
    s.f.rpm.fill(9500);
    s.f.select(ACRO);
    s.u.gas = -1;
    for (int i = 0; i < 60 && s.page == Page::Fly; ++i)
        s.tick(1. / 60., false);
    require(s.page == Page::Impact && s.collision() && !s.immersion() && s.saved, "Animation avant bilan");
}
void streetCrash() {
    Session s;
    s.reset(true, false, -1, true, false);
    auto &f = s.f;
    const auto &map = perthMap(false);
    V position(perthTestCar(.5).position);
    f.a.p = map.below(position, 2.).point + foot * up;
    f.started = true;
    f.flying = .01;
    s.log.push(f, {}, true);
    f.flying = .02;
    s.log.push(f, {}, true);
    for (int i = 0; i < 60 && !f.crashed; ++i)
        s.tick(1. / 60., false);
    require(s.page == Page::Impact && s.collision() && !f.grounded && s.saved,
            "Choc à l’arrêt présenté comme un posé réussi");
    require(s.log.frames.back().streetOffset == f.streetOffset && s.log.frames.size() == 2,
            "Horloge du choc à l’arrêt perdue");
    require(s.log.impact.obstacleVelocity == f.impactVelocity && s.log.impact.intensity > .1,
            "Impulsion absente");
}
void playback() {
    Session s;
    drop(s);
    auto n = s.log.frames.size();
    auto flight = s.f.flying, draw = s.f.mah;
    auto health = s.f.health;
    require(s.f.a.rpm == 0 && s.collision().pose().rpm == s.f.impactRpm && s.sound.impactTime >= 0,
            "Arrêt des moteurs et inertie");
    s.tick(.14, false);
    auto p = s.collision().pose().p;
    require(p.y > start.y + foot + .07, "Rebond sur le ponton");
    s.key(SDLK_O);
    s.tick(3., false);
    require(s.page == Page::Photo && s.collision().pose().p == p && s.sound.impactTime < 0, "Arrêt en photo");
    s.key(SDLK_ESCAPE);
    s.tick(1.4, false);
    require(s.page == Page::Result && s.log.frames.size() == n && s.f.flying == flight && s.f.mah == draw &&
                s.f.health == health,
            "Dégâts ou mesures comptés deux fois");
    auto files = listLogs();
    Log loaded;
    require(!files.empty() && readLog(files.front(), loaded) && loaded.impact.valid(), "Relecture disque");
    auto old = files.front();
    old.impactRpm = -1;
    Log prev;
    require(readLog(old, prev) && prev.replayLength() == prev.duration(), "Compatibilité des anciens vols");
    loaded.play = loaded.duration() + .14;
    require(glm::distance(loaded.at(Flight{}).a.p, p) < 1.e-5, "Trajectoire relue différente");
    s.key(SDLK_J);
    s.key(SDLK_P);
    s.playback().play = s.playback().duration();
    s.rate = .25;
    s.tick(.56, false);
    require(s.collision() && glm::distance(s.collision().pose().p, p) < 1.e-8, "Ralenti");
    s.key(SDLK_SPACE);
    s.tick(.1, false);
    require(s.sound.impactTime < 0, "Son de choc en pause");
    s.key(SDLK_LEFT);
    require(!s.collision(), "Retour avant l’impact");
    drop(s);
    s.key(SDLK_BACKSPACE);
    require(s.page == Page::Pause && !s.log.impact.valid() && !s.f.crashed && s.log.assisted, "Reprise");
    drop(s);
    s.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    require(s.page == Page::Result, "Accès direct au bilan");
    drop(s);
    s.padKey(SDL_GAMEPAD_BUTTON_WEST);
    require(s.page == Page::Fly && !s.f.crashed && !s.collision() && !s.log.impact.valid(),
            "Redémarrage manette");
}
void automaticReview() {
    Session s;
    s.autoReviewEnabled = true;
    drop(s);
    auto duration = s.log.duration();
    const auto camera = s.camera;
    const auto n = s.log.frames.size();
    s.tick(2., false);
    require(s.page == Page::Replay && s.reviewingIncident && s.log.play == 0 &&
                duration < 5 && !s.incident.advice.empty(), "Relecture d'une chute courte");
    s.tick(duration + .05, false);
    require(s.page == Page::Result && !s.reviewingIncident && s.camera == camera &&
                s.log.frames.size() == n && s.f.crashed, "Retour de relecture sans modifier le vol");
    s.key(SDLK_P);
    require(s.page == Page::Replay && !s.reviewingIncident && s.log.play == 0, "Relecture manuelle");
    s.key(SDLK_ESCAPE);
    drop(s);
    s.key(SDLK_SPACE);
    require(s.page == Page::Result, "Pas de relecture imposée après avoir passé le choc");
    s.reset(true);
    s.f.grounded = false;
    s.f.started = true;
    for (int i = 0; i <= 70; ++i) {
        s.f.flying = .1 * i;
        s.log.push(s.f, {}, true);
    }
    s.f.drillMiss = true;
    s.f.cause = "Porte manquée";
    s.finishFlight();
    require(s.reviewingIncident && s.log.play == 2, "Fenêtre des cinq dernières secondes");
    s.key(SDLK_LEFT);
    require(s.log.play == 2 && s.rate == 0., "Limite du retour automatique");
    s.padKey(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    s.tick(.2, false);
    require(s.log.play == 2.25 && s.rate == 0., "Arrêt après avance de 250 ms");
    for (int i = 0; i < 21; ++i)
        s.key(SDLK_RIGHT);
    s.tick(.2, false);
    require(s.reviewingIncident && s.log.play == 7. && s.rate == 0., "Arrêt sur la dernière image");
    s.padKey(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    s.padKey(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    require(s.log.play == 6.75 && s.rate == 1., "Reprise à la manette");
    s.radioDisconnected();
    s.tick(.2, false);
    require(s.reviewingIncident && s.rate == 0. && s.log.play == 6.75, "Déconnexion pendant la relecture");
    s.key(SDLK_DOWN);
    require(s.rate == 1., "Reprise au clavier après déconnexion");
    s.padKey(SDL_GAMEPAD_BUTTON_NORTH);
    require(s.page == Page::Result && !s.reviewingIncident, "Passer à la manette");
    s.key(SDLK_SPACE);
    require(s.page == Page::Replay && s.reviewingIncident && s.log.play == 2, "Revoir le dernier incident");
    s.key(SDLK_ESCAPE);
    drop(s);
    s.tick(2., false);
    s.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    require(s.page == Page::Fly && !s.reviewingIncident && !s.f.crashed, "Nouvel essai direct");
}
void terrain() {
    Flight f;
    f.a.p = stations[0] + V(1.74, 4.865, 0);
    f.a.v = -4. * up;
    for (int i = 0; i < 50 && !f.crashed; i++) {
        V before = f.a.p;
        f.a.p += step * f.a.v;
        f.contact(before);
    }
    Impact roof;
    roof.start(f);
    trajectory(roof);
    for (size_t i = 1; i < roof.poses.size(); i++)
        require(!cabinContact(roof.poses[i].p), "Traversée du chalet");
    f.reset();
    f.a.p = {-.2, 1.02, -60};
    f.a.v = {10., -1., 0.};
    f.a.rpm = 12000;
    Log log;
    log.push(f, {}, true);
    f.a.p += .02 * f.a.v;
    f.flying = .02;
    f.solidHit("Ponton", -right);
    log.push(f, {}, true);
    require(log.impact.water.valid() && log.impact.waterAt < .6, "Choc suivi d’une immersion");
    for (int view : {0, 2, 3}) {
        auto cameraAt = [&](double offset) {
            log.play = log.duration() + log.impact.waterAt + offset;
            Camera camera;
            camera.aim(log.at(f).a, float(log.play), 1.6f, false, view, {}, log.immersion(), false, SPORT,
                       false, false, log.collision());
            return camera;
        };
        auto before = cameraAt(-.001), after = cameraAt(.001);
        require(glm::distance(before.eye, after.eye) < .04 && glm::dot(before.dir, after.dir) > .99 &&
                    abs(before.fov - after.fov) < .2f,
                "Saut de caméra à l’immersion");
    }
    log.play = log.duration() + log.impact.waterAt - .01;
    require(log.collision() && !log.immersion(), "Phase aérienne du rebond");
    log.play += .12;
    require(!log.collision() && log.immersion() && log.at(f).a.p.y < 0, "Passage unique dans l’eau");
    require(log.save(f, Training{}, true), "Enregistrement du double contact");
    Log loaded;
    auto logs = listLogs();
    require(!logs.empty() && readLog(logs.front(), loaded) &&
                abs(loaded.replayLength() - log.replayLength()) < 1.e-6,
            "Durée relue du double contact");
    loaded.play = log.play;
    require(loaded.immersion() && glm::distance(loaded.at(f).a.p, log.at(f).a.p) < 1.e-6,
            "Immersion secondaire perdue sur disque");
    f.reset();
    f.a.p = {970., 100., -60.};
    f.contact(f.a.p);
    require(f.crashed && f.impactRpm < 0, "Animation à la limite du secteur");
    f.reset();
    f.a.p = start + .078 * up;
    f.a.v = -up;
    f.grounded = false;
    f.contact(f.a.p + .01 * up);
    require(f.grounded && !f.crashed && f.impactRpm < 0, "Atterrissage normal");
}
} // namespace
int main(int argc, char **argv) {
    city();
    std::filesystem::path work = argc > 1 ? argv[1] : ".work/impact-test";
    std::filesystem::create_directories(work);
    std::filesystem::current_path(work);
    std::filesystem::create_directories("runs");
    terrain();
    playback();
    automaticReview();
    streetCrash();
    std::cout << "Contacts solides, rebond, immersion secondaire, caméra, photo, reprise et relecture OK\n";
}
