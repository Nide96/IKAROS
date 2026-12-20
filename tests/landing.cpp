#include "screens.hpp"
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
// Fixed points on the distributed IKP1 mesh. No artificial landing colliders.
constexpr V tower{24.862, 400, -153.873}, park{120.335, 400, -62.7344}, pier{91.5702, 400, -200.034};
constexpr V incline{-820.358, 400, -466.186}, steepRoof{145, 400, -93}, edge{-72.81, 400, -582};
Flight approachAt(V p, double height = 2.) {
    Flight f;
    f.launchPerth();
    auto s = perthMap().below(p, 500);
    require(bool(s), "Pas de surface dans le secteur");
    f.grounded = false;
    f.started = true;
    f.resting = Site::None;
    f.beacon = 17;
    f.env.breeze = false;
    f.a.p = s.point + up * height;
    f.select(GPS);
    f.rpm.fill(f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4 * f.c.maxN)));
    return f;
}
void descend(Flight &f, double gas, Log *log = nullptr) {
    for (int i = 0; i < 6 * 480 && !f.crashed && !f.grounded; i++) {
        f.tick({gas});
        if (log)
            log->push(f, {gas});
    }
}
void testStop(V p, Site kind, double gas, double heading, bool save) {
    Flight f = approachAt(p);
    auto s = f.groundBelow(3.);
    require(s.kind == kind, "Nature du support");
    f.a.q = glm::angleAxis(heading, up);
    require(f.approach(s) == Approach::Ready, "Approche dégagée");
    Log log;
    descend(f, gas, &log);
    require(f.grounded && !f.done && !f.crashed && f.resting == kind && f.stops == 1, "Posé urbain");
    require(f.beacon == 17 && f.score() == int(900. * 17 / 37), "Conserver le huit");
    require(abs(s.gap(f.a.p) - foot) < .001 && glm::dot(f.a.q * up, s.normal) > .99999,
            "Alignement des patins");
    require(f.a.rpm == 0 && glm::length(f.a.v) == 0 && f.force == 0 && f.amps == 0, "Moteurs arrêtés");
    const auto rest = f.a;
    auto elapsed = f.flying, discharge = f.mah;
    auto count = log.frames.size();
    for (int i = 0; i < 4800; i++) {
        f.tick({});
        log.push(f, {});
    }
    require(f.flying == elapsed && f.mah == discharge && f.a.p == rest.p && f.a.q == rest.q &&
                log.frames.size() == count && log.frames.back().a.rpm == 0,
            "Repos stationnaire, horloge en pause");
    if (save) {
        require(log.save(f, Training{}, true), "Sauvegarde du posé");
        auto records = listLogs();
        require(!records.empty(), "Journal de posé absent");
        auto item = records.front();
        Log loaded;
        require(item.perth && item.stops == 1 && item.resting == kind && item.result == "stopped" &&
                    readLog(item, loaded) && loaded.frames.back().a.rpm == 0,
                "Journal urbain illisible");
        Review rec;
        rec.examine(loaded, item);
        require(rec.headline.starts_with("Posé réussi"), "Le posé libre ne doit pas valider le huit");
    }
    for (int i = 0; i < 480; i++)
        f.tick({.52});
    require(!f.grounded && !f.crashed && f.resting == Site::None && f.a.p.y > rest.p.y + 1. &&
                f.mah > discharge && f.flying > elapsed && f.beacon == 17,
            "Redécollage au même endroit");
    std::cout << siteName(kind) << " • hauteur " << s.point.y << " m, pente "
              << glm::degrees(acos(s.normal.y)) << "°, contact " << f.landing << " m/s, reprise +"
              << f.a.p.y - rest.p.y << " m en 1 s\n";
}
// Exercise the real bindings, without requiring any physical controller.
void pilotInput() {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
    require(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation de SDL");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.name = "IKAROS Test Landing";
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    Session g;
    g.page = Page::Fly;
    g.camera = 1;
    g.f = approachAt(tower);
    g.radio.dev = SDL_OpenGamepad(id);
    require(g.radio.dev != nullptr, "Ouverture de la manette virtuelle");
    auto *js = SDL_GetGamepadJoystick(g.radio.dev);
    Flight approach = g.f;
    g.f = Flight{};
    g.f.launchPerth();
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true);
    SDL_UpdateJoysticks();
    g.padKey(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    require(g.f.departure == 1 && g.f.mode == GPS && g.f.grounded, "Site voisin par L1 + Droite");
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, false);
    g.r.profile(2);
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_DPAD_LEFT, true);
    SDL_UpdateJoysticks();
    g.padKey(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    require(g.r.lighting(true) == 2 && g.hud && g.f.mode == GPS && g.f.departure == 1,
            "L1 + Gauche passe à l’heure bleue sans masquer les instruments ni changer le vol");
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_DPAD_LEFT, false);
    g.key(SDLK_O);
    g.padKey(SDL_GAMEPAD_BUTTON_NORTH);
    require(g.page == Page::Photo && g.r.lighting(true) == 0 && g.r.cam.photo.light == 0,
            "Triangle en photo à Perth permet de retrouver la lumière classique");
    g.key(SDLK_O);
    g.key(SDLK_L);
    require(g.r.lighting(true) == 1 && g.page == Page::Fly, "Retour au soleil avec L");
    // Sample the neutral sticks after closing photo mode, as in the main loop.
    SDL_UpdateJoysticks();
    g.radio.nextScan = 100;
    g.radio.update(.016, .016);
    require(!g.radio.needCentre, "Reprise du pilotage au neutre après la photo");
    g.f = approach;
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_DPAD_UP, true);
    SDL_UpdateJoysticks();
    g.padKey(SDL_GAMEPAD_BUTTON_DPAD_UP);
    require(g.f.mode == SPORT && !g.instruments, "Sport par L1 + Haut en vol");
    g.radio.raw[3] = -1.;
    require(abs(g.radio.sticks(.016, SPORT).pitch - .22) < .001, "Précision Sport par L1");
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_DPAD_UP, false);
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
    SDL_UpdateJoysticks();
    require(g.radio.sticks(.016, SPORT).pitch == 1., "Pleine vitesse Sport");
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    SDL_UpdateJoysticks();
    require(g.radio.sticks(.016, SPORT).pitch == 0., "Freinage Sport par R2");
    g.radio.raw = {};
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    SDL_UpdateJoysticks();
    auto sport = g.f;
    descend(sport, g.radio.sticks(.016, SPORT).gas);
    require(sport.grounded && sport.resting == Site::Roof && !sport.crashed, "Posé Sport par L2");
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    SDL_UpdateJoysticks();
    g.padKey(SDL_GAMEPAD_BUTTON_DPAD_UP);
    require(g.f.mode == GPS && !g.instruments, "Retour GPS par L1 + Haut");
    SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
    SDL_UpdateJoysticks();
    g.padKey(SDL_GAMEPAD_BUTTON_DPAD_UP);
    require(g.instruments, "Télémétrie par Haut seul");
    V old = g.f.a.p;
    g.key(SDLK_N);
    require(g.f.a.p == old, "Changement de site interdit en vol");
    auto triangle = [&](bool precision) {
        SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, precision);
        SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_NORTH, true);
        SDL_UpdateJoysticks();
        require(g.radio.button(SDL_GAMEPAD_BUTTON_NORTH), "Bouton nord");
        g.padKey(SDL_GAMEPAD_BUTTON_NORTH);
        SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_NORTH, false);
        SDL_UpdateJoysticks();
    };
    triangle(true);
    require(g.camera == 4 && g.beforeVertical == 1, "Vue verticale depuis la FPV par L1 + Triangle");
    triangle(false);
    require(g.camera == 1, "Retour à la FPV par Triangle");
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    SDL_UpdateJoysticks();
    auto u = g.radio.sticks(.016, GPS);
    require(abs(u.gas + .255) < .001, "Descente douce par L2");
    descend(g.f, u.gas);
    require(g.f.grounded && g.f.resting == Site::Roof && !g.f.crashed, "Posé sur le toit par L2");
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    SDL_SetJoystickVirtualAxis(js, SDL_GAMEPAD_AXIS_LEFTY, -27000);
    SDL_UpdateJoysticks();
    g.radio.nextScan = 100;
    g.radio.update(.016, .016);
    u = g.radio.sticks(.016, GPS);
    for (int i = 0; i < 480; ++i)
        g.f.tick(u);
    require(g.f.a.p.y > 189. && !g.f.crashed && !g.f.grounded, "Redécollage par le stick gauche");
    g.radio.close();
    SDL_DetachVirtualJoystick(id);
    SDL_Quit();
    std::cout << "Manette SDL virtuelle • sites, Sport, précision, R2, vues, L2 et redécollage OK\n";
}
// From the normal spawn to the park, then the tower and back to the H.
// Feed only the four transmitter channels throughout this continuous flight.
void circuit() {
    Flight f;
    f.launchPerth();
    auto leg = [&](V target, double transit, Site site) {
        V from = f.a.p;
        int phase = 0;
        for (int i = 0; i < 480 * 165 && !f.crashed; i++) {
            if (!phase && f.a.p.y > transit - .35)
                phase = 1;
            if (phase == 1 && horiz(target - f.a.p) < .35 && horiz(f.a.v) < .28)
                phase = 2;
            V diff = (phase ? target : from) - f.a.p;
            V demand = diff * min(.87, 5. / max(.001, horiz(diff)));
            V nose = Flight::flatForward(f.a.q), lateral = glm::cross(nose, up);
            double gas = phase == 2 ? (f.a.p.y - target.y > 3. ? -.76 : -.21)
                                    : clamp(.38 * (transit - f.a.p.y), -.5, .83);
            f.tick({gas, 0., glm::dot(demand, lateral) / f.c.speed, glm::dot(demand, nose) / f.c.speed});
            if (f.grounded)
                break;
        }
        std::cout << "Escale " << siteName(f.resting) << " à " << f.flying << " s, distance " << f.dist
                  << " m, contact " << f.landing << " m/s, batterie " << f.battery() * 100 << " % " << f.cause
                  << std::endl;
        require(f.grounded && !f.crashed && !f.done && f.resting == site && horiz(f.a.p - target) < .6,
                "Vol entre deux escales");
        for (int j = 0; j < 480; j++)
            f.tick({});
    };
    leg(perthMap().below(park, 500.).point, 32., Site::Terrain);
    leg(perthMap().below(tower, 500.).point, 199., Site::Roof);
    leg(pontoon, 199., Site::Pad);
    require(f.stops == 2 && f.dist > 500. && f.battery() < 1.,
            "Deux escales et retour sans réinitialisation");
}
} // namespace
int main(int argc, char **argv) {
    const auto &m = perthMap();
    if (argc > 1) {
        // Vehicle and pedestrian contacts load their routes on the first flight tick.
        const auto root = std::filesystem::absolute(resource("."));
        require(SDL_setenv_unsafe("IKAROS_RESOURCES", root.c_str(), 1) == 0, "Racine des données");
        std::filesystem::create_directories(argv[1]);
        std::filesystem::current_path(argv[1]);
        std::filesystem::create_directories("runs");
    }
    pilotInput();
    circuit();
    testStop(tower, Site::Roof, -.21, .18, argc > 1);
    testStop({2.4, 400, -545.97}, Site::Roof, -.255, 1.08, false);
    testStop({47, 400, -490}, Site::Roof, -.21, -.51, false);
    testStop(park, Site::Terrain, -.54, .95, false);
    testStop(pier, Site::Deck, -.21, 3.10, false);
    testStop(incline, Site::Terrain, -.255, 1.9, false);
    auto f = approachAt(tower);
    f.beacon = Flight::totalBeacons;
    descend(f, -.21);
    require(f.grounded && !f.done && f.score() == 900, "Seul le ponton valide le retour du huit");
    for (int i = 0; i < 480; i++)
        f.tick({.5});
    descend(f, -.21);
    require(f.grounded && !f.crashed && f.stops == 2 && !f.done, "Deux posés consécutifs");
    f = approachAt(edge, .45);
    require(f.approach(f.groundBelow(1.)) == Approach::Edge, "Détecter un patin sans appui");
    descend(f, -.21);
    std::cout << "Bord " << f.a.p.x << " " << f.a.p.y << " " << f.a.p.z << " v " << f.landing << " g "
              << f.grounded << " " << f.cause << "\n";
    require(f.crashed && !f.grounded && f.cause == "Appui insuffisant", "Pas de posé dans le vide");
    f = approachAt(steepRoof);
    require(f.approach(f.groundBelow(3.)) == Approach::Slope, "Détecter pente raide");
    descend(f, -.21);
    require(f.crashed && !f.grounded, "Refuser pente forte");
    f = approachAt(tower, 1.);
    f.a.v = -up * 2.7;
    require(Radio::mix(f, true, .1).warning, "Alerte de proximité sur le toit");
    f.a.p.y += 8;
    require(!Radio::mix(f, true, .1).warning, "Alerte trop précoce");
    f = approachAt(park);
    descend(f, -1.);
    require(f.crashed && f.cause == "Atterrissage brutal" && f.landing > 1.65, "Impact vertical");
    f = approachAt(tower, foot - .0005);
    f.a.v = V(3., -.3, 0.);
    f.contact(f.a.p - f.a.v * step);
    require(f.crashed && !f.grounded && f.cause == "Atterrissage brutal", "Glissade rapide");
    f = approachAt(tower, .096);
    f.a.q = glm::angleAxis(.4, right);
    f.a.v = -up * .2;
    f.contact(f.a.p - f.a.v * step);
    require(f.crashed && f.cause == "Attitude instable", "Approche inclinée");
    f = approachAt(tower, foot - .0005);
    f.a.v = up * .35;
    f.contact(f.a.p - up * .15);
    require(f.crashed && !f.grounded, "Traversée du toit par-dessous");
    require(!m.below({76, 2, -75}, 5.) && !m.below({47, 2, -75}, 5.), "Passage sous le pont et eau libre");
    std::cout << "Rebords, pente, chocs, plafond, eau, redécollages, alerte SDL simulée et journal OK\n";
}
