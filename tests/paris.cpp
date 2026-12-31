#include "blackbox.hpp"
using namespace ik;

static void verify(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

static void crossOrnano() {
    struct Mouth { V start, end; int steps; };
    constexpr Mouth gates[]{
        {{4262.18,25.19,-4090.46}, {4264.36,25.19,-4086.03}, 22},
        {{4285.63,25.30,-4094.78}, {4288.10,25.30,-4090.10}, 22},
        {{4026.91,24.924,-4496.47}, {4028.16,24.924,-4491.13}, 21},
        {{4074.83,24.72,-4508.59}, {4077.34,24.72,-4503.84}, 21},
        {{4073.70,24.10,-4485.30}, {4076.53,24.10,-4490.87}, 22},
        {{4052.28,24.58,-4472.86}, {4047.40,24.58,-4472.96}, 22},
        {{4086.97,23.65,-4462.22}, {4089.49,23.65,-4457.19}, 20}};
    const auto &map = perthMap(true);
    for (auto g : gates) {
        const auto d = g.end - g.start;
        const auto step = glm::normalize(d) * ((horiz(d) - .4) / g.steps);
        for (int i = 0; i < g.steps; ++i) {
            const V p = g.start + (i + .5) * step;
            const auto floor = map.below(p + V(0, 1, 0), 6.);
            const double error = floor.point.y - (p.y - 3.12 * (i + 1) / g.steps);
            verify(std::abs(error) < .05, "Trémie du métro obstruée");
        }
    }
    Flight f;
    f.launchParis(40);
    f.unlimited = true;
    f.env.breeze = false;
    f.a.p = {4070., 132., -3930.};
    f.a.q = Q(1, 0, 0, 0);
    f.select(SPORT);
    bool seam = false;
    for (int i = 0; i < 40 * 480; ++i) {
        f.tick({i ? 0. : 1., 0, 0, 1});
        verify(!f.crashed && !f.done && f.edgeDistance() > -1.e-6, "Vol au-dessus du boulevard Ornano");
        if (std::abs(f.a.p.z + 4096.) < 1.)
            seam |= f.a.v.z < -15. && f.edgeDistance() > 500.;
    }
    verify(seam && std::abs(f.a.p.z + 4610.) < .1 && std::abs(f.a.v.z) < .1, "Freinage au nord du T3b");
    for (int i = 0; i < 6 * 480; ++i)
        f.tick({0., 0., 0., -1.});
    verify(!f.crashed && f.edgeDistance() > 30., "Retour vers Jules Joffrin impossible");
}

static void crossFaubourg() {
    Flight f;
    f.launchParis(40);
    f.unlimited = true;
    f.env.breeze = false;
    f.a.p = {5770., 160., 995.};
    f.a.q = Q(1, 0, 0, 0);
    f.select(SPORT);
    bool seam = false, behind = false;
    for (int i = 0; i < 124 * 480; ++i) {
        f.tick({i ? 0. : 1., 0, 1, 0});
        verify(!f.crashed && !f.done && f.edgeDistance() > -1.e-6, "Coupure vers Nation");
        if (f.a.p.x > 6143. && f.a.p.x < 6145.)
            seam |= f.a.v.x > 20. && f.edgeDistance() > 225.;
        if (f.a.p.x > 7958. && f.a.p.x < 7959.)
            behind |= f.a.v.x > 20.;
    }
    // The new boundary slopes here. Braking kills the outward speed while
    // preserving the tangential component of the held eastward command.
    const auto rim = f.cityEdge();
    verify(seam && behind && f.a.p.x > 8225. && rim.gap < .1 &&
               std::abs(glm::dot(glm::normalize(rim.outward), f.a.v)) < .1, "Freinage après Nation");
    for (int i = 0; i < 5 * 480; ++i)
        f.tick({0., 0., -1., 0.});
    verify(!f.crashed && f.edgeDistance() > 30., "Retour vers la Bastille impossible");
    for (int i = 0; i <= 100; ++i) {
        V p = glm::mix(V(5809, 42, 456), V(7769.94, 30, 1003.74), i * .01);
        verify(parisBoundary(p).gap > 200., "Bastille et Nation doivent rester reliées");
    }
}

static void crossCanal() {
    Flight f;
    f.launchParis(43);
    verify(f.departure == 43 && f.a.p.y > 9.7 && f.a.p.y < 10.1, "Départ du quai de Jemmapes");
    f.unlimited = true;
    f.env.breeze = false;
    f.a.p = {5500., 160., -1160.};
    f.a.q = Q(1, 0, 0, 0);
    f.select(SPORT);
    bool seam = false, upstream = false;
    for (int i = 0; i < 118 * 480; ++i) {
        f.tick({i ? 0. : 1., 0, 0, 1});
        verify(!f.crashed && !f.done && f.edgeDistance() > -1.e-6, "Coupure sur le canal");
        if (f.a.p.z < -2060. && f.a.p.z > -2070.)
            seam |= f.a.v.z < -20. && f.edgeDistance() > 595.;
        if (f.a.p.z < -2930. && f.a.p.z > -2940.)
            upstream |= f.a.v.z < -20.;
    }
    verify(seam && upstream && abs(f.a.p.z + 3384.) < .1 && horiz(f.a.v) < .1, "Freinage après Stalingrad");
    for (int i = 0; i < 5 * 480; ++i)
        f.tick({0., 0., 0., -1.});
    verify(!f.crashed && f.edgeDistance() > 30., "Retour vers les Récollets impossible");
    for (V p : {V(5675, 23, -2488), V(5724, 23, -2460), V(5924, 27, -2979), V(5419, 15, -1831)})
        verify(parisBoundary(p).gap > 125., "Quai ou carrefour hors zone");
}

static void crossParis() {
    Flight f;
    f.launchParis();
    f.unlimited = true;
    f.env.breeze = false;
    f.a.p = parisCenter + V(-2800, 500, -350);
    f.a.q = Q(1, 0, 0, 0);
    f.select(SPORT);
    // Cross the city sideways with no yaw input, then hold the stick at the edge.
    bool braking = false;
    for (int i = 0; i < 450 * 480; ++i) {
        f.tick({i ? 0. : 1., 0, 1, 0});
        verify(!f.crashed && !f.done && f.edgeDistance() >= -1e-6, "Coupure en traversant Paris");
        if (i == 300 * 480)
            verify(f.dist > 6200. && abs(f.a.p.z + 350.) < 1. && f.a.v.x > 20. && f.mah > 3 * f.c.capacity,
                   "Trajectoire ou alimentation instable en Sport");
        if (f.edgeDistance() > 5. && f.edgeDistance() < 15. && f.a.v.x < 15.)
            braking = true;
    }
    verify(braking && abs(f.a.p.x - 8350.) < .1 && f.edgeDistance() < .1 && horiz(f.a.v) < .1 && f.a.rpm > 5000.,
           "Freinage à la limite est de Paris");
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
    for (unsigned site = 0; site < map.cells.size(); ++site) {
        const auto &s = map.cells[site];
        verify(s.proxy && s.proxy + s.levels[0] <= map.vertices.size(), "Niveau de détail hors limites");
        for (bool far : {false, true}) {
            unsigned start = far ? s.proxy : s.first;
            unsigned count = far ? s.levels.front() : s.levels.back();
            bool aerial = false;
            for (unsigned k = 0; k < count; ++k) {
                const auto &v = map.vertices[start + k];
                verify(v.params && (v.params - 1u) % 33 == site && v.params <= 7 * 33,
                       "Mauvaise couche de matériau monumental");
                verify(map.vertices[start + k - k % 3].params == v.params,
                       "Matériau variable sur un triangle");
                verify((v.uv[0] & 0x7c00) != 0x7c00 && (v.uv[1] & 0x7c00) != 0x7c00,
                       "UV de monument invalide");
                aerial |= (v.params - 1) / 33 == 1;
            }
            verify(aerial || site == 17 || site == 27 || site == 28, "Toiture sans coordonnées IGN");
        }
    }
    // Real geometry at both ends of a flight, including the formerly open bell
    // tower. A horizontal ray in the gap between the towers must still pass.
    V tower(4342.37, 61., 452.74), gap(4349.57, 61., 438.62), west(-.891, 0., -.455);
    verify(map.intersects(tower, tower + 9.5 * west), "Abat-sons de Notre-Dame absents");
    verify(!map.intersects(gap - 3. * west, gap + 14. * west), "Passage entre les tours obstrué");
    verify(map.intersects({4590.44, 49, -372.54}, {4590.44, 58, -372.54}), "Toit de Beaubourg trop bas");
    verify(map.intersects({3924.08, 158, -3286.18}, {3924.08, 185, -3286.18}), "Dôme de Montmartre décalé");
    verify(map.intersects({1657.61, 102, 215.43}, {1657.61, 121, 215.43}), "Lanterne des Invalides décalée");
    // West colonnade, in the surveyed Panthéon frame. The central aisle
    // opens onto the steps. A parallel flight 3.67 m north hits the shaft.
    const V centre(4104.82718, 0, 1215.25029), longitudinal(.94712918, 0, .32085249),
        pantheonNorth(.32085249, 0, -.94712918);
    auto portico = [&](double u, double y, double z) {
        return centre + u * pantheonNorth + y * up + z * longitudinal;
    };
    verify(!map.intersects(portico(0, 39, -55), portico(0, 39, -37)), "Péristyle du Panthéon fermé");
    verify(map.intersects(portico(3.67, 39, -55), portico(3.67, 39, -46)), "Colonne du Panthéon absente");
    verify(map.intersects(portico(0, 117, 11.45), portico(0, 122, 11.45)), "Croix du Panthéon absente");
    verify(!map.intersects(portico(-2, 73, 26), portico(2, 73, 26)), "Galerie du tambour obstruée");
    verify(!map.intersects({380, 42, -1887}, {405, 42, -1875}), "Voûte de l’Arc obstruée");
    verify(map.cells[8].levels.back() == 9768 * 3, "Anciens reliefs de l’Arc encore présents");
    const V arc(392.22036, 44., -1881.3108), arcNormal(.89985, 0., .43620), arcAcross(.43620, 0., -.89985);
    for (double face : {-1., 1.}) {
        V edge = arc + 26.3 * up;
        V direction = arcNormal * face;
        verify(map.intersects(edge + 14. * direction, edge + 13.2 * direction, V(.05)),
               "Corniche de l’Arc sans collision");
        verify(!map.intersects(edge + 16. * direction, edge + 13.8 * direction, V(.05)),
               "Collision au-delà de la corniche");
        V band = arc + 22.95 * up;
        verify(map.intersects(band + 12. * direction, band + 11.25 * direction, V(.04)),
               "Frise de l’Arc sans épaisseur");
    }
    for (double face : {-1., 1.})
        for (double side : {-1., 1.}) {
            V pier = arc + 15.3 * side * arcAcross;
            V outward = face * arcNormal;
            verify(!map.intersects(pier + 16. * outward, pier + 14. * outward), "Collision fantôme");
            verify(map.intersects(pier + 14. * outward, pier + 11.35 * outward, V(.05)),
                   "Groupe sculpté sans collision en avant du pilier");
        }
    for (unsigned i = 0; i < parisSites.size(); ++i) {
        Flight f;
        std::cout << parisSites[i].name << std::endl;
        f.launchParis(i);
        verify(f.edgeDistance() > 0 && f.departure == i, "Départ hors carte");
        verify(f.paris && f.perth && f.grounded && f.freeFly && f.mode == GPS, "Départ parisien");
        verify(f.groundBelow(1.).supports(), "Appui manquant");
        for (int j = 0; j < 480; j++)
            f.tick({.52, 0, 0, 0});
        verify(f.started && !f.crashed && !f.grounded, "Décollage sans obstacle");
    }
    // The Champs-Elysées pad faces the centre of the vault from the
    // pedestrian island. A straight rise followed by a low pass is clear.
    V arcPad = map.below(parisSites[19].probe, 400.).point;
    verify(horiz(arcPad - arc - 34. * arcNormal) < .1 && abs(arcPad.y - 31.7) < 2.,
           "Départ de l’Arc hors du parvis");
    verify(!map.intersects(arcPad + .7 * up, arc + 34. * arcNormal) &&
               !map.intersects(arc + 34. * arcNormal, arc - 23. * arcNormal),
           "Trajet vers la voûte obstrué");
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
    // Heights above the in-game Seine datum. Check the actual collision mesh
    // at steep railway cuts, former survey pits and both ends of Concorde.
    for (V p : {V(2292.77, 25.96, -2844.5), V(45.36, 39.21, -1461.09), V(2051, 41.9, 1861),
                V(5514, 9.35, 1503), V(3010.57, 6.6, -112), V(3658.83, 8.84, -700.88), V(-504, 13., -2350),
                V(1064, 17.95, -1996), V(2154, 8.55, -651), V(2214, 8.43, -771)}) {
        auto s = map.below(p + 1. * up, 2.);
        verify(s.supports() && abs(s.point.y - p.y) < .32 && s.normal.y > .97,
               "Bosse ou creux sur une chaussée de Paris");
    }
    // A height field alone cannot encode these two independent elevations.
    auto passage = [&](V p, double deck, V street, V halfSpan) {
        auto road = map.below(p + 2. * up, 4.);
        auto top = map.below(p + 11. * up, 12.);
        verify(abs(road.point.y - p.y) < .12 && abs(top.point.y - deck) < .16,
               "Niveaux du passage inférieur");
        verify(map.intersects(p + up, p + 11. * up), "Tablier du passage inférieur absent");
        for (double offset : {-.6, -.3, 0., .3, .6})
            for (double height : {1., 1.5, 2., 2.5, 3.}) {
                V q = p + offset * halfSpan + height * up;
                verify(!map.intersects(q - 16. * street, q + 16. * street), "Rue sous le pont obstruée");
            }
    };
    passage({4222.41, 14.16, -2294.42}, 21.62, {.51993, 0, -.85421}, 3.52 * V(.93672, 0, .35009));
    passage({3287.14, 29., 2982.50}, 36.68, {.87474, 0, -.48460}, 4.6 * V(.57668, 0, .81697));
    passage({3722.72, 19.7, 2811.16}, 26., {.42747, 0, -.90403}, 10.65 * V(.91915, 0, .39392));
    // Keep the low road below the Pont Neuf and the Grenelle approach open.
    for (double y : {4., 5., 6.}) {
        V along(.94868, 0, .31623);
        V centre(3845.99, y, -132.54);
        verify(!map.intersects(centre - 18. * along, centre + 19. * along), "Quai bas du Pont Neuf obstrué");
    }
    // Sample all eleven reprofiled crossings with the other map layers loaded.
    // Avoid a false pass if a whole bridge disappears from a future build.
    auto under = [&](V mid, V side) {
        verify(!map.intersects(mid - side, mid + side), "Passage sous le tablier obstrué");
        verify(map.intersects(mid, mid + 14. * up), "Tablier absent");
    };
    auto arches = [&](V a, V b, double width, int count) {
        V u = glm::normalize(b - a);
        V side = V(u.z, 0., -u.x) * (.5 * width + 1.);
        for (int i = 0; i < count; ++i)
            under(a + (b - a) * ((i + .5) / count), side);
    };
    arches({2148.409, 2, -639.278}, {2217.580, 2, -778.160}, 34, 5);
    arches({488, 2, -694}, {551, 2, -571}, 5, 3);
    arches({-805, 2, 644}, {-643, 2, 802}, 24, 2);
    arches({-1683, 2, 1872}, {-1511, 2, 1993}, 26, 1);
    arches({2586, 2, -593}, {2524, 2, -468}, 11, 1);
    arches({3522, 2, -221}, {3473, 2, -80}, 11, 7);
    arches({4475, 2, 136}, {4430, 2, 226}, 20, 1);
    arches({4575, 2, 502}, {4640, 2, 482}, 15, 1);
    arches({5231, 2, 717}, {5142, 2, 755}, 19, 3);
    arches({5060, 2, 793}, {4922, 2, 857}, 19, 3);
    for (V p : {V(-580, 2, 474), V(-495, 2, 500.5), V(-456, 2, 503.5), V(-420, 2, 502.5)})
        under(p, {0, 0, 6});
    V grenelle = glm::normalize(V(162, 0, 158));
    for (double d : {233., 235., 237., 239.})
        under(V(-805, 4, 644) + d * grenelle, 13. * V(grenelle.z, 0., -grenelle.x));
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
    // Sacré-Cœur, church-local axes. Keep all 12 treads above the terrain
    // and all three portals open to the gallery, stopping at the doors.
    auto montmartre = [](double x, double z, double y) {
        return V(3923.23566, y, -3298.34867) + x * V(.99762059, 0, -.06894317) +
               z * V(.06894317, 0, .99762059);
    };
    for (double x : {-7., 0., 7.}) {
        for (int i = 0; i < 12; ++i) {
            auto step = map.below(montmartre(x, 52.94 + i * .42, 103), 8.);
            verify(step.kind == Site::Deck && abs(step.point.y - (98.62 - i * .139)) < .015,
                   "Marche du Sacré-Cœur enfouie");
        }
        V inside = montmartre(x, 47, 102);
        verify(!map.intersects(montmartre(x, 60, 102), inside) &&
                   map.intersects(inside, montmartre(x, 44, 102)) &&
                   map.intersects(inside, montmartre(x, 47, 114)), "Porche du Sacré-Cœur");
    }
    for (double z : {49., 52.})
        verify(map.intersects(montmartre(-11.5, z, 101.2), montmartre(11.5, z, 101.2)) == (z == 52.),
               "Galerie obstruée ou piles du Sacré-Cœur absentes");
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
    // The July Column and the opera share an asset but not a ground level.
    const V july(5808.974, 22., 456.467);
    for (int degree = 0; degree < 360; ++degree) {
        double angle = glm::radians(double(degree));
        V ray(cos(angle), 0., sin(angle));
        for (auto [r, y] : {std::pair{10., 12.24}, {8.5, 12.506}, {8., 12.856}, {7.5, 13.206}}) {
            auto step = map.below(july + r * ray, 16.);
            verify(step.kind == Site::Deck && abs(step.point.y - y) < .035,
                   "Dallage ou marches de la colonne de Juillet enterrés");
        }
    }
    verify(map.intersects(july - 5. * right, july + 5. * right), "Colonne de Juillet traversable");
    const auto &bastille = map.cells[3];
    for (bool far : {false, true}) {
        unsigned start = far ? bastille.proxy : bastille.first;
        unsigned count = far ? bastille.levels.front() : bastille.levels.back();
        for (unsigned i = start; i < start + count; ++i) {
            auto p = V(map.vertices[i].p);
            verify(horiz(p - july) >= 6. || p.y < 24.56, "Double colonne de Juillet");
        }
    }
    float tip = 0;
    unsigned gilt = 0;
    for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
        const auto &page = map.metro.blocks[i];
        if ((page.layer != 1 && page.layer != 2) || !page.overlaps({{5806, 57, 454}, {5812, 63, 459}}))
            continue;
        for (const auto &v : map.metro.load(i)) {
            if (horiz(V(v.p) - july) > 3. || v.p.y < 57.8f)
                continue;
            tip = std::max(tip, v.p.y);
            verify(v.id == 44 && v.params == 221, "Dorure du Génie de la Liberté");
            ++gilt;
        }
    }
    verify(gilt > 8000 && abs(tip - 61.89f) < .05f, "Sommet de la colonne de Juillet");
    verify(abs(map.below({5914.5, 80., 741.5}, 80.).point.y - 38.04) < .3 &&
               abs(map.below({5965.5, 80., 629.5}, 80.).point.y - 42.26) < .3,
           "Verrières sud ou aile est de l’Opéra Bastille");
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
    crash.a.p = V(8351., 60., -350.);
    crash.contact(crash.a.p);
    verify(crash.crashed && crash.cause == "Limite du secteur de Paris", "Limites de la carte");
    crash.reset();
    verify(!crash.paris && !crash.perth && crash.a.p == start + foot * up, "Retour au Val d’Or");
    crossParis();
    crossOrnano();
    crossFaubourg();
    crossCanal();
    if (argc > 1) {
        std::filesystem::create_directories(argv[1]);
        std::filesystem::current_path(argv[1]);
        std::filesystem::create_directories("runs");
    }
    for (double speed : {0., 1.25, 4.}) {
        Flight f;
        f.launchParis();
        f.env.windSpeed = speed;
        if (speed == 1.25)
            for (int k = 0; k < 600; ++k)
                f.tick({});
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
            verify(abs(copy.at(Flight{}).streetOffset - 1.25) < 1e-6,
                   "Horloge de la circulation absente de la Blackbox");
            Review review;
            review.examine(copy, saved);
            verify(review.headline == "Circuit d’Iéna réussi", "Bilan du circuit");
        }
    }
}
