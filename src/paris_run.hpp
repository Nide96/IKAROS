#pragma once
namespace ik {
// Only the benchmark scripts the camera. The gallery's timed lap uses
// the same 480 Hz flight controller and collisions as a manual attempt.
inline void parisView(Session &g, double seconds) {
    auto &f = g.f;
    g.timer = f.flying = seconds;
    g.camera = 1;
    f.grounded = false;
    f.started = true;
    f.a.rpm = 10800;
    V front;
    if (seconds < 20.) {
        double t = seconds * pi / 10.;
        f.a.p = seineLap(t);
        f.a.v = (seineLap(t + .001) - seineLap(t - .001)) * (pi / .02);
        front = glm::normalize(f.a.v);
        f.beacon = std::min(36, 1 + int(seconds * 1.8));
    } else {
        double t = seconds - 20.;
        f.a.p = V(-248 + 34. * t, 83. + 6. * t, -66. - 49. * t);
        f.a.v = V(34, 6, -49);
        front = glm::normalize(eiffel + up * 85. - f.a.p);
        f.beacon = Flight::totalBeacons;
    }
    f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
}
// A separate 30 s route keeps the original Iena benchmark comparable.
// Move parallel to the street, looking slightly towards the right bank shops.
inline void rivoliView(Session &g, double seconds) {
    constexpr V along(.89396337, 0, .44814004), across(.44814004, 0, -.89396337);
    constexpr V origin(2911.326, 0, -841.765);
    auto &f = g.f;
    g.timer = f.flying = seconds;
    g.camera = 1;
    f.grounded = false;
    f.started = true;
    f.a.rpm = 10800;
    double phase = seconds * pi / 10.;
    f.a.p = origin + (390. - 26. * seconds) * along + (-5.3 + 2.6 * sin(phase)) * across +
            (16. + 4. * cos(phase)) * up;
    f.a.v = -26. * along + (.26 * pi * cos(phase)) * across - (.4 * pi * sin(phase)) * up;
    V front = glm::normalize(-along + (.52 + .20 * cos(phase)) * across + .023 * up);
    f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
}
// Render reproducible in-engine frames, including a real flight through Iéna.
inline void parisGallery(int w, bool facades = false) {
    int h = w * 9 / 16;
    Offscreen off;
    off.init(w, h);
    Session g;
    g.init();
    auto shot = [&](const char *name) {
        g.draw(w, h);
        check(glGetError() == GL_NO_ERROR, "Rendu de Paris");
        capture(w, h, std::string("captures/paris-") + name + ".png");
        std::cout << name << " • " << g.r.terrainTriangles[0] << " + " << g.r.terrainTriangles[1]
                  << " triangles\n";
    };
    g.preferHighPerth = true;
    for (int i = 0; i < 3; i++)
        g.key(SDLK_DOWN);
    check(g.chosen == 8, "Sélection de Paris");
    if (!facades) {
        shot("menu");
        g.select();
        check(g.f.paris && g.f.freeFly && g.f.grounded, "Départ à Paris");
        shot("depart");
        for (unsigned i = 1; i <= parisSites.size(); ++i) {
            g.key(SDLK_N);
            check(g.f.paris && g.f.departure == i % parisSites.size(), "Changement de site");
        }
        g.key(SDLK_C);
        g.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
        check(g.autoFly && g.f.paris, "Démo d’Iéna");
        for (int i = 0; i < 480 * 90 && !g.f.done && !g.f.crashed; ++i) {
            g.f.tick(g.f.tutor());
            if (i == 480 * 13) {
                g.timer = g.f.flying;
                shot("circuit");
            }
        }
        check(g.f.done && g.f.beacon == Flight::totalBeacons, "Arrivée d’Iéna");
    }
    g.reset(true, false, -1, true, true);
    g.camera = 1;
    g.hud = false;
    g.f.grounded = false;
    g.f.started = true;
    auto view = [&](const char *name, V eye, V target, int light = 1) {
        g.r.cityLight = light;
        V front = glm::normalize(target - eye);
        g.f.a.p = eye;
        g.f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
        shot(name);
    };
    if (facades) {
        g.r.profile(2, 100);
        view("rivoli", {2848, 17, -866}, {2813, 17, -897});
        view("persiennes", {2861.67, 18, -861.67}, {2866.15, 18, -870.6}, 0);
        view("arcades", {2688, 9.3, -945}, {2701, 11, -953});
        view("galerie", {2680.6, 9.25, -966.45}, {2706.6, 9.6, -953.7});
        view("tuileries", {2922, 24, -812}, {2851, 16, -871});
        view("meurice", {2799, 11.1, -889}, {2782, 15, -911}, 2);
        view("rue", {390, 18, 231}, {294, 18, 137});
        view("rue-bleue", {397, 12.2, 239}, {294, 14, 137}, 2);
        view("chatelet", {4163, 18, -209}, {4196, 21, -196}, 0);
        view("ferronnerie", {3749, 20, -448}, {3736, 21, -458}, 0);
        view("samaritaine", {4003, 20, -296}, {3995, 21, -280}, 0);
        view("hotel", {2805, 14.5, -886}, {2787.3, 17, -909});
        view("colonnade", {3745, 18, -434}, {3758, 20, -492});
        view("toits", {513, 66, 182}, {249, 97, -181});
        view("opera", {3414, 14, -1206}, {3438, 19, -1309});
        // Check a street-level launch and both transitions of the texture array.
        g.r.profile(1, 100);
        view("rivoli-equilibre", {2848, 17, -866}, {2813, 17, -897});
        g.r.profile(2, 100);
        g.reset(true, false, -1, true, true);
        g.f.launchParis(16);
        g.hud = true;
        shot("depart-rivoli");
        g.home();
        return;
    }
    view("seine", {-58, 46, -101}, {262, 97, -228});
    view("chaillot", {-84, 53, -555}, {337, 116, -156});
    view("bir-hakeim", {-302, 4, 191}, {-184, 16, 100});
    view("toits", {513, 66, 182}, {249, 97, -181});
    view("ile", {-659, 101, 638}, {-114, 65, 56});
    view("rue", {390, 18, 231}, {294, 18, 137});
    view("soir", {46, 29, -284}, {327, 96, -172}, 2);
    view("panorama", {-385, 363, 609}, {180, 129, -210});
    view("rue-bleue", {397, 12.2, 239}, {294, 14, 137}, 2);
    view("concorde", {2374, 45, -854}, {2284, 17, -955});
    view("grand-palais", {1827, 119, -807}, {1632, 35, -1038});
    view("orsay", {2702, 49, -502}, {2675, 21, -344});
    view("carrousel", {3127, 15, -529}, {3158.6, 16, -517.6});
    view("louvre", {3266, 50, -475}, {3374, 18, -436});
    view("pont-neuf", {3580, 53, -112}, {3910, 14, 18});
    view("notre-dame", {4196, 54, 377}, {4382, 39, 469});
    view("cite", {4557, 121, 811}, {4305, 23, 393});
    view("pantheon", {4010, 69, 1171}, {4110, 65, 1217});
    view("garnier", {3109, 43, -1524}, {3076, 35, -1650});
    view("saint-denis", {4606.8, 20, -1368.2}, {4616.8, 20, -1402.2});
    view("saint-martin", {4818, 15, -1293}, {4833.9, 17, -1328.});
    view("montmartre", {3908, 143, -3139}, {3923, 121, -3298});
    view("montparnasse", {2370, 269, 1639}, {337, 125, -156});
    g.r.profile(2, 125);
    view("pyramide", {3318, 15, -468}, {3374, 18, -435}, 2);
    view("parvis", {4239, 23, 403}, {4357, 39, 456}, 2);
    view("saint-louis", {4581, 29, 608}, {4363, 32, 456}, 2);
    g.r.profile(0);
    view("eco", {277, 19, -429}, {337, 101, -156}, 0);
    g.home();
    check(!g.f.paris && !g.f.perth, "Retour au Val d’Or");
}
} // namespace ik
