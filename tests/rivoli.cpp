#include "screens.hpp"
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void fly(Session &g, bool altitude) {
    for (int i = 0; i < 720 && g.page == Page::Fly; ++i) {
        auto &f = g.f;
        double err = Rivoli::height[f.rush.next] - f.a.p.y;
        g.u = {altitude ? clamp(.24 * err - .074 * f.a.v.y, -.32, .32) : 0., 0, 0, 1};
        g.tick(1. / 60., false);
    }
}
} // namespace
int main(int argc, char **argv) {
    const auto &map = perthMap(true);
    V high = Rivoli::origin + 3. * up;
    // The party wall at 13 m is split into two panels. A centre-line ray
    // alone misses the section hanging over the shop side of the gallery.
    for (double offset : {-.85, 0., .9}) {
        V edge = high + offset * Rivoli::side;
        require(!map.intersects(edge, edge + 143. * Rivoli::axis), "Mur mitoyen à travers le plafond");
    }
    for (double station : {13.2, 38.83, 64.55}) {
        V p = high + station * Rivoli::axis;
        require(map.intersects(p, p + 1.3 * up), "Plafond disparu");
        require(map.intersects(p, p + 1.9 * Rivoli::side), "Mur derrière la vitrine supprimé");
    }
    auto work = std::filesystem::path(argc > 1 ? argv[1] : ".work/rivoli-qa");
    std::filesystem::create_directories(work / "runs");
    std::filesystem::current_path(work);
    Rivoli r;
    r.begin(0);
    V p = Rivoli::ring(0);
    r.advance(p + Rivoli::axis, p - Rivoli::axis, 1., step);
    require(r.next == 0, "Passage en marche arrière");
    r.advance(p - .01 * Rivoli::axis, p + .03 * Rivoli::axis, 2., step);
    require(abs(r.start - (2. - .75 * step)) < 1.e-9, "Interpolation au passage de la porte");
    Session g;
    g.key(SDLK_F4);
    require(g.page == Page::Title, "Défi hors de Paris");
    g.chosen = 8;
    g.key(SDLK_F4);
    require(g.f.rush.active && g.f.unlimited && g.camera == 1 && g.f.mode == SPORT, "Départ FPV");
    g.key(SDLK_B);
    g.key(SDLK_F);
    require(g.f.mode == SPORT, "Mode imposé");
    g.tick(.1, false);
    require(g.f.rush.start < 0 && g.f.wind == V(0), "Chrono au stationnaire");
    g.key(SDLK_ESCAPE);
    auto now = g.f.flying;
    g.tick(2, false);
    require(g.f.flying == now, "Pause");
    g.key(SDLK_ESCAPE);
    fly(g, false);
    require(g.page == Page::Result && g.f.drillMiss && g.f.rush.cleared() == 1, "Porte basse manquée");
    g.key(SDLK_R);
    require(g.f.rush.first == 1 && g.log.assisted, "Reprise du deuxième secteur");
    fly(g, true);
    require(g.f.done && g.bestRivoli == 0, "Reprise exclue du record");
    g.key(SDLK_RETURN);
    require(g.f.rush.first == 0 && !g.log.assisted, "Nouvelle tentative");
    fly(g, true);
    const auto &race = g.f.rush;
    require(g.f.done && !g.f.crashed && g.f.score() == 1000 && g.saved, "Arrivée");
    require(g.bestRivoli > 6 && g.bestRivoli < 8 &&
                abs(std::accumulate(race.split.begin(), race.split.end(), 0.) - g.bestRivoli) < 1.e-8,
            "Temps de secteur");
    auto saved = listLogs().front();
    Log copy;
    require(saved.rivoli && saved.paris && saved.result == "passed" &&
                abs(saved.raceSeconds - g.bestRivoli) < 1.e-7 && readLog(saved, copy),
            "Relecture de Rivoli");
    Review review;
    review.examine(copy, saved);
    require(review.headline.find("Rivoli") != std::string::npos, "Bilan confondu avec Iéna");
    g.key(SDLK_R);
    // The shop wall on the north side must still cause a physical impact.
    for (int i = 0; i < 120 && g.page == Page::Fly; ++i) {
        g.u = {0, 0, 1, 0};
        g.tick(1. / 60., false);
    }
    require(g.f.crashed && g.page == Page::Impact, "Collision avec la vitrine");
    g.key(SDLK_R);
    require(!g.f.crashed && g.f.rush.active, "Repartir après un choc");
    g.key(SDLK_F4);
    require(!g.f.rush.active && g.f.paris && g.f.mode == GPS && g.f.departure == 16, "Sortie de Rivoli");
    std::cout << "Rivoli • trois secteurs, " << g.bestRivoli << " s, reprise et relecture OK\n";
}
