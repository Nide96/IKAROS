#include "screens.hpp"
using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

int main(int argc, char **argv) {
    auto work = std::filesystem::path(argc > 1 ? argv[1] : ".work/acro-test");
    std::filesystem::create_directories(work / "local");
    std::filesystem::current_path(work);
    Sticks u{.02, -.3, .46, .22};
    AcroProfile original, p;
    for (int i = 0; i < 4; ++i) {
        double scale = preset(Params{}, i).rates;
        check(original.command(u, scale) == V(-u.pitch * 9.3, -u.yaw * 5.25, -u.roll * 9.3) * scale,
              "Rotation historique des quatre châssis");
    }
    p.rate = {640, 450, 180};
    p.expo = {60, 15, 0};
    p.inverted[0] = true;
    p.throttle = 1;
    p.tilt = 25;
    p.fov = 90;
    check(p.valid() && p.raw(false) && !original.raw(false) && original.raw(true), "Gaz du profil");
    check(glm::length(glm::degrees(p.command({0, 1, 1, 1}, 1.44)) - V(-450, -180, 640)) < 1e-8,
          "Vitesse de chaque axe et inversion");
    check(p.command({}, 1.) == V(0), "Neutre");
    Calibration cal;
    Axes half{.55, -.55, .55, -.55};
    auto baseline = cal.process(half), old = cal.acroSticks(half, original), tuned = cal.acroSticks(half, p);
    check(old.roll == baseline.roll && old.pitch == baseline.pitch && old.yaw == baseline.yaw &&
              old.gas == baseline.gas && old.gas == tuned.gas && tuned.roll < old.roll &&
              tuned.pitch > old.pitch && tuned.yaw > tuned.pitch,
          "Réponse indépendante par axe");
    Flight a;
    a.grounded = false;
    a.a.p.y = 200;
    a.env.breeze = false;
    for (Mode mode : {GPS, ALT, ANGLE, SPORT, ACRO}) {
        a.select(mode);
        Flight b = a, ref = a;
        b.acro = p;
        if (mode == ACRO) {
            b.acro = {};
            b.acro.tilt = p.tilt;
            b.acro.fov = p.fov;
        }
        for (int i = 0; i < 960; ++i) {
            Sticks input{.005, .05 * sin(i * .04), .12 * sin(.05 * i), -.07 * cos(i * .038)};
            b.tick(input);
            ref.tick(input);
            check(b.a.p == ref.a.p && b.a.q == ref.a.q && b.w == ref.w && b.rpm == ref.rpm,
                  "La caméra doit laisser la trajectoire intacte, les autres modes aussi");
        }
        for (int terrain = 0; terrain < 3; ++terrain) {
            Camera cam;
            cam.aim(a.a, 0, 1.6f, false, 1, {}, {}, terrain != 0, mode, terrain == 2, false, {}, p);
            if (mode == ACRO)
                check(cam.fov == 90 && abs(cam.dir.y - sinf(glm::radians(25.f))) < 1e-5,
                      "Angle et objectif Acro sur les trois cartes");
            else
                check(cam.fov == 79 && abs(cam.dir.y - sinf(.113f)) < 1e-5, "FPV hors Acro");
        }
    }
    Flight raw = a, centered = a;
    raw.acro.throttle = 1;
    for (int i = 0; i < 240; ++i) {
        raw.tick({});
        centered.tick({});
    }
    check(raw.a.v.y > centered.a.v.y + 1, "Gaz bruts en vol");
    // A resumed 480 Hz flight already owns a separate copy of the controls.
    // Exercise send() synchronously without relying on scheduling jitter.
    PhysicsClock clock;
    Training lesson;
    clock.send(a, lesson, {}, false, true);
    clock.send(a, lesson, {}, false, false);
    a.acro = p;
    clock.send(a, lesson, {}, false, true);
    check(clock.state.f.acro == p && clock.state.f.mode == ACRO, "Profil transmis à la reprise");
    a.select(GPS);
    clock.send(a, lesson, {}, false, true);
    check(clock.state.f.mode == GPS, "Retour au GPS");
    clock.stop();
    Session g;
    g.page = Page::Pause;
    g.key(SDLK_K);
    g.key(SDLK_TAB);
    g.key(SDLK_RIGHT);
    check(g.acroTab && g.radio.acro().tilt == 7, "Onglet Acro depuis la pause");
    g.radio.acro() = p;
    check(g.radio.saveAcro(), "Enregistrement du profil clavier");
    Radio other;
    other.readAcro();
    check(other.acro() == p, "Restauration à la prochaine session");
    g.acroRow = 2;
    g.key(SDLK_K);
    check(g.radio.acro().rate[0] == 0 && !g.radio.acro().inverted[0] && g.radio.acro().rate[1] == 450,
          "Réinitialiser uniquement la ligne choisie");
    g.key(SDLK_ESCAPE);
    g.key(SDLK_ESCAPE);
    check(!g.acroTab && g.page == Page::Pause, "Retour à la pause");
    std::ofstream(other.acroPath()) << "IKA1 10 0 1\n30 12 0\n";
    other.readAcro();
    check(other.acro() == original, "Profil tronqué ignoré");
    std::filesystem::remove(other.acroPath());
    std::cout << "Acro • axes, caméra, gaz, réglages et 4 800 pas de vol vérifiés\n";
}
