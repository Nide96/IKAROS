#include "screens.hpp"
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

Flight takeoff(int rig, Mode mode) {
    Flight f;
    f.c = preset({}, rig);
    f.env.breeze = false;
    f.freeFly = true;
    f.select(mode);
    for (int i = 0; i < 7 * 480; ++i)
        f.tick({i < 3 * 480 ? 1. : 0.});
    require(!f.grounded && !f.crashed && abs(f.a.v.y) < .1, "Décollage puis stationnaire");
    return f;
}

double brake(Flight f, bool gps, bool keyboard = false) {
    V entry = f.a.p, speed = f.a.v;
    if (gps)
        f.select(GPS);
    require(f.a.v == speed && f.a.p == entry, "La bascule conserve la vitesse et la position");
    double farthest = 0, time = 0;
    for (int i = 0; i < 6 * 480; ++i) {
        double residual = keyboard ? exp(-11. * i * step) : 0.;
        f.tick({0., 0., 0., residual > .008 ? residual : 0.});
        farthest = max(farthest, horiz(f.a.p - entry));
        if (!time && horiz(f.a.v) < .5)
            time = (i + 1) * step;
    }
    require(!f.crashed && time > 0 && time < 2.8 && horiz(f.a.v) < .1, "Freinage puis maintien");
    require(farthest < 30 && farthest > 16 && farthest - horiz(f.a.p - entry) < .4,
            "Le drone ne repart pas en arrière après le freinage");
    require(abs(f.a.p.y - entry.y) < .45, "Altitude au freinage");
    return farthest;
}

void sprint(int rig) {
    auto f = takeoff(rig, SPORT);
    auto gps = takeoff(rig, GPS);
    auto diagonal = f;
    const auto altitude = f.a.p.y;
    double time60 = 0, peak = 0;
    for (int i = 0; i < 7 * 480; ++i) {
        f.tick({0, 0, 0, 1});
        gps.tick({0, 0, 0, 1});
        diagonal.tick({0, 0, 1, 1});
        if (!time60 && horiz(f.a.v) * 3.6 >= 60.)
            time60 = (i + 1) * step;
        peak = max(peak, abs(f.a.p.y - altitude));
    }
    double v = horiz(f.a.v);
    require(!f.crashed && !gps.crashed && !diagonal.crashed && peak < .45, "Altitude en accélération");
    require(time60 > 1 && time60 < 2 && v > 18 && v > 1.7 * horiz(gps.a.v), "Accélération Sport");
    require(horiz(diagonal.a.v) < f.sportSpeed() + .6, "Limite diagonale");
    require(f.amps > gps.amps && f.mah > gps.mah, "Coût énergétique du sprint");
    double distance = brake(f, false);
    brake(f, true);
    brake(f, true, true);
    auto cruise = f;
    Camera camera;
    auto fpv = [&]() {
        camera.aim(cruise.a, float(cruise.t), 1.6f, false, 1, {}, {}, false, cruise.mode);
        return camera.fov;
    };
    float fast = fpv();
    cruise.select(GPS);
    require(fast > 87 && abs(fpv() - fast) < .1, "Continuité de la vue FPV au retour GPS");
    for (int i = 0; i < 5 * 480; ++i)
        cruise.tick({0, 0, 0, 1});
    require(!cruise.crashed && !cruise.captureStop && abs(horiz(cruise.a.v) - horiz(gps.a.v)) < .4,
            "Retour à la vitesse GPS avec le stick maintenu");
    require(abs(fpv() - 79.f) < .1, "Champ de vision GPS rétabli");
    std::cout << profiles[rig] << " • " << v * 3.6 << " km/h, 0 à 60 en " << time60 << " s, freinage "
              << distance << " m, GPS " << horiz(gps.a.v) * 3.6 << " km/h\n";
    auto fx = Radio::mix(f, true, .1);
    require(fx.color.x > fx.color.y && fx.high > Radio::mix(gps, true, .1).high, "Retour Sport");
    f.env.breeze = true;
    for (int i = 0; i < 3 * 480; ++i)
        f.tick({0, .75, 0, 1});
    require(!f.crashed && abs(f.a.p.y - altitude) < 1 && abs(glm::length(f.a.q) - 1.) < 1e-8,
            "Virage avec vent");
}

