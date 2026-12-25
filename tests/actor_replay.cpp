#include "blackbox.hpp"

using namespace ik;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

int main(int argc, char **argv) {
    Flight f;
    f.launchPerth(); // Load the city and its collision archive before moving into the test directory.
    check(argc == 2, "Dossier de test absent");
    std::filesystem::create_directories(argv[1]);
    std::filesystem::current_path(argv[1]);
    std::filesystem::create_directories("runs");
    Log log;
    f.flying = 1.;
    f.streetOffset = 2.;
    f.started = true;
    f.actorWeather = 0;
    f.actorLight = 1;
    log.push(f, {}, true);
    f.streetOffset += 5.;
    log.push(f, {}, true);
    check(log.frames.size() == 1, "Le temps au sol ne compte pas comme un vol");
    f.flying = 1.5;
    f.actorWeather = 1;
    f.actorLight = 2;
    log.push(f, {}, true);
    f.flying = 2.;
    log.push(f, {}, true);
    f.streetOffset += .75;
    f.crashed = true;
    f.cause = "Impact avec un véhicule";
    f.impactRpm = 0.;
    f.impactNormal = right;
    f.impactVelocity = 6. * right;
    log.push(f, {}, true);
    check(log.frames.size() == 3 && log.duration() == 1. && log.impact.valid(),
          "Choc à l’arrêt perdu ou horodatage dupliqué");
    check(log.save(f, Training{}, true), "Enregistrement du choc");
    const auto files = listLogs();
    check(!files.empty() && files.front().impactVelocity == f.impactVelocity, "Vitesse de l’obstacle perdue");
    Log loaded;
    check(readLog(files.front(), loaded), "Relecture du choc");
    for (Log *entry : {&log, &loaded}) {
        entry->play = .25;
        check(entry->at(Flight{}).streetTime() == 3.25 && entry->at(Flight{}).actorWeather == 0 &&
                  entry->at(Flight{}).actorLight == 1,
              "Décalage rétroactif des passants");
        entry->play = .75;
        check(entry->at(Flight{}).streetTime() == 8.75 && entry->at(Flight{}).actorWeather == 1 &&
                  entry->at(Flight{}).actorLight == 2,
              "Décalage après redécollage");
        entry->play = entry->duration();
        check(entry->at(Flight{}).streetTime() == 9.75, "Heure du choc perdue");
    }
    check(loaded.impact.valid() && glm::distance(loaded.impact.at(.12).p, log.impact.at(.12).p) < 1.e-6,
          "Rebond différent après rechargement");

    // Older files only had a single offset in the JSON sidecar.
    std::ifstream csv(files.front().base + ".csv");
    std::ofstream legacy("historique.csv");
    std::ofstream previous("meteo.csv");
    for (std::string line; std::getline(csv, line);) {
        line.resize(line.rfind(','));
        previous << line << '\n';
        legacy << line.substr(0, line.rfind(',', line.rfind(',') - 1)) << '\n';
    }
    previous.close();
    legacy.close();
    Record old;
    old.base = "historique";
    old.perth = old.paris = true;
    old.streetOffset = 4.;
    check(readLog(old, loaded) && loaded.at(Flight{}).streetTime() == 5., "Ancienne horloge de Paris");
    old.base = "meteo";
    Flight daylight;
    daylight.actorLight = 0;
    check(readLog(old, loaded) && loaded.at(daylight).streetTime() == 3. &&
              loaded.at(daylight).actorLight == 0, "Ancien vol avec météo");
}
