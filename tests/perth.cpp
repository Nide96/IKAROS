#include "blackbox.hpp"
#include "performance.hpp"
#include <stdexcept>
using namespace ik;
void verify(bool ok, const char *msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
int main(int argc, char **argv) {
    Flight f;
    f.launchPerth();
    const auto &map = perthMap();
    verify(f.freeFly && f.perth && f.mode == GPS && f.grounded, "Départ");
    verify(!map.intersects(f.a.p, V(47, 2, -75)), "Approche ouest obstruée");
    if (argc > 1) {
        std::filesystem::create_directories(argv[1]);
        std::filesystem::current_path(argv[1]);
        std::filesystem::create_directories("runs");
    }
    f.env.breeze = false;
    for (int i = 0; i < 480; i++)
        f.tick({.5, 0, 0, 0});
    verify(!f.crashed && !f.grounded && f.a.p.y > pontoon.y + .25, "Décollage");
    f.a.p = pontoon + up * (foot - .001);
    f.a.v = -up * .5;
    f.contact(f.a.p + up * .002);
    verify(!f.crashed && f.grounded, "Retour au ponton");
    f.grounded = false;
    V prev = f.a.p = V(47, 2, -75);
    for (int i = 0; i <= 4800; i++) {
        f.a.p = eight(1.5 * pi + i * (2 * pi / 4800.));
        f.contact(prev);
        if (f.crashed)
            std::cerr << i << " " << f.a.p.x << " " << f.a.p.z << " " << f.cause << "\n";
        verify(!f.crashed, "Trajectoire en huit obstruée");
        prev = f.a.p;
    }
    verify(f.beacon == Flight::totalBeacons, "Balises du huit");
    f.a.p = {76, .03, -75};
    f.contact(f.a.p + .11 * up);
    verify(f.inWater() && f.crashed, "Chute dans la Swan");
    // The old third middle cylinder filled a real gap. Keep the same
    // fast sweep through it, and hit each of the four physical stems.
    auto sweep = [&](double x, double z, bool solid) {
        f.reset();
        f.launchPerth();
        f.a.p = {x + 5.5, 2, z};
        f.contact({x - 5.5, 2, z});
        verify(solid ? f.crashed && f.cause == "Impact urbain" : !f.crashed,
               solid ? "Traversée rapide du pilier" : "Pilier fantôme sous Elizabeth Quay");
    };
    sweep(77.5, -85.49, false);
    sweep(34., -108., true);
    sweep(77.5, -89.5, true);
    sweep(77.5, -81.5, true);
    sweep(113., -50., true);
    f.reset();
    verify(!f.perth && f.a.p == start + foot * up, "Retour Alpes");
    for (double speed : {0., 1.25, 4.0}) {
        Flight demo;
        demo.launchPerth();
        demo.env.windSpeed = speed;
        Log log;
        for (int i = 0; i < 120 * 480 && !demo.done && !demo.crashed; i++) {
            auto u = demo.tutor();
            demo.tick(u);
            log.push(demo, u);
        }
        std::cout << "vent " << speed << " m/s, " << demo.flying << " s, " << demo.beacon << " balises, "
                  << demo.dist << " m, posé à " << demo.landing << " m/s, " << demo.cause << std::endl;
        verify(demo.done && demo.grounded && demo.score() == 1000, "Parcours PID");
        verify(log.at(Flight{}).perth, "Relecture hors du secteur");
        if (argc > 1 && speed == 1.25) {
            verify(log.save(demo, Training{}, true), "Sauvegarde du huit");
            auto records = listLogs();
            verify(!records.empty(), "Vol introuvable");
            Record saved = records.front();
            verify(saved.perth && saved.free && saved.beacons == 37 && !saved.validGhost(),
                   "Métadonnées de Perth");
            Log copy;
            verify(readLog(saved, copy) && copy.at(Flight{}).perth, "Relecture depuis le disque");
            Review recap;
            recap.examine(copy, saved);
            verify(recap.headline == "Huit réussi à Perth", "Bilan du huit");
        }
    }
    Pacing perf;
    float scale = perf.ceiling = .85f;
    for (int i = 0; i < 15; i++)
        perf.sample(43., true, scale, true);
    verify(abs(scale - .75f) < .001f, "Échelle à la baisse");
    for (int i = 0; i < 90; i++)
        perf.sample(18., true, scale, true);
    verify(abs(scale - .775f) < .001f, "Échelle à la hausse");
    for (int i = 0; i < 250; i++)
        perf.sample(75., true, scale, true);
    verify(scale == .5f, "Plancher 50 %");
    perf.reset();
    scale = perf.ceiling = 1.f;
    perf.city60 = true;
    auto frames = [&](int n, double ms, bool active = true) {
        for (int i = 0; i < n; ++i)
            perf.sample(ms, active, scale, true, true);
    };
    frames(1, 49.66);
    frames(59, 12.);
    frames(90, 45., false);
    verify(scale == 1.f && !perf.economyMirror, "Pause ou retard ponctuel");
    frames(60, 22.);
    verify(scale == 1.f && perf.economyMirror, "Réduire les reflets en premier");
    frames(60, 22.);
    verify(abs(scale - .925f) < .001f, "Surcharge persistante");
    frames(30 * 12 * 5, 1000. / 60.);
    verify(scale == 1.f && !perf.economyMirror, "Retour progressif à la qualité native en VSync");
    perf.riverAuto = false;
    frames(90, 66.);
    verify(scale == 1.f && !perf.economyMirror, "Échelle fixe à 60 FPS");
    std::cout << "Perth • décollage, posé, huit, pilier, eau, retour aux Alpes OK\n";
}
