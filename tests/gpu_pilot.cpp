#include "gpu/pilot.hpp"
#include "gpu/hud.hpp"
#include "render.hpp" // The reference camera is CPU-only. No GL context is created here.

using namespace ik;
using ik::gpu::Pilot;

static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
static void tap(Pilot &p, SDL_Keycode key) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = key;
    p.event(e);
}
static void compare(const Pilot &p) {
    Camera gl;
    constexpr float aspect = 1920.f / 1200;
    for (bool reverse : {false, true}) {
        gl.aim(p.f.a, 0, aspect, false, 1, {}, {}, p.f.perth, p.f.mode, p.f.paris, reverse, {}, p.f.acro);
        check(glm::length(gl.eye - p.eye) < 1.e-5f && glm::length(gl.dir - p.dir) < 1.e-5f &&
                  glm::length(gl.vertical - p.vertical) < 1.e-5f && gl.fov == p.fov,
              "Décalage de caméra FPV");
        M vp = reverse ? p.vpReverse(aspect) : p.vp(aspect);
        if (p.alpine()) {
            // GL forms (eye + dir) - eye on the lake. Compare at the lens
            // so that roundoff in its axes is not multiplied by distance.
            vp = glm::translate(vp, p.eye);
            gl.vp = glm::translate(gl.vp, gl.eye);
        }
        for (int i = 0; i < 4; ++i)
            check(glm::length(vp[i] - gl.vp[i]) < .001f, "Projection FPV différente du rendu de référence");
    }
}
static void route(bool paris, bool rivoli) {
    const unsigned start = rivoli ? 16u : 0u;
    Pilot p(paris, start, true, rivoli);
    check(p.rivoli() == rivoli && p.f.paris == paris && !p.alpine() && p.f.perth, "Mauvais parcours");
    tap(p, SDLK_F6);
    check(!p.traffic && !p.f.liveTraffic && p.christmas, "F6 hors profil dynamique");
    for (double t : {0., 4.5, 15., 19.999, 20., 21.999, 22., 29.99, 0.}) {
        p.route(t);
        check(p.f.flying == t && !p.f.grounded && p.f.started && p.f.a.rpm == 10800, "Horloge du parcours");
        if (rivoli)
            check(abs(p.f.a.p.y - (16. + 4. * cos(t * pi / 10.))) < 1.e-7, "Trajectoire de Rivoli");
        else if (paris && t == 20.)
            check(p.f.a.p == V(-248, 83, -66), "Transition vers la tour Eiffel");
        else if (!paris && t == 22.)
            check(p.f.a.p == V(220, 98, 130), "Transition vers Perth");
        compare(p);
        tap(p, SDLK_V);
        check(p.downView && p.dir == -F(up) && p.eye == F(p.f.a.p) &&
                  glm::dot(p.vertical, F(Flight::flatForward(p.f.a.q))) > .9999f,
              "Vue verticale en démo");
        tap(p, SDLK_V);
        compare(p);
    }
    tap(p, SDLK_RETURN);
    check(!p.demo && p.f.grounded && !p.f.started && p.f.unlimited && p.f.departure == start,
          "Retour de démonstration");
    for (unsigned i = 1; i <= p.f.sites().size(); ++i) {
        tap(p, SDLK_N);
        check(!p.streetPad && p.f.departure == (i + start) % p.f.sites().size(), "Site de lancement");
    }
    tap(p, SDLK_F5);
    tap(p, SDLK_L);
    check(p.weather == 1 && p.lighting == 2, "Éclairage et météo");
    if (paris) {
        tap(p, SDLK_F5);
        check(p.weather == 2, "Neige à Paris");
    }
    tap(p, SDLK_F5);
    check(p.weather == 3, "Météo variable et absence de neige à Perth");
    tap(p, SDLK_F5);
    check(p.weather == 0, "Retour au temps dégagé");
    tap(p, SDLK_ESCAPE);
    check(p.quit, "Sortie de vol");
}
static void streetDepartures() {
    Pilot p(true, int(parisSites.size()), false, false, true, false, true);
    for (unsigned i = 0; i < Pilot::streetPads.size(); ++i) {
        const auto &site = Pilot::streetPads[i];
        const V origin = p.f.a.p;
        check(p.streetPad == i && p.f.departure < p.f.sites().size() && p.f.liveTraffic &&
                  horiz(origin - site.probe) < .02 &&
                  (i == street_pads::panoramas ? abs(origin.y - 9.95) < .20 :
                   i == street_pads::verdeau ? abs(origin.y - 5.92) < .20 :
                   i == street_pads::louvre ? abs(origin.y - 9.) < .25 : origin.y > 6. && origin.y < 8.) &&
                  glm::dot(glm::normalize(V(p.dir.x, 0, p.dir.z)),
                           glm::normalize(V(site.target.x - site.probe.x, 0, site.target.z - site.probe.z))) > .99,
              "Orientation du départ piéton");
        if (i >= street_pads::dussoubs) {
            // A direct CLI launch, before any input or camera update. Check
            // that it points at the same landmark as the shortcut reached with N.
            Pilot direct(true, int(parisSites.size() + i), false, false, true, false, true);
            check(direct.streetPad == i && direct.viewId() == 1 && !direct.external() &&
                      direct.f.grounded && direct.f.mode == GPS && direct.f.a.p == origin &&
                      direct.eye == p.eye && direct.dir == p.dir,
                  "Départ FPV devant le repère");
            compare(direct);
            if (i != street_pads::turbigo && i != street_pads::louvre) {
                tap(direct, SDLK_F4);
                check(direct.f.rush.active && direct.f.rush.route().site == int(direct.f.departure) &&
                          direct.f.rush.route().site >= passage_site::grandCerf,
                      "Défi de quartier absent depuis le raccourci de rue");
                tap(direct, SDLK_F4);
                check(!direct.f.rush.active && direct.f.a.p == origin, "Retour au porche depuis le défi");
            }
            // Climb to the reported observation heights before crossing the
            // stone planter or parapet. The covered passages are entered low.
            const double level = i == street_pads::turbigo ? 11. : i == street_pads::louvre ? 12.4 : origin.y + 1.8;
            check(!perthMap(true).intersects(V(origin.x, level, origin.z), site.target, V(hull, foot, hull)),
                  "Approche obstruée depuis le départ");
        }
        check(!perthMap(true).intersects(origin + .42 * up, origin + 18. * up, V(.19)),
              "Colonne de décollage obstruée");
        for (double t : {0., 8., 26.}) {
            p.f.streetOffset = t;
            for (int j = 0; j < 480; ++j)
                p.f.tick({.52, 0, 0, 0});
            check(!p.f.crashed && p.f.started && !p.f.grounded, "Décollage dans la rue");
            tap(p, SDLK_R);
            check(p.streetPad == i && p.f.a.p == origin, "Retour au départ piéton");
        }
        tap(p, SDLK_RETURN);
        tap(p, SDLK_RETURN);
        check(!p.demo && p.f.a.p == origin, "Retour de démo dans la rue");
        tap(p, SDLK_N);
    }
    check(!p.streetPad && p.currentSite() == 0, "Retour aux sites habituels");
}
static void alpineFlight() {
    Pilot p(false, 0, true, false, true, true);
    check(p.alpine() && !p.rivoli() && !p.f.perth && !p.f.paris && p.f.freeFly && p.f.unlimited,
          "Vol libre du Val d’Or");
    const Pose first = p.f.a;
    Flight judge = p.f;
    judge.freeFly = judge.countFreeGates = false; // Independent check with the original race judge.
    for (int i = 1; i <= 30 * 480; ++i) {
        const Pose prev = p.f.a;
        p.route(i * step);
        judge.a = p.f.a;
        judge.contact(prev.p);
        check(!judge.crashed && !judge.grounded, "Collision sur le parcours du lac");
        check(p.f.passed == (i == 30 * 480 ? 0 : judge.passed), "Progression des anneaux en démo");
        check(glm::length(p.f.a.p - prev.p) < 24. * step && glm::length(p.f.a.v - prev.v) < 30. * step,
              "Discontinuité du parcours du lac");
        if (i % 480 == 0)
            compare(p);
    }
    check(judge.passed == 3 && judge.accuracy > 2.999, "Passage des anneaux");
    check(p.f.a.p == first.p && glm::length(p.f.a.v - first.v) < 1.e-6, "Bouclage de la démo");
    p.route(17.);
    check(p.f.passed == 3, "Accès direct après les anneaux");
    p.route(3.);
    check(p.f.passed == 1, "Recul du parcours de mesure");
    tap(p, SDLK_RETURN);
    for (unsigned i = 0; i < alpineSites.size(); ++i) {
        check(p.f.departure == i && p.f.a.p == alpineSites[i].probe + foot * up && p.f.grounded &&
                  p.f.freeFly && p.f.mode == GPS && !p.f.passed && p.f.countFreeGates,
              "Ponton de départ");
        check(glm::dot(V(p.dir), alpineSites[i].target - p.f.a.p) > 0., "Orientation vers les anneaux");
        tap(p, SDLK_N);
    }
    check(p.f.departure == 0, "Bouclage des pontons");
    for (int state : {1, 2, 3, 0}) {
        tap(p, SDLK_F5);
        check(p.weather == state, "Météo du lac");
    }
    auto cross = [](Flight &f, V center, double direction = 1.) {
        f.grounded = false;
        f.started = true;
        f.a.p = center + direction * .01 * ahead;
        f.contact(center - direction * .01 * ahead);
    };
    Flight legacy;
    legacy.freeFly = true;
    cross(legacy, gate[0]);
    check(legacy.passed == 0, "Compteur activé hors du mode libre SDL GPU");
    cross(p.f, gate[1]);
    cross(p.f, gate[0], -1.);
    cross(p.f, gate[0] + right * 6.);
    check(!p.f.crashed && !p.f.passed, "Anneau hors ordre, à contresens ou manqué");
    for (int i = 0; i < int(gate.size()); ++i) {
        cross(p.f, gate[i]);
        check(!p.f.crashed && !p.f.done && p.f.passed == i + 1, "Compteur en vol libre");
    }
    p.f.a.p = finish + up * (foot - .001);
    p.f.a.v = -.2 * up;
    p.f.contact(p.f.a.p + up * .002);
    check(p.f.grounded && !p.f.done && !p.f.crashed && p.f.passed == 3, "Posé libre après le slalom");
    Sticks climb{};
    climb.gas = 1.;
    p.f.tick(climb);
    check(!p.f.grounded && !p.f.done && p.f.passed == 3, "Redécollage après le slalom");
    tap(p, SDLK_R);
    check(p.f.grounded && p.f.passed == 0 && p.f.accuracy == 0. && p.f.countFreeGates,
          "Remise à zéro des anneaux");
}
static void cameraViews() {
    int sites = 0;
    for (int map : {0, 1, 2}) {
        for (int site = 0; site < LaunchSettings::siteCounts[map]; ++site) {
            Pilot p(map == 0, site, false, false, true, map == 2);
            LaunchSettings s;
            s.map = map;
            s.site = site;
            s.camera = 0;
            p.configure(s);
            const auto pose = p.f.a;
            check(p.external() && p.viewId() == 0, "Poursuite au décollage");
            for (int camera : {0, 1, 2}) {
                check(p.viewId() == camera && p.cameraPreference() == camera, "Sélection de caméra");
                const auto eye = p.eye;
                const auto dir = p.dir;
                if (camera == 1)
                    compare(p);
                else {
                    check(p.external(), "Drone invisible au départ");
                    check(glm::dot(glm::normalize(F(pose.p) - eye), dir) > .91f, "Cadrage du départ");
                    if (p.f.perth)
                        check(!perthMap(p.f.paris).intersects(pose.p + .04 * up, V(eye), V(.08)),
                              "La caméra traverse le décor");
                }
                tap(p, SDLK_V);
                check(p.downView && !p.external() && p.viewId() == 4 && p.dir == -F(up), "Vue verticale");
                tap(p, SDLK_C);
                check(p.viewId() == camera && p.eye == eye && p.dir == dir, "Retour de la verticale");
                tap(p, SDLK_C);
            }
            check(p.viewId() == 0 && p.f.a.p == pose.p && p.f.a.q == pose.q && p.f.t == 0.,
                  "Changement de caméra sans déplacer le drone");
            ++sites;
        }
        Pilot p(map == 0, 0, true, false, true, map == 2);
        LaunchSettings s;
        s.map = map;
        s.camera = LaunchSettings::topDown;
        p.configure(s);
        check(p.viewId() == 4 && p.cameraPreference() == s.camera, "Démo verticale depuis le lanceur");
        tap(p, SDLK_V);
        compare(p);
        tap(p, SDLK_C);
        for (int view : {2, 0}) {
            check(p.camera == view, "Défilement en démo");
            for (int i = 0; i < 30 * 60; ++i) {
                p.route(i / 60.);
                auto clip = p.vpReverse(1.6f) * glm::vec4(F(p.f.a.p), 1.f);
                check(p.body.p == p.f.a.p && p.body.q == p.f.a.q && p.external() && clip.w > .2f &&
                          std::abs(clip.x) < clip.w * .91f && std::abs(clip.y) < clip.w * .91f,
                      "Drone hors cadre pendant la démo");
            }
            tap(p, SDLK_C);
        }
        p.selectCamera(2);
        tap(p, SDLK_RETURN);
        check(p.external() && p.viewId() == 2 && !p.demo, "Retour au pilotage en cinéma");
        tap(p, SDLK_P);
        tap(p, SDLK_C);
        tap(p, SDLK_V);
        check(p.viewId() == 2, "Caméra modifiée en pause");
        tap(p, SDLK_P);
        tap(p, SDLK_N);
        check(p.viewId() == 2 && p.f.departure == 1, "Caméra perdue au changement de site");
        tap(p, SDLK_R);
        check(p.viewId() == 2, "Caméra perdue au redémarrage");
    }
    for (int id = 0; id < int(cityTrials.size()); ++id) {
        const auto &track = cityTrials[id];
        Pilot pilot(!track.map, track.site, false, false, true, false, true);
        LaunchSettings cfg;
        cfg.map = track.map;
        cfg.activity = 3;
        cfg.trial = id;
        for (int sector : {0, 1, 2}) {
            cfg.trialSector = sector;
            pilot.configure(cfg);
            check(pilot.f.rush.course == id && pilot.f.rush.first == sector &&
                  pilot.f.a.p == track.startPosition(sector), "Wrong trial launch from map");
        }
    }
    check(sites == 59 + 6 + 2, "Nombre de sites de lancement");
}
static void cameraObstacles() {
    Pilot p(false, 0, false, false, true, true);
    for (int view : {0, 2}) {
        // The chalet lies directly behind the chase lens or on the
        // right-hand side of the initial cinema orbit.
        p.f.a.p = stations[0] + 2. * up - 4.85 * (view == 0 ? V(Z) : V(X));
        p.f.a.q = Q(1, 0, 0, 0);
        p.selectCamera(view);
        const auto offset = V(p.eye) - p.f.a.p;
        check(p.external() && glm::length(offset) < 1., "Absence de repli devant le chalet");
        for (int i = 0; i <= 20; ++i)
            check(!cabinContact(p.f.a.p + offset * (i / 20.)), "La caméra traverse le chalet");
    }
}
static void configuredFlight() {
    LaunchSettings s;
    s.map = 2;
    s.site = 1;
    s.mode = ACRO;
    s.wind = s.christmas = s.rumble = s.hud = 0;
    s.light = s.weather = 2;
    s.volume = 35;
    s.musicVolume = 45;
    s.music = int(Music::Constant);
    s.track = 8;
    s.muted = 1;
    Pilot p(false, s.site, false, false, true, true);
    p.radio.keyboardAcro.fov = 98;
    p.f.c.acroAero = true;
    p.f.c.acroTii = 2;
    p.radio.keyboardAcro.rate[1] = 460;
    p.configure(s);
    auto verify = [&] {
        check(p.f.mode == ACRO && p.fov == 98 && p.f.departure == 1 && p.f.grounded, "Mode Acro du lanceur");
        check(p.f.acroAirActive() == p.f.c.acroAero, "Aérodynamique du vol libre Acro");
        check(p.f.acro.rate == std::array<int, 3>{708, 460, 434} && !p.radio.keyboardAcro.rate[0],
              "Profil TII et réglages personnels");
        check(!p.hud && !p.f.env.breeze && !p.christmas && !p.radio.enableRumble && p.lighting == 2 &&
                  p.weather == 2,
              "Réglages de vol du lanceur");
        check(p.muted && p.music() == Music::Constant && abs(p.volume - .35) < 1.e-6, "Son du lanceur");
    };
    verify();
    tap(p, SDLK_ESCAPE);
    check(p.paused && !p.quit, "Échap doit préserver le vol lancé depuis le menu");
    tap(p, SDLK_ESCAPE);
    check(!p.paused && !p.quit, "Échap doit reprendre la même session");
    verify();
    tap(p, SDLK_RETURN);
    check(p.demo && p.f.mode == GPS, "La démo impose sa caméra et sa trajectoire");
    tap(p, SDLK_RETURN);
    verify();
    tap(p, SDLK_F);
    tap(p, SDLK_R);
    verify();
    english = true;
    tap(p, SDLK_P);
    check(std::string_view(p.soundInfo()) == "Muted", "Sourdine en anglais");
    tap(p, SDLK_M);
    check(std::string_view(p.soundInfo()) == "Constant", "Musique en anglais");
    check(std::string_view(gpu::HudLayout::flightTip(p.f, false, true, true)).find("Take off") !=
              std::string_view::npos,
          "Aide en anglais");
    s.muted = 0;
    p.configure(s);
    check(p.soundInfo() && std::string_view(p.soundInfo()) == FlightMusic::catalog[7].name,
          "Première piste du lanceur");
    tap(p, SDLK_B);
    check(p.quit && p.paused, "B en pause pour quitter le vol configuré");
    for (int quality : {0, 1, 2, 3, 4}) {
        s.vkQuality = quality;
        s.map = 1;
        Pilot perth(false, 5, false, false, s.dynamicWorld());
        check(perth.traffic == (quality > 0) && perth.f.liveWaterfront == perth.traffic,
              "Perth • rendu et contacts des profils Moyen et Standard");
    }
    english = false;
}
static void fpvPhysics() {
    Pilot p(false, 0, false, false, true, true);
    auto &f = p.f;
    LaunchSettings s;
    s.map = 2;
    s.mode = ACRO;
    s.wind = 0;
    f.c = Params{};
    p.radio.keyboardAcro = {};
    for (int profile : {LaunchSettings::Training, LaunchSettings::Freestyle, LaunchSettings::Racing}) {
        s.fpvProfile = profile;
        p.configure(s);
        const auto rig = preset(f.c, profile - 1);
        check(f.controller().motorTau == rig.motorTau && f.controller().maxN == rig.maxN &&
                  f.controller().rates == rig.rates && f.controller().acroWash && f.controller().acroRoll,
              "Acro presets use the requested motor, rate and aero settings");
        const int expected[]{0, 379, 0, 708};
        check(f.acro.rate[0] == expected[profile] && !p.radio.keyboardAcro.rate[0], "TII defaults");
    }
    s.fpvProfile = LaunchSettings::Expert;
    s.fpvRollP = 110;
    s.fpvPitchI = 85;
    s.fpvYawD = 120;
    s.fpvThrust = 115;
    s.fpvMotor = 80;
    s.fpvCurve = 1;
    s.fpvWash = 0;
    p.configure(s);
    auto verify = [&] {
        const auto &t = f.controller();
        check(t.kp == f.c.kp * V(1, 1, 1.1) && t.ki == f.c.ki * V(.85, 1, 1) && t.kd == f.c.kd * V(1, 1.2, 1),
              "Independent PID gains in body coordinates");
        check(t.motorTau == f.c.motorTau * .8 && t.maxN == f.c.maxN * 1.15 && t.acroRoll && !t.acroWash &&
                  f.acro.rate[1] == 358,
              "Expert motor and aero settings");
    };
    verify();
    tap(p, SDLK_RETURN);
    check(p.demo && &f.controller() == &f.c, "No Acro tuning during demo");
    tap(p, SDLK_RETURN);
    tap(p, SDLK_R);
    verify();
    // At 480 Hz compare the actual controller with the same coefficients
    // supplied directly and with a flight without any launcher settings.
    for (Mode mode : {GPS, ALT, ANGLE, SPORT, ACRO}) {
        Flight sample = f;
        sample.select(mode);
        sample.a.p = sample.anchor = V(0, 100, -110);
        sample.continuousTraffic = sample.liveWaterfront = false;
        Flight direct = sample, original = sample;
        if (mode == ACRO)
            direct.c = *sample.launchAcro;
        direct.launchAcro.reset();
        original.launchAcro.reset();
        original.acro = {};
        for (int tick = 0; tick < 480; ++tick) {
            const Sticks input{tick < 96 ? .25 : -.1, .05, tick < 140 ? .38 : -.12, .08};
            for (auto *flight : {&sample, &direct, &original})
                flight->tick(input);
            check(!sample.crashed && sample.a.p == direct.a.p && sample.w == direct.w &&
                      sample.rpm == direct.rpm,
                  "Controller matches direct physics");
        }
        check((sample.a.p != original.a.p) == (mode == ACRO), "Only manual Acro trajectory changes");
    }
    s.fpvAero = 0;
    p.configure(s);
    check(!f.acroAirActive() && !f.controller().acroDrive && !f.controller().acroRoll &&
              f.acro == AcroProfile{} && s.fpvCurve == 1,
          "Restore dependent controls only when available");
    s.fpvProfile = LaunchSettings::Original;
    p.configure(s);
    check(!f.launchAcro && &f.controller() == &f.c, "Remove all overrides");
}

