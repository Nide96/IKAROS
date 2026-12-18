#pragma once
// The long cut follows the same flight physics and controls as the interactive game.
// Times are on the edit timeline. Every run advances on the 480 Hz simulation clock.
namespace ik::challenge {
constexpr int tourDuration = 108;
struct Showcase {
    Session &g;
    int scene = -1, ticks = 0;
    double wetRate = 1;
    double minRoll = 1;
    bool landed = false, rooftop = false, dunked = false;
    int score = 0;
    explicit Showcase(Session &s) : g(s) {}

    void fresh(bool city = false) {
        g.tuning = Params{};
        g.reset(true, false, -1, city);
        g.f.env.breeze = false;
        g.camera = 0;
        g.hud = g.guide = g.instruments = false;
        g.r.cam.photo = Photo{};
        g.r.cityLight = 1;
        g.solarTime = 0;
        g.lastGate = -100;
        g.saved = true;
        g.radio.head = F2(0);
        ticks = 0;
    }
    void air(V p, Mode mode = GPS, double yaw = 0) {
        auto &f = g.f;
        f.grounded = false;
        f.started = true;
        f.resting = Site::None;
        f.a.p = p;
        f.a.q = glm::angleAxis(yaw, up);
        f.select(mode);
        f.rpm.fill(f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4 * f.c.maxN)));
        f.a.rpm = f.rpm[0];
    }
    void begin(int at) {
        scene = at;
        switch (at) {
        case 0:
            fresh();
            air({-1., 8.5, -30});
            break;
        case 5:
            fresh();
            g.page = Page::School;
            break;
        case 9:
            fresh();
            g.reset(false, true);
            g.guide = g.hud = true;
            g.saved = true;
            break;
        case 35:
            if (!landed || g.log.frames.size() < 500)
                throw std::runtime_error("Slalom incomplet");
            g.page = Page::Result;
            g.box();
            break;
        case 39:
            g.replay();
            g.rate = .5;
            g.camera = 2;
            g.hud = true;
            break;
        case 43:
            fresh();
            g.guide = true;
            g.page = Page::Workshop;
            g.dial = 0;
            break;
        case 47:
            fresh();
            g.rig = 0;
            air({17., 3.2, -79.});
            g.page = Page::Photo;
            g.photoFrom = Page::Fly;
            g.r.cam.photo.instant = 3.25f;
            break;
        case 53:
            fresh();
            air({-1, 18, -34}, ACRO);
            g.f.a.v = {0, 0, -6};
            break;
        case 59:
            fresh();
            air({-1.6, 4.7, -32.}, ACRO);
            g.f.a.v = {6, -2, -8};
            g.f.a.q = glm::angleAxis(-.13, right) * glm::angleAxis(.16, ahead);
            break;
        case 64:
            fresh(true);
            air({170, 124, 111}, GPS, .24);
            break;
        case 70:
            fresh(true);
            air({869, 13, -451}, GPS, 1.20);
            break;
        case 76: {
            fresh(true);
            auto s = perthMap().below({24.862, 400, -153.873}, 500);
            if (s.kind != Site::Roof)
                throw std::runtime_error("Toit introuvable");
            air(s.point + 2.55 * up, GPS, .18);
            break;
        }
        case 84:
            fresh(true);
            air({74, 2.7, -10});
            break;
        case 90:
            fresh(true);
            air({74, 2.7, 99}, SPORT);
            g.r.cityLight = 2;
            break;
        case 102:
            fresh(true);
            air({164, 114, 110}, GPS, .18);
            g.r.cityLight = 2;
            break;
        }
    }

    void advance(double to) {
        auto &f = g.f;
        int target = int(std::lround(to * hz));
        while (ticks < target && !f.done && !f.crashed) {
            double time = double(ticks) / hz;
            Sticks u{};
            switch (scene) {
            case 0:
                u.pitch = .47;
                break;
            case 9:
                u = f.tutor();
                break;
            case 53:
                u = time < 1.     ? Sticks{.035, 0, 0, 0}
                    : time < 1.96 ? Sticks{0, 0, .70, 0}
                                  : Sticks{.185, 0, 0, 0};
                break;
            case 59:
                u.gas = -1;
                break;
            case 64:
                u = {.10, 0, -.96, .29};
                break;
            case 70:
                u.pitch = .65;
                break;
            case 76:
                u.gas = time < 5.6 ? -.21 : .84;
                break;
            case 84:
                u.pitch = .59;
                break;
            case 90:
                u.pitch = 1;
                break;
            case 102:
                u = {.32, 0, -.89, .2};
                break;
            }
            int passed = f.passed;
            f.tick(u);
            g.u = u;
            ++ticks;
            if (f.passed != passed)
                g.lastGate = g.timer;
            if (scene == 53)
                minRoll = min(minRoll, (f.a.q * up).y);
            if (scene == 76 && f.grounded && f.resting == Site::Roof)
                rooftop = true;
            if (scene == 9 || scene == 53 || scene == 59)
                g.log.push(f, u);
            if (f.crashed && !(scene == 59 && f.inWater()))
                throw std::runtime_error("Incident " + f.cause);
            if (f.done) {
                landed = f.grounded && f.passed == 3;
                score = f.score();
                break;
            }
        }
    }
    // A replay, unlike an ordinary camera cut, uses the simulator's journal and interpolation.
    void replayAt(double time, double speed, int camera) {
        g.page = Page::Replay;
        g.returnPage = Page::Result;
        g.camera = camera;
        g.rate = speed;
        g.log.play = std::min(time, g.log.replayLength());
    }
    void pose(double t) {
        constexpr int cuts[]{0, 5, 9, 35, 39, 43, 47, 53, 59, 64, 70, 76, 84, 90, 102};
        int at = 0;
        for (int next : cuts)
            if (t >= next)
                at = next;
        if (scene != at)
            begin(at);
        g.timer = t;
        auto &p = g.r.cam.photo;
        double s = t - scene;
        switch (scene) {
        case 0:
            advance(s + 2);
            g.camera = 3;
            p.composition = 1;
            p.angle = float(.39 - .117 * s);
            p.distance = float(.57 + .14 * s + .044 * s * s);
            p.elevation = float(-.033 + .042 * s);
            break;
        case 5:
            g.subject = s < 1.0 ? 0 : s < 1.85 ? 3 : s < 2.58 ? 4 : 5;
            break;
        case 9:
            advance(s < 20 ? s : 24.55 + s - 20);
            g.camera = s < 6.45 ? 0 : s < 12.93 ? 1 : s < 15.36 ? 2 : s < 20 ? 1 : 0;
            g.hud = s < 6.45;
            g.instruments = s > 1.3 && s < 5.7;
            if (s >= 20) {
                g.camera = 3;
                p.composition = 0;
                p.angle = float(.92 - .13 * (s - 20));
                p.distance = float(2.75 - .32 * (s - 20));
                p.elevation = float(.86 - .68 * sm(20., 25., s));
            }
            break;
        case 35:
            g.boxTime = g.archive.duration() * sm(.04, 3.98, s);
            break;
        case 39:
            g.archive.play = 10.72 + .5 * s;
            break;
        case 43:
            g.rig = s < 1 ? 0 : s < 2 ? 1 : s < 3 ? 2 : 3;
            g.tuning = preset(g.initial, g.rig);
            break;
        case 47:
            p.composition = s < 4.2 ? 1 : 2;
            p.angle = float(.08 - .132 * s);
            p.elevation = float(.19 - .034 * s);
            p.distance = float(.58 + .21 * s);
            p.guide = s < 2.45;
            p.light = s < 1.45 ? 0 : s < 2.73 ? 2 : 1;
            break;
        case 53:
            if (s < 3.) {
                advance(s);
                g.camera = 1;
            } else {
                advance(3.);
                replayAt(.72 + (s - 3) * .5, .5, 3);
                p.composition = 1;
                p.angle = float(.49 - .22 * (s - 3));
                p.distance = .92;
                p.elevation = .11;
            }
            break;
        case 59: {
            // Replay the same contact from outside and from the onboard lens.
            advance(1.05);
            if (!g.log.water.valid())
                throw std::runtime_error("Contact avec l’eau manquant");
            dunked = true;
            bool onboard = s >= 3.;
            wetRate = onboard ? .73 : .58;
            g.camera = onboard ? 1 : 0;
            g.page = Page::Fly;
            double play = onboard ? .58 + wetRate * (s - 3.) : s * wetRate;
            g.log.play = play;
            break;
        }
        case 64:
        case 102:
            advance(s + 2);
            g.camera = 3;
            p.composition = 2;
            p.angle = scene == 64 ? float(-.132 + .04 * s) : float(.045 - .018 * s);
            p.elevation = scene == 64 ? float(.21 - .024 * s) : float(.122 + .014 * s);
            p.distance = 3.f;
            break;
        case 70:
            advance(s + 1.25);
            g.camera = 1;
            g.radio.head = F2(0, float(-.46 + .039 * s));
            break;
        case 76:
            advance(s);
            g.camera = s < 1.65 ? 0 : s < 3.66 ? 4 : 3;
            g.hud = s < 3.66;
            p.composition = 1;
            p.angle = float(-.16 - .32 * (s - 3.66));
            p.distance = float(.67 + .34 * sm(4., 7.8, s));
            p.elevation = float(.165 - .035 * (s - 3.66));
            break;
        case 84:
            advance(s + 1.);
            g.camera = 1;
            g.radio.head = F2(0, -.112);
            g.r.cityLight = s < 2.65 ? 1 : 2;
            break;
        case 90:
            advance(s + .30);
            g.camera = s < 5.95 ? 0 : 1;
            break;
        }
    }

    void caption(const char *location, const char *label, double t, double start, double end,
                 bool amber = false) {
        auto &u = g.ui;
        float a = sm(start, start + .35, t) * (1 - sm(end - .37, end, t));
        if (a <= .001f)
            return;
        float y = u.h - 63 + 12 * (1 - a);
        C accent = amber ? gold : aqua;
        shade(u, .8f * a);
        u.box(65, y - 66, 4, 70, fade(accent, a));
        u.label(location, 88, y - 50, 16, fade(accent, a), 2, 1.5);
        u.label(label, 86, y, 36, fade(white, a), 1, .25);
    }
    void titles(double t, bool radeon) {
        auto &u = g.ui;
        if (t < 5) {
            float a = sm(.02, .56, t) * (1 - sm(4.29, 4.98, t));
            float y = u.h - 102 + 16 * (1 - a);
            shade(u, .89f * a);
            u.label("ASTRA 6.3    /    CHALLENGE 04", 66, y - 86, 18, fade(aqua, a), 2, 2);
            u.label("IKAROS", 62, y, 86, fade(white, a), 1, 6);
            u.box(66, y + 30, 52 * a, 3, fade(gold, a));
            u.label("DU VAL D’OR À PERTH", 138, y + 37, 17, fade(white, a), 1, 2.5);
            u.box(0, 0, u.w, u.h, fade(dark, 1 - sm(-.02, .37, t)));
        } else if (t < 35) {
            caption("VAL D’OR    /    VUE EMBARQUÉE", "Passer les trois anneaux", t, 15.55, 20.15);
            caption("APPROCHE FINALE", "Se poser sur le ponton", t, 29.03, 32.5);
            if (landed)
                caption("ATTERRISSAGE RÉUSSI", fmt("3 anneaux sur 3    /    %d points", score).c_str(), t,
                        32.55, 35., true);
        } else if (t >= 53 && t < 59) {
            if (t < 56)
                caption("MODE ACRO    /    FPV", "Un tonneau au-dessus du lac", t, 53, 55.98, true);
            else
                caption("RELECTURE    /    VITESSE × 0,5", "Le même geste, vu de l’extérieur", t, 56, 59);
        } else if (t >= 59 && t < 64) {
            caption("AMERRISSAGE    /    RALENTI", "Le lac a eu le dernier mot.", t, 59.08, 61.98, true);
        } else if (t >= 64 && t < 90) {
            caption("PERTH    /    AUSTRALIE", "Six départs, 113 km² à explorer", t, 64, 68.54);
            caption("VOL LIBRE    /    GPS", "Au ras des immeubles", t, 70.15, 73.64);
            caption("ESCALE    /    PERTH", "Décoller depuis un toit", t, 80.43, 83.96);
            caption("ELIZABETH QUAY    /    ÉCLAIRAGE", "Du soleil à l’heure bleue", t, 84, 89.69, true);
        } else if (t >= 90 && t < 102) {
            overlay(u, g.f, 10. + (t - 90.) * 11. / 12., radeon, g.camera);
        } else if (t >= 102) {
            overlay(u, g.f, 21. + (t - 102.) * 5. / 6., radeon, g.camera);
        }
    }
    void render(int w, int h, double t, bool radeon) {
        pose(t);
        if (scene == 59) {
            auto a = g.log.at(g.f);
            g.r.phantom = g.r.ribbon = false;
            g.r.track = nullptr;
            g.r.render(w, h, a, float(g.log.play), 0, g.camera, F2(0), g.log.immersion());
        } else if (scene == 53 && t >= 56) {
            auto a = g.log.at(g.f);
            g.r.render(w, h, a, float(g.log.play), 0, g.camera);
        } else
            g.draw(w, h);
        g.ui.begin(w, h);
        titles(t, radeon);
        g.ui.end();
    }
    void audio(float *data, int samples, double t) {
        auto &sound = g.sound;
        const bool splash = scene == 59;
        Flight a = splash ? g.log.at(g.f) : g.page == Page::Replay ? g.playback().at(g.f) : g.f;
        bool fly = splash || g.page == Page::Fly || g.page == Page::Replay;
        sound.follow(splash ? g.log.immersion() : WaterView{}, wetRate);
        double level = g.camera == 3 ? .26 : g.camera == 1 ? .39 : .35;
        if (!fly)
            level = .115;
        if (splash)
            level = .49;
        if (scene == 9 && g.f.done)
            fly = false;
        level *= sm(0, .61, t) * (1 - sm(tourDuration - 1.55, tourDuration - .1, t));
        sound.synth(data, samples, a, fly, g.camera == 1, level, 0);
    }
    void verify(std::ofstream &out) const {
        if (!landed || !rooftop || !dunked || minRoll > -.9)
            throw std::runtime_error("Une étape de la démonstration a échoué");
        out << "Slalom = 3/3, " << score
            << " points, posé réussi\nTonneau, immersion et escale sur le toit = OK\n";
    }
};
} // namespace ik::challenge
