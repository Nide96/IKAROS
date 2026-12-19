#include "blackbox.hpp"
using namespace ik;

static void verify(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

static void crossParis() {
    Flight f;
    f.launchParis();
    f.unlimited = true;
    f.env.breeze = false;
    f.a.p = parisCenter + V(-2800, 500, 0);
    f.a.q = Q(1, 0, 0, 0);
    f.select(SPORT);
    // Cross the city sideways with no yaw input, then hold the stick at the edge.
    bool braking = false;
    for (int i = 0; i < 335 * 480; ++i) {
        f.tick({i ? 0. : 1., 0, 1, 0});
        verify(!f.crashed && !f.done && f.edgeDistance() >= -1e-6, "Coupure en traversant Paris");
        if (i == 300 * 480)
            verify(f.dist > 6200. && abs(f.a.p.z) < 1. && f.a.v.x > 20. && f.mah > 3 * f.c.capacity,
                   "Trajectoire ou alimentation instable en Sport");
        if (f.edgeDistance() > 5. && f.edgeDistance() < 15. && f.a.v.x < 15.)
            braking = true;
    }
    verify(braking && f.edgeDistance() < .1 && horiz(f.a.v) < .1 && f.a.rpm > 5000.,
           "Freinage à la limite du disque");
    std::cout << "Traversée de Paris • " << f.dist << " m, " << f.flying << " s, " << f.mah
              << " mAh théoriques, vitesse au bord " << horiz(f.a.v) << " m/s\n";
    for (int i = 0; i < 3 * 480; ++i)
        f.tick({0., 0., 0., 1.});
    verify(!f.crashed && f.a.v.z < -15., "Trajectoire tangentielle bloquée");
    for (int i = 0; i < 5 * 480; ++i)
        f.tick({0., 0., -1., 0.});
    verify(!f.crashed && f.edgeDistance() > 30., "Demi-tour impossible");
}

int main(int argc, char **argv) {
    const auto &map = perthMap(true);
    verify(map.metro.paris && map.cells.size() == 33, "Carte de Paris absente");
    for (const auto &s : map.cells)
        verify(s.proxy && s.proxy + s.levels[0] <= map.vertices.size(), "Niveau de détail hors limites");
    for (unsigned i = 0; i < parisSites.size(); ++i) {
        Flight f;
        std::cout << parisSites[i].name << std::endl;
        f.launchParis(i);
        verify(horiz(f.a.p - f.chartCenter()) < parisRadius && f.departure == i, "Départ hors carte");
        verify(f.paris && f.perth && f.grounded && f.freeFly && f.mode == GPS, "Départ parisien");
        verify(f.groundBelow(1.).supports(), "Appui manquant");
        for (int j = 0; j < 480; j++)
            f.tick({.52, 0, 0, 0});
        verify(f.started && !f.crashed && !f.grounded, "Décollage sans obstacle");
    }
    // Jump from one bank to the other without a single frame on the GPU.
    for (int i = 0; i < 2; ++i) {
        for (double s : {46.74, 77.9}) {
            V q = ienaBank + s * acrossIena + 2. * up;
            verify(!map.intersects(q - 24. * upstream, q + 24. * upstream), "Ouverture obstruée à Iéna");
            verify(map.intersects(q, q + 10. * up), "Voûte d’Iéna traversable");
        }
        verify(map.intersects(ienaPier - 24. * upstream + 2. * up, ienaPier + 24. * upstream + 2. * up),
               "Pile non détectée");
        V q(-205, 2, 78);
        V along(.85, 0, -.526);
        verify(!map.intersects(q - 16. * along, q + 16. * along), "Passage de Bir-Hakeim obstrué");
        verify(map.intersects(q, q + 11. * up), "Tablier de Bir-Hakeim absent");
        verify(!map.intersects(eiffel - 36. * acrossIena + 12. * up, eiffel + 36. * acrossIena + 12. * up),
               "Centre de la tour obstrué");
        // This model has an open shaft. Check both the gap and the actual
        // first-storey platform instead of treating its entire footprint as a solid.
        verify(!map.intersects(eiffel + 25. * up, eiffel + 75. * up), "Ouverture centrale de la tour");
        V rim = eiffel + 32.5 * acrossIena;
        verify(map.intersects(rim + 25. * up, rim + 75. * up), "Bord de la plateforme absent");
        verify(map.below(parisSites[5].probe, 400.).supports(), "Chargement du secteur des Invalides");
    }
    // The entire previous disk must remain reachable with the new centre.
    verify(horiz(parisCenter) + 1950. < parisRadius, "Ancienne zone amputée");
    V arts(3497.5, 2., -150.5);
    V across = glm::normalize(V(141., 0., 49.));
    verify(!map.intersects(arts - 12. * across, arts + 12. * across), "Voûte du pont des Arts obstruée");
    verify(map.intersects(arts, arts + 12. * up), "Tablier du pont des Arts absent");
    verify(map.intersects({3370, 14, -436}, {3370, 35, -436}), "Pyramide absente");
    verify(!map.intersects({3290, 16, -468}, {3330, 16, -452}), "Cour du Louvre obstruée");
    for (double y : {10., 14., 16., 20.})
        verify(map.intersects({-600, y, 848}, {-475, y, 968}) == (y == 14. || y == 16.),
               "Dégagement ou vitrage de la passerelle de la rue Linois");
    for (V roof : {V(-463, 100.1, 793), V(-371, 100.1, 701), V(-504, 99., 988)}) {
        auto s = map.below(roof + 15. * up, 20.);
        verify(s.kind == Site::Roof && abs(s.point.y - roof.y) < 1., "Altitude des tours sur dalle");
    }
    verify(map.intersects({4385, 15, 470}, {4385, 94, 470}), "Cathédrale absente");
    // Measure the actual baked collision layers, not a second copy of the DEM.
    // The fountain must stay visible after recooking the surrounding terrain.
    auto varsovie = [](double u, double v, double y) {
        return V(-127.66195, y, -616.82026) + u * V(.70559337, 0, -.70861696) +
               v * V(.70861696, 0, .70559337);
    };
    for (double v = 152.; v <= 256.; v += 2.)
        for (double u : {-7., 0., 7.}) {
            auto water = map.below(varsovie(u, v, 42), 43.);
            verify(water.kind == Site::Pool && abs(water.point.y - 10.14) < .01 && !water.supports(),
                   "Fontaine de Varsovie enfouie ou déformée");
        }
    verify(map.below(varsovie(12.4, 201, 22), 20.).supports(), "Margelle de Varsovie absente");
    verify(!map.intersects(varsovie(-10, 161, 22.62), varsovie(10, 161, 22.62)), "Jet solide au Trocadéro");
    for (auto center : {V(2269.65, 50, -884.11), V(2326.01, 50, -998.55)}) {
        auto water = map.below(center + V(5.5, 0, 0), 50.);
        verify(water.kind == Site::Pool, "Fontaine de la Concorde obstruée");
    }
    // The stone rails must stop where the bridge meets the island.
    V crossing(3765.732, 11.14, 8.463), lateral(.867901, 0, .496737);
    verify(!map.intersects(crossing - 14. * lateral, crossing + 16. * lateral),
           "Parapet au milieu de la place Dauphine");
    verify(map.below(crossing, 1.).point.y > 10.36, "Chaussée du Pont Neuf enfouie");
    auto nave = map.below(V(1662.5, 65, 146), 55.);
    verify(nave.kind == Site::Roof && abs(nave.point.y - 45.7) < .6, "Nef des Invalides absente");
    for (auto stairs : {V(3099.55, 12, -1593.15), V(3926.45, 99, -3251.)}) {
        auto step = map.below(stairs, 5.);
        verify(step.kind == Site::Deck && step.normal.y > .99, "Marches du parvis enterrées");
    }
    Flight pool;
    pool.launchParis();
    pool.grounded = false;
    pool.a.p = varsovie(0, 204, 10.14 + foot - .008);
    pool.contact(pool.a.p + .03 * up);
    verify(pool.crashed && !pool.inWater() && pool.cause == "Chute dans un bassin",
           "Contact avec un bassin traité comme un toit ou une chute dans la Seine");
    pool.launchParis();
    pool.grounded = false;
    pool.a.q = glm::angleAxis(glm::radians(10.), ahead);
    pool.a.p = varsovie(0, 204, 10.14 - lowerPoint(pool.a.q, pool.c.arm).y - .001);
    pool.contact(pool.a.p + .03 * up);
    verify(pool.crashed && pool.cause == "Chute dans un bassin", "Patin incliné sous la surface du bassin");
    // A real opening, the shop window behind it, a stone pier and a
    // 28-metre longitudinal passage opposite the Tuileries.
    V outside(2695.525, 9., -953.953), inside(2697.633, 9., -958.154);
    verify(!map.intersects(outside, inside), "Arcade de Rivoli murée");
    verify(map.intersects(inside, {2698.306, 9., -959.495}), "Vitrine de Rivoli absente");
    verify(map.intersects({2694., 9., -955.}, {2695.35, 9., -957.63}), "Pile de Rivoli traversable");
    verify(!map.intersects({2683.183, 9., -964.62}, {2708.21, 9., -952.064}), "Galerie couverte obstruée");
    verify(!map.intersects({2766.641, 9., -923.11}, {2895.365, 9., -858.602}),
           "Galerie du Meurice interrompue");
    verify(!map.intersects({2596.542, 9., -1008.507}, {2654.268, 9., -979.502}), "Galerie ouest interrompue");
    verify(!map.intersects({3127.341, 9., -742.808}, {3217.866, 9., -697.402}), "Galerie est interrompue");
    // Sample the baked collision mesh, not a second copy of the input points.
    // The lower wing behind Rivoli is landable, the adjoining pitch is not.
    auto wing = map.below({2844.5, 65, -905.5}, 64.);
    auto pitch = map.below({2847.5, 65, -911.5}, 64.);
    verify(wing.kind == Site::Roof && abs(wing.point.y - 10.75) < .25 &&
               map.clearToLand(wing, wing.tilt(), .12),
           "Posé sur l’aile basse de Rivoli");
    verify(pitch.kind == Site::Roof && abs(pitch.point.y - 30.) < .25 && !pitch.supports() &&
               map.intersects(pitch.point + up, pitch.point - up),
           "Pente ou collision de la toiture de Rivoli");
    auto louvre = map.below({3732.5, 65, -446.5}, 64.);
    auto chatelet = map.below({4116.5, 65, -212.5}, 64.);
    verify(!louvre.supports() && abs(louvre.point.y - 32.17) < .25 && chatelet.supports() &&
               abs(chatelet.point.y - 38.78) < .25,
           "Toitures du Louvre et de Châtelet");
    V courtyard(2851.23, 8, -1016.71);
    verify(map.below(courtyard, 8.).kind == Site::Terrain && !map.intersects(courtyard, courtyard + 40. * up),
           "Cour intérieure murée");
    V vendome(2908.925, 26, -1158.165);
    verify(map.intersects(vendome - 3. * right, vendome + 3. * right) &&
               !map.intersects(vendome + 2.4 * right, vendome + 4. * right) &&
               abs(map.below(vendome + 30. * up, 20.).point.y - 50.31) < .15,
           "Fût ou couronnement de la colonne Vendôme");
    verify(map.below(parisSites[15].probe, 400.).point.y > 218., "Toiture de Montparnasse");
    for (V portal : {V(3158.6, .358, -517.6), V(4616.8, 1.544, -1402.2), V(4833.9, 1.951, -1328.)}) {
        V axis(cos(portal.y), 0, sin(portal.y));
        portal.y = 12.;
        verify(!map.intersects(portal - 5. * axis, portal + 5. * axis), "Passage central muré");
        verify(map.intersects(portal, portal + 28. * up), "Voûte disparue");
    }
    unsigned barges = 0;
    for (const auto &v : map.metro.cars) {
        if (!v.barge())
            continue;
        ++barges;
        V hull = V(v.center + v.shift(8.)) + up;
        verify(map.metro.carHit(hull, 8., .21) && !v.touches(hull + up * 6., 8., .21),
               "Collision de péniche");
        verify(glm::length(v.shift(8.) - v.shift(7.)) > 1., "Péniche immobile");
    }
    verify(barges && map.metro.cars.size() > barges, "Trafic absent");
    Flight crash;
    crash.launchParis();
    crash.grounded = false;
    crash.a.p = seineLap(0.);
    crash.a.p.y = .03;
    crash.contact(crash.a.p + .11 * up);
    verify(crash.inWater() && crash.crashed, "Chute dans la Seine");
    crash.reset();
    crash.launchParis();
    crash.a.p = crash.chartCenter() + V(parisRadius + 1, 60, 0);
    crash.contact(crash.a.p);
    verify(crash.crashed && crash.cause == "Limite du secteur de Paris", "Limites de la carte");
    crash.reset();
    verify(!crash.paris && !crash.perth && crash.a.p == start + foot * up, "Retour au Val d’Or");
    crossParis();
    if (argc > 1) {
        std::filesystem::create_directories(argv[1]);
        std::filesystem::current_path(argv[1]);
        std::filesystem::create_directories("runs");
    }
    for (double speed : {0., 1.25, 4.}) {
        Flight f;
        f.launchParis();
        f.env.windSpeed = speed;
        Log log;
        for (int j = 0; j < 90 * 480 && !f.crashed && !f.done; ++j) {
            Sticks u = f.tutor();
            f.tick(u);
            log.push(f, u);
        }
        std::cout << "Iéna • " << speed << " m/s, " << f.flying << " s, " << f.beacon << " balises, "
                  << f.dist << " m, posé à " << f.landing << " m/s, " << f.cause << std::endl;
        verify(f.done && f.grounded && f.beacon == 37 && f.score() == 1000, "Circuit avec vent");
        verify(log.at(Flight{}).paris, "Relecture parisienne");
        if (argc > 1 && speed == 1.25) {
            verify(log.save(f, Training{}, true), "Sauvegarde Blackbox");
            auto records = listLogs();
            verify(!records.empty(), "Vol absent");
            Record saved = records.front();
            verify(saved.paris && saved.free && !saved.validGhost() && saved.beacons == 37,
                   "Carte dans la Blackbox");
            Log copy;
            verify(readLog(saved, copy) && copy.at(Flight{}).paris, "Relecture depuis le disque");
            Review review;
            review.examine(copy, saved);
            verify(review.headline == "Circuit d’Iéna réussi", "Bilan du circuit");
        }
    }
}