static void manual(bool alpine) {
    Pilot p(!alpine, 0, false, false, true, alpine);
    check(SDL_Init(SDL_INIT_GAMEPAD), "Initialisation SDL Gamepad");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "IKAROS Test SDL GPU";
    desc.vendor_id = 0x045e;
    desc.product_id = 0x02ea;
    desc.naxes = 6;
    desc.nbuttons = 16;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && p.radio.open(id), "Manette de test");
    auto *js = SDL_GetGamepadJoystick(p.radio.dev);
    auto axis = [&](SDL_GamepadAxis channel, Sint16 value) {
        check(SDL_SetJoystickVirtualAxis(js, channel, value), "Axe virtuel");
        SDL_UpdateJoysticks();
    };
    auto button = [&](SDL_GamepadButton b, bool shoulder) {
        check(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, shoulder), "LB");
        SDL_UpdateJoysticks();
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    };
    axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    p.advance(.125);
    check(p.radio.needCentre && p.f.grounded, "Verrouillage initial");
    axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    p.advance(.125);
    check(!p.radio.needCentre && abs(p.f.streetTime() - .25) < 1.e-7, "Cadence de simulation au sol");
    button(SDL_GAMEPAD_BUTTON_RIGHT_STICK, true);
    check(p.music() == Music::Off && !p.muted, "LB + RS coupe uniquement la musique");
    button(SDL_GAMEPAD_BUTTON_LEFT_STICK, true);
    check(p.soundInfo() && std::string(p.soundInfo()) == musicLabel(Music::Off), "Piste en sourdine");
    SDL_Event score{};
    score.type = SDL_EVENT_KEY_DOWN;
    score.key.key = SDLK_M;
    score.key.mod = SDL_KMOD_SHIFT;
    p.event(score);
    check(p.music() == Music::Constant && !p.muted, "Maj + M et volume indépendant");
    tap(p, SDLK_M);
    check(p.muted && p.music() == Music::Constant, "M coupe le son général");
    tap(p, SDLK_M);
    p.event(score);
    check(!p.muted && p.music() == Music::Auto, "Retour au mix adaptatif");
    score.key.key = SDLK_N;
    p.event(score);
    check(p.f.departure == 0 && p.soundInfo() && std::string(p.soundInfo()) != musicLabel(Music::Auto),
          "Maj + N change la piste sans changer de départ");
    const std::string title = p.soundInfo();
    score.key.repeat = true;
    p.event(score);
    check(p.soundInfo() && title == p.soundInfo(), "Répétition de Maj + N");
    button(SDL_GAMEPAD_BUTTON_LEFT_STICK, true);
    check(p.soundInfo() && title != p.soundInfo() && p.music() == Music::Auto && !p.paused && !p.muted,
          "LB + LS change de piste en conservant le mode adaptatif");
    button(SDL_GAMEPAD_BUTTON_NORTH, true);
    check(p.downView && p.dir == -F(up), "LB + Y en vue verticale");
    button(SDL_GAMEPAD_BUTTON_NORTH, false);
    check(!p.downView, "Y revient au FPV");
    for (int view : {2, 0, 1}) {
        button(SDL_GAMEPAD_BUTTON_NORTH, false);
        check(p.viewId() == view, "Changement en vol avec Triangle ou Y");
        button(SDL_GAMEPAD_BUTTON_NORTH, true);
        check(p.downView && p.dir == -F(up), "Vue verticale manette");
        button(SDL_GAMEPAD_BUTTON_NORTH, false);
        check(p.viewId() == view, "Retour exact à la caméra précédente");
    }
    compare(p);
    tap(p, SDLK_V);
    button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true);
    check(!p.downView, "Le changement de site rétablit le FPV");
    button(SDL_GAMEPAD_BUTTON_SOUTH, false);
    check(p.demo && !p.f.grounded, "Démonstration avec A");
    button(SDL_GAMEPAD_BUTTON_SOUTH, false);
    check(!p.demo && p.f.grounded && p.f.departure == 1, "Retour au départ choisi avec A");
    tap(p, SDLK_R);
    button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true);
    button(SDL_GAMEPAD_BUTTON_DPAD_UP, true);
    check(p.f.mode == SPORT && p.weather == 1, "Météo ou sport sur manette");
    button(SDL_GAMEPAD_BUTTON_DPAD_LEFT, false);
    check(!p.hud, "Masquage HUD");
    axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    for (int i = 0; i < 60; ++i)
        p.advance(1. / 60.);
    check(p.f.a.p.y > (alpine ? finish : p.f.port()).y + .5 && !p.f.crashed && abs(p.f.flying - 1.) < 1.e-7,
          "Décollage Sport");
    compare(p);
    tap(p, SDLK_P);
    double t = p.f.t;
    p.advance(.125);
    check(p.paused && p.f.t == t, "Temps pendant la pause");
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(!p.paused && p.f.grounded && p.f.mode == GPS, "Retour au départ");
    p.radio.padAcro.fov = 92;
    p.radio.padAcro.tilt = 38;
    for (int i = 0; i < 3; ++i)
        button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, false);
    axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    p.advance(.02);
    check(p.f.mode == ACRO && p.fov == 92, "Profil Acro");
    compare(p);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    check(!p.quit, "Sortie intempestive pendant le vol");
    tap(p, SDLK_P);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    check(p.quit, "Retour au lanceur depuis la pause");
    p.quit = false;
    tap(p, SDLK_P);
    LaunchSettings settings;
    settings.map = alpine ? 2 : 0;
    settings.hud = 0;
    p.configure(settings);
    tap(p, SDLK_B);
    check(p.f.mode == SPORT && !p.quit, "B hors pause reste le raccourci Sport");
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(!p.quit && !p.paused && p.f.grounded && p.f.mode == GPS, "Carré ou X en vol repart du départ");
    button(SDL_GAMEPAD_BUTTON_START, false);
    check(p.paused && !p.quit, "Options ou Start ouvre la pause même sans HUD");
    button(SDL_GAMEPAD_BUTTON_DPAD_UP, true);
    check(p.paused && !p.quit, "Le raccourci Sport ne doit pas quitter le vol en pause");
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(p.paused && p.quit, "Carré ou X en pause revient aux paramètres sans réinitialiser le vol");
    p.quit = false;
    tap(p, SDLK_ESCAPE);
    tap(p, SDLK_RETURN);
    tap(p, SDLK_ESCAPE);
    button(SDL_GAMEPAD_BUTTON_WEST, false);
    check(p.quit && p.demo && p.paused, "Retour aux paramètres depuis une démo en pause");
    p.quit = false;
    tap(p, SDLK_P);
    check(SDL_DetachVirtualJoystick(id), "Déconnexion manette");
    SDL_Event e{};
    e.type = SDL_EVENT_GAMEPAD_REMOVED;
    e.gdevice.which = id;
    p.event(e);
    check(p.paused && !p.radio.dev, "Pause après déconnexion");
    // Both calls to manual() must construct their Pilot before SDL can
    // auto-select a physical controller instead of the next virtual one.
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}
static void trafficClock() {
    gpu::HudLayout hud;
    gpu::HudLayout::fromLauncher = true;
    hud.rasterize();
    for (auto path : {CityRoute::Paris, CityRoute::Quay, CityRoute::Alpine}) {
        bool paris = path == CityRoute::Paris;
        Pilot p(paris, 0, false, false, true, path == CityRoute::Alpine);
        check(p.traffic && p.f.liveTraffic == paris && p.christmas, "Profil dynamique au départ");
        for (bool en : {false, true}) {
            english = en;
            check(std::string_view(pauseSettingsKeys(false, false)).starts_with("B"),
                  "Touche clavier en pause");
            for (bool xbox : {false, true}) {
                std::string_view keys = pauseSettingsKeys(true, xbox);
                check(keys.starts_with("B") && keys.ends_with(xbox ? "X"
                                                              : en ? "Square"
                                                                   : "Carré"),
                      "Afficher le clavier et la manette ensemble");
                hud.vertices.clear();
                hud.label(keys, 0, 0, 15, hud.mint, 1, 1);
                for (const auto &v : hud.vertices)
                    check(v.position.x >= -216, "Raccourcis trop larges pour le bandeau des paramètres");
                hud.vertices.clear();
                hud.label(hud.flightTip(p.f, false, true, xbox), 0, 0, 13, hud.white, 0, .5f);
                for (const auto &v : hud.vertices)
                    check(abs(v.position.x) < hud.tipWidth(true) * .5f - 10, "Aide manette trop large");
            }
            for (int view : {0, 1, 2, 4})
                for (bool paused : {false, true}) {
                    hud.layout(p.f, 1280, 800, 2, 3, false, paused, true, 60.f, false, true, false, true, 2,
                               16.f, view, "01234567890123456789");
                    if (!paused) {
                        const bool reticle =
                            std::any_of(hud.vertices.begin(), hud.vertices.end(), [&](const auto &v) {
                                return glm::length(v.position - F2(hud.extent) * .5f) < 5.f;
                            });
                        check(reticle == (view == 1 || view == 4), "Réticule sur le drone");
                    }
                    check(!hud.vertices.empty() &&
                              hud.vertices.size() * sizeof(gpu::HudLayout::Point) <= gpu::Hud::capacity,
                          "Capacité du HUD");
                    for (const auto &v : hud.vertices)
                        check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= hud.extent.x &&
                                  v.position.y <= hud.extent.y,
                              "Débordement du HUD");
                }
        }
        english = false;
        p.advance(.125);
        check(abs(p.sceneTime() - .125) < 1.e-7 && p.f.flying == 0, "Ville figée au départ");
        p.f.started = true;
        p.f.flying = 3.;
        p.advance(.125);
        check(abs(p.sceneTime() - 3.25) < 1.e-7 && p.f.flying == 3., "Ville figée après le retour au sol");
        tap(p, SDLK_P);
        p.advance(.125);
        check(abs(p.sceneTime() - 3.25) < 1.e-7, "Trafic en pause");
        SDL_Event toggle{};
        toggle.type = SDL_EVENT_KEY_DOWN;
        toggle.key.scancode = SDL_SCANCODE_F6;
        p.event(toggle);
        toggle.key.repeat = true;
        p.event(toggle);
        check(!p.christmas && p.paused, "F6 en pause ou répétition clavier");
        tap(p, SDLK_R);
        check(p.sceneTime() == 0., "Horloge au redémarrage");
        check(p.f.liveTraffic == paris && !p.christmas, "Réglages perdus au redémarrage");
        tap(p, SDLK_RETURN);
        tap(p, SDLK_F6);
        check(p.demo && p.f.liveTraffic == paris && p.christmas, "F6 en démonstration");
        for (int i = 0; i < 241; ++i)
            p.advance(.125);
        check(abs(p.sceneTime() - 30.125) < 1.e-7 && p.f.flying == .125, "Horloge au retour de boucle");
    }
    gpu::HudLayout::fromLauncher = false;
}
// Exercise the actual manual update loop, pause, impact camera and restart.
// The previous Rue du Louvre spawn lies in an active traffic lane.
static void movingObstacles() {
    Pilot p(true, 17, false, false, true);
    for (int i = 0; i < 80; ++i)
        p.advance(.125);
    check(!p.f.crashed && !p.f.started, "Site 18 sur une voie active");
    tap(p, SDLK_R);
    const auto &map = perthMap(true);
    p.f.a.p = map.below({3745, 390, -434}, 400).point + foot * up;
    p.f.started = true;
    tap(p, SDLK_P);
    p.advance(.15);
    check(p.sceneTime() == 0. && !p.f.crashed, "Choc pendant la pause");
    tap(p, SDLK_P);
    for (int i = 0; i < 60 && !p.f.crashed; ++i)
        p.advance(1. / 60.);
    check(p.f.crashed && p.f.cause == "Impact avec un véhicule" && p.f.flying == 0.,
          "Véhicule traversé après un posé à Paris");
    const auto eye = p.eye;
    p.advance(.05);
    check(glm::length(p.eye - eye) > .01f, "Pas de mouvement après l’impact");
    tap(p, SDLK_R);
    check(!p.f.crashed && p.f.impactVelocity == V(0), "Choc résiduel au départ");
    for (bool alpine : {false, true}) {
        Pilot waterfront(false, 0, false, false, true, alpine);
        auto &f = waterfront.f;
        f.grounded = false;
        f.started = true;
        f.a.p = alpine ? V(alpine_life::position(alpine_life::routes[0], 0.).center) + up * .14
                       : V(perth_life::fleet[0].at(0.).point) + up * 2.;
        waterfront.advance(step);
        check(f.crashed && f.cause == (alpine ? "Impact avec un kayak" : "Impact avec un ferry"),
              "Obstacle nautique absent en vol manuel");
    }
}
static void collision(bool paris, bool alpine = false) {
    Pilot p(paris, 0, false, false, false, alpine);
    for (int view : {1, 0, 2})
        for (bool water : {false, true}) {
            p.selectCamera(view);
            p.f.grounded = false;
            p.f.started = true;
            const V pad = alpine ? start : p.f.port();
            p.f.a.p = water ? (alpine ? V(0., 0., -15.) : paris ? seineLap(0.) : quay) : pad;
            p.f.a.p.y = (water ? 0. : pad.y) + .09;
            p.f.a.v = -up * 6.;
            p.advance(1. / 60.);
            check(p.f.crashed && p.f.inWater() == water, "Contact avec le ponton ou l’eau");
            tap(p, SDLK_C);
            check(p.viewId() == view, "Changement de caméra pendant un choc");
            F initial = p.eye;
            const auto impactTime = p.sceneTime();
            for (int i = 0; i < 10; ++i)
                p.advance(1. / 60.);
            check(p.sceneTime() > impactTime && p.f.streetTime() == impactTime,
                  "Ville figée pendant une collision");
            check(glm::length(p.eye - initial) > .005f && p.eye.y > 0, "Caméra figée après collision");
            tap(p, SDLK_R);
            check(!p.f.crashed && p.f.grounded && p.viewId() == view, "Redémarrage après collision");
        }
}
static void predictiveCuts() {
    for (auto path : {CityRoute::Paris, CityRoute::Rivoli, CityRoute::Quay, CityRoute::Alpine}) {
        Pilot p(path == CityRoute::Paris || path == CityRoute::Rivoli, 0, true, path == CityRoute::Rivoli,
                true, path == CityRoute::Alpine);
        for (double t : {16.9, 17., 19.9, 20., 21.9, 22., 23., 25.9, 26., 27., 29.99}) {
            p.route(t);
            const V pos = p.f.a.p;
            const auto future = p.upcomingCut();
            check(p.f.flying == t && pos == p.f.a.p, "Préchargement destructif");
            double goal = -1.;
            if (path == CityRoute::Paris && t >= 17. && t < 20.)
                goal = 20.;
            if (path == CityRoute::Quay && t >= 19. && t < 22.)
                goal = 22.;
            if (path == CityRoute::Quay && t >= 23. && t < 26.)
                goal = 26.;
            if (t >= 27. && path != CityRoute::Alpine)
                goal = 0.;
            check(future.has_value() == (goal >= 0.), "Fenêtre de préchargement incorrecte");
            if (future) {
                p.route(goal);
                check(*future == F(p.f.a.p), "Mauvaise position future");
            }
        }
        p.demo = false;
        p.f.flying = 29.;
        check(!p.upcomingCut(), "Saut de démonstration en vol libre");
    }
}
int main() {
    for (int map : {0, 1, 2}) {
        LaunchSettings settings;
        settings.map = map;
        settings.normalize();
        for (int t = 0; t <= 360; ++t) {
            check(worldForecast(map == 0, map == 2, settings.weather, t) == F2(0), "Ciel dégagé en vol libre");
            check(worldForecast(map == 0, map == 2, settings.weather, 6. * t) == F2(0), "Ciel dégagé en démo");
        }
    }
    predictiveCuts();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    alpineFlight();
    configuredFlight();
    fpvPhysics();
    cameraViews();
    streetDepartures();
    cameraObstacles();
    route(true, true);
    route(true, false);
    route(false, false);
    trafficClock();
    movingObstacles();
    collision(true);
    collision(false);
    collision(false, true);
    manual(false);
    manual(true);
    SDL_Quit();
    std::cout
        << "4 caméras • 4 parcours, départs, matrices, commandes et manette virtuelle vérifiés sur CPU\n";
}
