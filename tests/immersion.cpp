#include "screens.hpp"
using namespace ik;

static Flight impact(V velocity, Q q = {1, 0, 0, 0}) {
    Flight f;
    f.a = {{7, .078, -60}, velocity, q, 8300};
    f.force = f.amps = 7;
    f.rpm.fill(8300);
    f.thrust.fill(1.75);
    f.grounded = false;
    f.contact({7, .24, -60});
    return f;
}
static Immersion sink(const Flight &f) {
    Immersion water;
    water.start(f.a, f.w, f.c.totalMass(), f.c.arm, f.waterRpm);
    return water;
}
static bool stable() {
    // Les vitesses les plus élevées éprouvent l'intégrateur hors enveloppe de vol.
    for (double mass : {.23, .665, 1.83})
        for (double arm : {.065, .084, .15})
            for (double angle : {0., .35, 1.3, 1.67, 2.4, pi})
                for (V v : {V(0, -.8, 0), V(8, -7, 4), V(56, -1, -8), V(-9, -47, 0), V(-88, -68, 12),
                            V(-6, -133, 5)}) {
                    Pose p{{6, foot, -60}, v, glm::angleAxis(angle, glm::normalize(V(1, 0, .7))), 5600};
                    p.p.y = -lowerPoint(p.q, arm).y;
                    Immersion water;
                    water.start(p, V(3, 8, -2), mass, arm, p.rpm);
                    if (water.poses.size() != Immersion::ticks + 1)
                        return false;
                    for (auto &a : water.poses) {
                        double speed = glm::length(a.v);
                        if (!std::isfinite(glm::length(a.p) + speed + glm::length(a.q)) ||
                            speed > glm::length(v) + 3. || abs(glm::length(a.q) - 1) > 1.e-7)
                            return false;
                    }
                }
    return true;
}
static void plunge(Session &s) {
    s.reset(true);
    s.f.grounded = false;
    s.f.started = true;
    s.f.a.p = {-1.6, 4.7, -32.};
    s.f.a.v = {6, -2, -8.};
    s.f.a.q = glm::angleAxis(-.13, right) * glm::angleAxis(.16, ahead);
    s.f.select(ACRO);
    s.u.gas = -1;
    for (int i = 0; i < 180 && s.page == Page::Fly; i++)
        s.tick(1. / 60., false);
}
int main() {
    int errors = 0;
    auto check = [&](bool ok, const char *msg) {
        std::cout << (ok ? "PASS " : "FAIL ") << msg << "\n";
        errors += !ok;
    };
    Flight gentle = impact({0, -.81, 0}), fast = impact({5, -8, -6}),
           tilted = impact({0, -1., -.2}, glm::angleAxis(.93, ahead));
    check(gentle.crashed && gentle.inWater() && gentle.cause == "Amerrissage" && gentle.waterRpm == 8300 &&
              gentle.landing == .81 && abs(gentle.a.p.y - foot) < 1.e-9 && gentle.a.rpm == 0 &&
              gentle.force == 0 && gentle.amps == 0,
          "Contact interpolé, vitesse mémorisée et coupure électrique");
    check(tilted.inWater() && abs(tilted.a.p.y - foot * cos(.93) - tilted.c.arm * sin(.93)) < 1.e-9 &&
              abs((tilted.a.p + lowerPoint(tilted.a.q, tilted.c.arm)).y) < 1.e-9,
          "Premier point immergé avec inclinaison");
    Flight prop = impact({1, -3, 2}, glm::angleAxis(1.4, ahead));
    check(prop.inWater() && abs(prop.a.p.y - (prop.c.arm + .063) * sin(1.4) + .02 * cos(1.4)) < 1.e-9,
          "Le disque d'hélice devance le patin en forte inclinaison");
    Flight dry;
    dry.a.p = {500, .01, -60};
    dry.contact(dry.a.p + up);
    check(dry.crashed && !dry.inWater() && dry.cause == "Relief", "La berge reste un obstacle solide");
    auto a = sink(gentle), b = sink(fast);
    check(a.valid() && b.valid() && a.lens > a.entry && a.lens > .056 && a.lens < .11 && b.lens < a.lens &&
              a.intensity < b.intensity,
          "La gerbe et le passage de la lentille dépendent des vitesses");
    check(a.at(0.).rpm == 8300 && a.at(.22).rpm < 5 && a.at(.4).p.y < -.1 && a.at(1.9).p.y < a.at(.4).p.y &&
              b.at(.24).p.x > fast.a.p.x && b.at(.24).p.z < fast.a.p.z && glm::length(b.at(.24).v) < 2.,
          "Inertie des hélices, freinage, dérive et immersion");
    check(stable(), "324 combinaisons de masse, bras, vitesse et orientation restent bornées");
    Immersion invalid;
    invalid.start(gentle.a, {}, .665, .084, std::numeric_limits<double>::quiet_NaN());
    check(!invalid.valid(), "Rejet du régime non fini");
    Plume plume;
    bool finite = true;
    for (int profile : {0, 1, 2})
        for (double t : {.04, .21, .6}) {
            plume.build({&b, t}, profile, F(8, 1, -57), X);
            finite &= !plume.vertices.empty();
            for (auto &v : plume.vertices)
                finite &= std::isfinite(glm::length(v.p) + glm::length(v.uv) + glm::length(v.detail));
        }
    plume.build({&b, 2.2}, 2, F(8, 1, -57), X);
    check(finite && plume.vertices.empty(), "Gouttes bornées sur les trois profils puis extinction");
    check(Radio::mix(fast, false, 0, true, 0).low > Radio::mix(gentle, false, 0, true, 0).low &&
              Radio::mix(gentle, false, 0, true, 0).low > Radio::mix(gentle, false, 0, false, .3).low &&
              !Radio::mix(gentle, false, 0, false, .8).low,
          "Amplitude et amortissement de la consigne haptique");
    auto sound = [&](const Immersion &event, bool fpv, double time) {
        Sound audio;
        audio.follow({&event, time});
        std::array<float, 19200> stereo{};
        audio.synth(stereo.data(), 9600, fast, false, fpv, .95, 0);
        double energy = 0;
        for (float x : stereo) {
            if (!std::isfinite(x) || abs(x) >= 1)
                return -1.;
            energy += x * x;
        }
        return sqrt(energy / stereo.size());
    };
    double low = sound(a, false, 0), high = sound(b, false, 0), tail = sound(b, false, 1.3),
           silent = sound(b, true, 1.3);
    std::cout << "Audio RMS faible / fort / fin / perte FPV  " << low << " / " << high << " / " << tail
              << " / " << silent << "\n";
    check(high > low && low > tail && tail > 0 && silent == 0,
          "Audio stéréo sans écrêtage, filtrage et perte du signal");
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("local");
    Session s;
    plunge(s);
    check(s.page == Page::Splash && s.f.inWater() && s.saved && s.immersion() && !s.sound.impact,
          "Pas de bilan prématuré, choc enregistré");
    if (errors && s.page != Page::Splash)
        return 1;
    auto flight = s.f.flying, charge = s.f.mah;
    auto n = s.log.frames.size();
    s.tick(.22, false);
    auto pose = s.immersion().pose();
    s.key(SDLK_O);
    s.tick(2.5, false);
    check(s.page == Page::Photo && s.immersion().pose().p == pose.p, "Arrêt sur la gerbe en mode photo");
    s.key(SDLK_ESCAPE);
    s.tick(2., false);
    check(s.page == Page::Result && s.log.frames.size() == n && s.f.flying == flight && s.f.mah == charge,
          "Bilan différé, temps de vol, charge et télémétrie inchangés");
    auto files = listLogs();
    Log loaded;
    if (files.empty() || !readLog(files.front(), loaded) || !loaded.water.valid())
        return 1;
    auto record = files.front();
    check(abs(loaded.replayLength() - s.log.duration() - Immersion::length) < 1.e-6 &&
              glm::distance(loaded.water.at(.22).p, pose.p) < 1.e-4,
          "Relecture persistante de l'impact à 480 Hz");
    record.waterRpm = -1;
    Log old;
    check(readLog(record, old) && old.water.valid() && old.water.poses.front().rpm > 0,
          "Reconstitution des journaux antérieurs");
    s.key(SDLK_J);
    s.key(SDLK_P);
    s.playback().play = s.playback().duration();
    s.rate = .25;
    s.tick(.88, false);
    check(s.page == Page::Replay && s.immersion() && glm::distance(s.immersion().pose().p, pose.p) < 1.e-8,
          "Même position en relecture à 0,25×");
    s.key(SDLK_SPACE);
    s.tick(.38, false);
    check(s.rate == 0 && s.sound.waterTime < 0 && abs(s.immersion().time - .22) < 1.e-8,
          "Pause de relecture et du son d'eau");
    s.key(SDLK_LEFT);
    check(!s.immersion(), "Revenir avant le choc retire la gerbe");
    plunge(s);
    s.key(SDLK_BACKSPACE);
    check(s.page == Page::Pause && !s.f.inWater() && !s.log.water.valid() && s.log.assisted,
          "Reprise avant le choc");
    plunge(s);
    s.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    check(s.page == Page::Result, "Croix ouvre le bilan immédiatement");
    plunge(s);
    s.padKey(SDL_GAMEPAD_BUTTON_WEST);
    check(s.page == Page::Fly && !s.f.crashed && !s.immersion() && !s.log.water.valid(),
          "Carré redémarre directement");
    return errors ? 1 : 0;
}
