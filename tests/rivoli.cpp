#include "screens.hpp"
#include "trial_reference.hpp"
#include "launch_gl.hpp"
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void pierJoints(const Metro &metro) {
    // Each 3.07 m upright above the spring is shared by the two stone
    // faces of the pier, plus the adjacent arch except at the 16 openings.
    // Count exact coordinates across block boundaries, including the arch
    // behind each pier. A millimetre-wide slit must fail this check.
    std::map<std::array<float, 3>, unsigned> joints;
    for (unsigned i = 0; i < metro.blocks.size(); ++i) {
        const auto &b = metro.blocks[i];
        if (b.layer != 1 || !rivoli_gallery::candidate(b))
            continue;
        auto mesh = metro.load(i);
        for (size_t j = 0; j < mesh.size(); j += 3) {
            if (mesh[j].id != 8)
                continue;
            for (int k = 0; k < 3; ++k) {
                F p = mesh[j + k].p, q = mesh[j + (k + 1) % 3].p;
                require(glm::clamp(p, b.lo, b.hi) == p, "Raccord du pilier hors du bloc");
                if (q.y < p.y)
                    std::swap(p, q);
                if (p.y >= 10.f && p.y <= 12.f && p.x == q.x && p.z == q.z &&
                    std::abs(q.y - p.y - 3.07f) < .001f)
                    ++joints[{p.x, p.y, p.z}];
            }
        }
    }
    unsigned open = 0;
    for (auto &[p, count] : joints) {
        require(count == 2 || count == 3, "Pilier en double ou fissure au départ de la voûte");
        open += count == 2;
    }
    require(joints.size() == 189 * 4 && open == 16 * 2, "Inventaire des jonctions de Rivoli");
}
void fly(Session &g, bool altitude) {
    for (int i = 0; i < 720 && g.page == Page::Fly; ++i) {
        auto &f = g.f;
        double err = Rivoli::height[f.rush.next] - f.a.p.y;
        g.u = {altitude ? clamp(.24 * err - .074 * f.a.v.y, -.32, .32) : 0., 0, 0, 1};
        g.tick(1. / 60., false);
    }
}
// Drive the Sport controller with stick inputs. Never place the drone on a gate.
void pilot(Session &g, int stop = 4) {
    for (int i = 0; i < 14400 && g.page == Page::Fly && g.f.rush.next < stop; ++i) {
        const auto &track = g.f.rush.route();
        V delta = track.gates[g.f.rush.next] - g.f.a.p;
        double lateral = glm::dot(delta, track.right()), drift = glm::dot(g.f.a.v, track.right());
        g.u = {clamp(.38 * delta.y - .077 * g.f.a.v.y, -.75, .75), 0.,
               clamp(.12 * lateral - .035 * drift, -.65, .65), .74};
        if (track.circuit())
            g.u = referenceCircuit(g.f, .74);
        else if (track.bent())
            g.u = referenceTurn(g.f, .74);
        g.tick(1. / 60., false);
    }
}
void cityCourses(Session &g) {
    g.studioAuto = false;
    for (int id = 1; id < int(cityTrials.size()); ++id) {
        const auto &track = cityTrials[id];
        const auto &map = perthMap(!track.map);
        for (int i = 0; i < track.markCount(); ++i) {
            V target = track.mark(i);
            require(!map.intersects(target - 3. * track.markNormal(i), target, V(.25)), "Départ obstrué");
            if (i && !track.circuit())
                require(!map.intersects(track.gates[i - 1], target, V(.25)), "Secteur obstrué");
            for (int k = 0; k < 16; ++k) {
                double angle = 2. * pi * k / 16.;
                V edge = target + track.markRadius(i) * (cos(angle) * up + sin(angle) * glm::cross(track.markNormal(i), up));
                require(!track.outside(edge), "Anneau hors du couloir chronométré");
                require(edge.y > .25 && !map.intersects(target, edge, V(.25)), "Anneau obstrué");
            }
        }
        auto prior = g.bestTimes;
        LaunchSettings settings;
        settings.map = track.map;
        settings.engine = LaunchSettings::gl;
        settings.activity = 3;
        settings.trial = id;
        settings.hud = 0;
        launchOpenGL(g, settings);
        require(g.f.rush.course == id && g.f.paris == !track.map && g.f.perth && g.f.mode == SPORT && g.hud &&
                    g.camera == 1 && !g.windEnabled(),
                "Mauvais défi au lancement");
        // The two Tuileries courses start on the same long straight.
        // Allow time to reach the bend before checking the missed gate.
        const int straightSeconds = track.tunnel() || track.cathedral() ? 40 : 10;
        for (int i = 0; i < straightSeconds * 60 && g.page == Page::Fly; ++i) {
            g.u = {0, 0, 0, .74};
            g.tick(1. / 60., false);
        }
        require(track.circuit() ? (g.f.crashed || g.f.drillMiss) :
                g.f.drillMiss && g.f.cause == "Porte manquée" && g.f.rush.next == 1, "Porte non contrôlée");
        if (inSequence(g.page))
            g.key(SDLK_RETURN); // A physical crash plays the impact sequence before the result.
        require(g.page == Page::Result, "Pas de bilan après le premier échec");
        g.key(SDLK_RETURN);
        for (int sector = 1; sector <= 2; ++sector) {
            pilot(g, sector + 1);
            require(g.page == Page::Fly && g.f.rush.cleared() == sector, "Secteur inaccessible");
            g.key(SDLK_R);
            require(g.f.rush.course == id && g.f.rush.first == sector && g.log.assisted && g.f.rush.start < 0,
                    "Reprise du mauvais secteur");
            pilot(g);
            require(g.f.done && !g.f.crashed && g.bestTimes == prior, "Entraînement classé ou bloqué");
            g.key(SDLK_RETURN);
        }
        pilot(g);
        const auto &clock = g.f.rush;
        double total = std::accumulate(clock.split.begin(), clock.split.end(), 0.);
        require(g.f.done && g.page == Page::Result && g.f.score() == 1000 && !g.f.beacon && g.saved &&
                    !g.log.assisted && total > 0 && abs(total - g.bestTimes[id]) < 1.e-8,
                "Chrono incomplet");
        prior[id] = g.bestTimes[id];
        require(g.bestTimes == prior, "Record d’un autre défi écrasé");
        auto saved = listLogs().front();
        Log log;
        require(saved.trial == id && saved.result == "passed" && saved.paris == !track.map &&
                    abs(saved.raceSeconds - total) < 1.e-7 && readLog(saved, log),
                "Relecture du défi");
        Review review;
        review.examine(log, saved);
        require(review.headline.starts_with(track.name()), "Mauvais bilan de course");
        for (int i = 0; i < 3; ++i)
            require(abs(saved.split[i] - clock.split[i]) < 1.e-7, "Temps de secteur perdu");
        g.box();
        g.key(SDLK_N);
        require(g.page == Page::Fly && g.f.rush.active && g.f.rush.course == id && g.f.rush.first == 0 &&
                    !g.log.assisted,
                "Relance du défi depuis la Blackbox");
        g.key(SDLK_F4);
        require(!g.f.rush.active && g.f.paris == !track.map && int(g.f.departure) == track.site &&
                    g.f.mode == GPS && g.windEnabled(),
                "Retour au mauvais départ");
        g.key(SDLK_F4);
        require(g.f.rush.active && g.f.rush.course == id, "Raccourci du défi local");
        g.key(SDLK_F4);
        std::cout << track.name() << " • " << track.length() << " m, " << total
                  << " s, reprise et relecture OK\n";
    }
}
} // namespace
int main(int argc, char **argv) {
    const auto &map = perthMap(true);
    (void)parisTraffic();
    const auto &galleries = map.metro.rivoliGalleries();
    require(galleries.ends.size() == 16, "Inventaire des débouchés de Rivoli");
    require(galleries.duplicates > 0, "Contrôle des piliers dupliqués inactif");
    pierJoints(map.metro);
    int rays = 0;
    for (auto portal : galleries.ends) {
        const V front(portal.front.x, 0., portal.front.y);
        const V inward(portal.axis.x, 0., portal.axis.y);
        const V across(-inward.z, 0., inward.x);
        for (double d : {1.5, 2.3, 3.35}) {
            for (double h : {1.8, 3.2, 5.3}) {
                V p = front + d * inward + (portal.ceiling - h) * up;
                if (map.intersects(p - .81 * across, p + .81 * across)) {
                    std::cerr << "Obstruction " << front.x << " " << front.z << " d=" << d << " h=" << p.y
                              << '\n';
                    throw std::runtime_error("Mur résiduel au débouché");
                }
                ++rays;
            }
        }
        V pier = front + .51 * inward + (portal.ceiling - 4.65) * up;
        require(map.intersects(pier - .78 * across, pier + .78 * across), "Pilier d’angle supprimé");
        V shop = front + 3.28 * inward + (portal.ceiling - 4.65) * up;
        require(map.intersects(shop - 1.6 * across, shop - 1.6 * across + .86 * inward) ||
                    map.intersects(shop + 1.6 * across, shop + 1.6 * across + .86 * inward),
                "Retour de boutique supprimé");
        V corner = front + 2.4 * inward + (portal.ceiling + 1.) * up;
        require(map.intersects(corner - .9 * across, corner + .9 * across), "Trou au-dessus du passage");
    }
    std::cout << "Rivoli • " << rays << " rayons libres aux 16 angles, " << galleries.duplicates
              << " triangles en double retirés, " << galleries.corrected.size() << " blocs corrigés\n";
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
    // Measure the relief itself, avoiding the wall behind it. The matching
    // clear ray on either side of the storefront also catches solid infill.
    const V front(2896.1, 0., -855.6046), west = glm::normalize(V(-2., 0., -1.));
    auto depth = [&](double along, double y, double a, double b) {
        V base = front + along * west + y * up, inward = glm::cross(west, up);
        return map.intersects(base + a * inward, base + b * inward, V(.009));
    };
    require(depth(4., 13.79, -1.1, -.53), "Saillie du balcon traversable");
    require(!depth(4., 13.79, -1.18, -.95), "Balcon trop avancé");
    require(depth(1.9, 8.6, 3.5, 3.794), "Montant de vitrine traversable");
    require(!depth(2.23, 8.6, 3.5, 3.794) && depth(2.23, 8.6, 3.794, 3.86), "Vitrage sans recul ou absent");
    V chimney(2886.0842, 32.6, -872.9784);
    require(map.intersects(chimney, chimney - .52 * up, V(.015)), "Souche de cheminée absente");
    Flight warm;
    warm.launchPerth();
    auto work = std::filesystem::path(argc > 1 ? argv[1] : ".work/rivoli-qa");
    work /= std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::filesystem::create_directories(work / "runs");
    std::filesystem::current_path(work);
    TrialClock r;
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
    require(g.f.done && g.bestTimes[0] == 0, "Reprise exclue du record");
    g.key(SDLK_RETURN);
    require(g.f.rush.first == 0 && !g.log.assisted, "Nouvelle tentative");
    fly(g, true);
    const auto &race = g.f.rush;
    require(g.f.done && !g.f.crashed && g.f.score() == 1000 && g.saved, "Arrivée");
    require(g.bestTimes[0] > 6 && g.bestTimes[0] < 8 &&
                abs(std::accumulate(race.split.begin(), race.split.end(), 0.) - g.bestTimes[0]) < 1.e-8,
            "Temps de secteur");
    auto saved = listLogs().front();
    Log copy;
    require(saved.trial == 0 && saved.paris && saved.result == "passed" &&
                abs(saved.raceSeconds - g.bestTimes[0]) < 1.e-7 && readLog(saved, copy),
            "Relecture de Rivoli");
    Review review;
    review.examine(copy, saved);
    require(review.headline.find("Rivoli") != std::string::npos, "Bilan confondu avec Iéna");
    g.box();
    g.key(SDLK_E);
    require(std::filesystem::is_directory("runs/partage"), "Export du fantôme au clavier");
    g.padKey(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    int files = 0;
    for (const auto &file : std::filesystem::directory_iterator("runs/partage")) {
        trial::Ghost ghost;
        require(trial::read(file.path(), ghost, 0) && ghost.split == g.f.rush.split,
                "Fantôme du mauvais parcours");
        ++files;
    }
    require(files == 2, "Export du fantôme à la manette");
    trial::Ghost reopened;
    const auto onDisk = trial::exportFile(copy, saved);
    require(!onDisk.empty() && trial::read(onDisk, reopened, 0) && reopened.split == race.split,
            "Les secteurs changent après relecture de la Blackbox");
    int track = -1;
    require(trial::importFile(onDisk, track) && track == 0, "Import de la course enregistrée");
    {
        Session next;
        next.trialGhost = trial::Imported;
        next.startRivoli();
        require(next.rival() == &next.imported && next.imported.split == race.split &&
                    !next.ghostPose(next.f),
                "Fantôme au départ avant le déclenchement du chrono");
        pilot(next, 1);
        const auto pose = next.ghostPose(next.f);
        require(pose && std::abs(pose->t - next.f.rush.elapsed(next.f.flying)) < 1.e-8,
                "Fantôme importé décalé à la première porte");
        next.trialGhost = trial::Off;
        require(!next.rival() && !next.ghostPose(next.f), "Fantôme encore présent après désactivation");
        next.trialGhost = trial::Own;
        require(next.rival() == &next.personal.best && next.personal.best.split == race.split,
                "Record personnel perdu au changement de référence");
        next.startRivoli(1);
        pilot(next, 2);
        const auto sector = next.ghostPose(next.f);
        require(sector && std::abs(sector->t - next.f.rush.elapsed(next.f.flying) - race.split[0]) < 1.e-8,
                "Le fantôme doit reprendre au deuxième secteur");
    }
    g.key(SDLK_ESCAPE);
    require(g.page == Page::Result, "Fermeture de la Blackbox");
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
    std::cout << "Rivoli • trois secteurs, " << g.bestTimes[0] << " s, reprise et relecture OK\n";
    cityCourses(g);
}