void vertical(int rig, bool forward) {
    auto f = takeoff(rig, SPORT);
    f.unlimited = true;
    f.a.p.y = f.anchor.y = 150;
    auto fly = [&](double gas, int seconds) {
        for (int i = 0; i < seconds * 480; ++i)
            f.tick({gas, 0, 0, forward ? 1. : 0.});
        require(!f.crashed && !f.grounded && std::isfinite(glm::length(f.a.v)), "Vol Sport stable");
        return f.a.v.y;
    };
    fly(0, 4);
    double climb = fly(1, 5);
    require(abs(climb - 12) < .15, "Montée Sport");
    double high = f.a.p.y;
    require(abs(fly(0, 3)) < .1 && abs(f.a.p.y - high) < 5., "Arrêt en montée");
    double dive = fly(-1, 5);
    require(abs(dive + 8) < .15, "Descente Sport");
    require(!forward || horiz(f.a.v) > 15., "Vitesse horizontale en piqué");
    double low = f.a.p.y;
    require(abs(fly(0, 3)) < .1 && abs(f.a.p.y - low) < 3.2, "Arrêt en descente");
    double soft = fly(-.255, 4);
    require(soft < -.75 && soft > -1., "L2 doit rester fin à l’atterrissage");
    std::cout << profiles[rig] << (forward ? " en translation" : " en vertical") << " • montée " << climb
              << ", descente " << dive << ", L2 " << soft << " m/s\n";
}

void racingRelease() {
    Flight f;
    f.c = preset({}, 2);
    f.freeFly = f.unlimited = true;
    f.env.breeze = false;
    f.a.p = {0, 355, 0};
    f.select(SPORT);
    for (int i = 0; i < 96; ++i)
        f.tick({1.});
    for (int i = 0; i < 2 * 480; ++i)
        f.tick({});
    for (int i = 0; i < 4 * 480; ++i)
        f.tick({1., .8, 0., 1.});
    double release = f.a.p.y;
    for (int i = 0; i < 3 * 480; ++i)
        f.tick({});
    require(glm::length(f.a.v) < .3 && f.a.p.y < release + 10., "Freinage en sortie de virage ascendant");
}

void freeFlight() {
    Session g;
    g.reset(true);
    auto &f = g.f;
    require(f.unlimited && f.freeFly, "Vol libre à autonomie illimitée");
    f.env.breeze = false;
    f.select(SPORT);
    f.a.p = {880., 690., -980.};
    f.mah = f.c.capacity * 5.;
    for (int i = 0; i < 10 * 480; ++i) {
        f.tick({1, 0, 1, 1});
        require(!f.crashed && f.edgeDistance() >= -1e-6 && f.a.p.y <= f.ceiling(), "Coin de la vallée");
    }
    require(glm::length(f.a.p - V(920., 720., -1020.)) < 1. && glm::length(f.a.v) < .15,
            "Freinage simultané des trois axes");
    require(f.battery() == 1 && f.a.rpm > 5000 && f.volts == 25.2, "Aucune coupure à charge épuisée");
    for (int i = 0; i < 480 * 3; ++i)
        f.tick({-1., 0, -1., -1.});
    require(!f.crashed && f.edgeDistance() > 10 && f.a.p.y < f.ceiling() - 10, "Sortie du coin");
    g.reset(false, false, 0);
    require(f.freeFly && !f.unlimited, "L’exercice sans anneaux conserve sa batterie");
    g.reset(false);
    require(!f.unlimited && !f.freeFly, "Le parcours conserve sa batterie");
}

void controls() {
    Session g;
    g.reset(true);
    for (Mode m : {ALT, ANGLE, ACRO, SPORT, GPS}) {
        g.key(SDLK_F);
        require(g.f.mode == m, "Cycle des modes");
    }
    g.f = takeoff(0, GPS);
    g.f.unlimited = true;
    std::filesystem::create_directories("runs");
    for (Mode m : {SPORT, GPS}) {
        g.key(SDLK_B);
        require(g.f.mode == m, "Bascule en vol");
        g.u = {0, 0, 0, m == SPORT ? 1. : 0.};
        for (int i = 0; i < 4 * 60; ++i)
            g.tick(1. / 60, false);
    }
    require(!g.f.crashed && g.log.save(g.f, g.school, true), "Enregistrement Sport");
    auto files = listLogs();
    Log replay;
    require(!files.empty() && readLog(files.front(), replay) && replay.at(g.f).mode == SPORT,
            "Relecture de la phase Sport");
    require(files.front().unlimited && replay.at(Flight{}).unlimited, "Autonomie relue depuis le disque");
    replay.play = replay.duration();
    require(replay.at(g.f).mode == GPS, "Retour GPS en relecture");
    g.reset(false, false, 0);
    g.key(SDLK_B);
    require(g.f.mode == GPS, "Mode imposé à l’école");
    g.reset(false, true);
    g.key(SDLK_B);
    require(g.f.mode == GPS, "Mode imposé en démonstration");
}
} // namespace
int main() {
    for (int i = 0; i < int(std::size(profiles)); ++i) {
        sprint(i);
        vertical(i, false);
        vertical(i, true);
    }
    racingRelease();
    freeFlight();
    controls();
}
