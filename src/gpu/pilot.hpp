#pragma once
#include "first_flight_study.hpp"
#include "flight_map.hpp"
#include "gpu/train_session.hpp"
#include "gpu/blue_session.hpp"
#include "gpu/mystery_session.hpp"
#include "flight_map_controls.hpp"
#include "city_routes.hpp"
#include "street_launch.hpp"
#include "street_pads.hpp"
#include "camera.hpp"
#include "radio.hpp"
#include "sound.hpp"
#include "weather.hpp"
#include "launch_fpv.hpp"
#include "gpu/trial_session.hpp"
#include "gpu/failure_replay.hpp"
#include <optional>

namespace ik::gpu {
// A standalone Vulkan session. Camera placement, physics and contacts are
// shared with OpenGL. The pilot itself never opens a graphics context or saves settings.
struct Pilot {
    // Named Vulkan shortcuts are independent of the saved launcher sites
    // and their preview films. Flight::departure stays a valid menu index.
    static constexpr auto &streetPads = street_pads::pads;
    struct StreetPlan {
        int id;
        street_launch::Request point;
        std::string label;
        bool courtyard = false;
    };
    std::optional<StreetPlan> streetPlan;
    std::optional<unsigned> streetPad;
    unsigned currentSite() const { return streetPad ? parisSites.size() + *streetPad : f.departure; }
    Flight f;
    TrainSession follow;
    PhotoSession photo;
    MysterySession mysteryGame;
    mutable nav::FlightMap navigation;
    std::string padGuide; // Nonempty only during the untimed gamepad check.
    TrialSession race;
    FailureReplay replay;
    bool reviewing() const { return replay.playing() || follow.reviewing; }
    const Flight &renderFlight() const { return reviewing() ? replay.shown : f; }
    bool returnToRamp = false;
    int lastTrial = -1; // Several routes may share a free-flight launch pad.
    Radio radio;
    Pose body;
    F eye{}, dir{}, vertical{};
    int camera = 1;
    int viewId() const { return reviewing() ? 1 : downView ? 4 : camera; }
    int cameraPreference() const { return preferredView; }
    bool external() const {
        // Keep the lens clear if a wall pushes it up against the rotors.
        return !reviewing() && !downView && camera != 1 && body.p.y > -.31 &&
               glm::distance(eye, F(body.p)) > .28f;
    }
    float fov = 79.f;
    int lighting = 1, weather = 0;
    int renderLight() const { return replay.playing() ? replay.shown.actorLight : lighting; }
    int renderWeather() const { return replay.playing() ? replay.shown.actorWeather : weather; }
    bool paused = false, demo = false, quit = false, hud = true, muted = false;
    bool inputInterrupted = false;
    bool ienaGuide = true;
    bool traffic, christmas = true, downView = false;
    double volume = .72;
    Music music() const { return sound.track.music; }
    const char *soundInfo() const {
        if (now >= soundInfoUntil && !paused)
            return nullptr;
        if (muted)
            return tr("Son coupé", "Muted");
        if (showTrack && now < soundInfoUntil)
            return sound.track.trackName();
        return tr(musicLabel(music()), music() == Music::Off        ? "Off"
                                       : music() == Music::Constant ? "Constant"
                                                                    : "Adaptive");
    }
    void changeMusic() {
        sound.track.cycleMusic();
        showTrack = false;
        soundInfoUntil = now + 2.;
    }
    void nextTrack() {
        showTrack = !muted && music() != Music::Off;
        if (showTrack)
            sound.track.nextTrack();
        soundInfoUntil = now + 2.;
    }
    double sceneTime() const {
        return reviewing() ? replay.shown.streetTime() : f.streetTime() + (f.crashed ? elapsed : 0.);
    }
    bool rivoli() const { return path == CityRoute::Rivoli; }
    bool alpine() const { return path == CityRoute::Alpine; }

    Pilot(bool paris, int site, bool autoRoute, bool rivoli, bool dynamic = false, bool alpine = false,
          bool isolated = false)
        : traffic(dynamic), path(alpine   ? CityRoute::Alpine
                                 : !paris ? CityRoute::Quay
                                 : rivoli ? CityRoute::Rivoli
                                          : CityRoute::Paris), offline(isolated) {
        std::ifstream cfg("flight.cfg");
        if (cfg && !f.c.load(cfg))
            throw std::runtime_error(tr("Paramètres flight.cfg invalides", "Invalid flight.cfg settings"));
        if (!offline)
            radio.readAcro();
        launch(site, autoRoute);
        if (!offline && SDL_WasInit(SDL_INIT_GAMEPAD))
            radio.scan();
        if (!offline && SDL_WasInit(SDL_INIT_AUDIO))
            sound.init();
    }
    Pilot(const Pilot &) = delete;
    Pilot &operator=(const Pilot &) = delete;
    ~Pilot() {
        radio.close();
        sound.close();
    }

    // Keep launch preferences separate from the scripted route. On returning
    // to manual controls restore the selected mode and Acro camera immediately.
    void configure(const LaunchSettings &settings) {
        const auto s = settings.forFlight();
        returnToRamp = s.intro == LaunchSettings::Sprint;
        streetPlan.reset();
        if (s.streetLaunch())
            streetPlan = StreetPlan{s.streetId,
                                    {s.streetX * .1, s.streetZ * .1, double(s.streetHeight), double(s.streetHeading)},
                                    nav::FlightMap::shorten(nav::places()[s.streetId].name, 24)};
        follow.start(LaunchSettings::railMission(s.activity), s.activity == LaunchSettings::lastTrain);
        follow.launched = true;
        photo.start(s.activity == LaunchSettings::blueHour);
        mysteryGame.start(s.activity == LaunchSettings::parisMystery ? s.mysteryId : -1, s.mysteryLevel);
        fromLauncher = true;
        navigation.configure(s.map == 0 && s.activity == 0, s.destination);
        f.launchAcro = launchFpv(s, f.c);
        startMode = Mode(s.mode);
        preferredView = s.camera;
        camera = preferredView == LaunchSettings::topDown ? 1 : preferredView;
        downView = preferredView == LaunchSettings::topDown;
        rig.last = -10;
        lighting = s.light;
        weather = s.weather;
        christmas = s.christmas;
        hud = s.hud;
        f.env.breeze = s.wind;
        muted = s.muted;
        volume = .01 * s.volume;
        sound.track.music = Music(s.music);
        sound.track.musicGain = .01 * s.musicVolume;
        if (s.track)
            sound.track.firstTrack(s.track);
        else
            sound.track.player.shuffle(uint32_t(SDL_GetPerformanceCounter()), s.sportMusic());
        showTrack = s.track && !muted && music() != Music::Off && s.musicVolume && s.volume;
        soundInfoUntil = showTrack ? now + 2. : now;
        radio.enableRumble = s.rumble;
        adaptive = s.adaptive;
        radio.adaptive = adaptive && radio.sony;
        race.ghost = s.trialGhost;
        if (streetPlan) {
            startStreet();
            return;
        }
        if (mysteryGame.active()) {
            launch(s.departure(), false);
            return;
        }
        if (follow.enabled) {
            launch(train::site, false);
            return;
        }
        if (s.activity == 3)
            startTrial(s.trial, s.trialSector, true);
        else if (demo)
            aim(f.a, F2(0));
        else
            setupManual();
    }

    void followFrame(float aspect) {
        if (follow.enabled && !paused && !follow.reference && !follow.reviewing) {
            follow.mission.sample(f, eye, dir, vertical, fov, aspect);
            if (follow.mission.done)
                pause(true);
        }
    }

    void finishPhoto() {
        pause(true);
        if (mysteryGame.active()) {
            mysteryGame.finish(f.a.p);
            // pause() empties the audio queue, so enqueue only after a successful write and pause.
            if (!muted)
                sound.shutter(volume);
        } else
            photo.result = true;
    }
    bool trialFinished() const { return f.rush.active && (f.done || f.crashed || f.drillMiss); }
    const trial::Ghost *rival() const { return race.rival(f); }
    std::optional<trial::Frame> ghostPose() const { return race.pose(f); }

    bool observedGps = false, observedArch = false, observedTrial = false, observedResult = false;
    bool fullRetry = false, observedTimer = false;
    void studyFrame() {
        if (offline || demo || paused)
            return;
        if (!f.rush.active) {
            if (f.paris && !f.departure && !streetPlan && f.mode == GPS && !observedGps) {
                observedGps = true;
                study::note("gps");
            }
            if (observedGps && !observedArch && f.paris && !f.departure && !streetPlan &&
                f.mode == GPS && f.iena.clearedAt >= 0.) {
                observedArch = true;
                study::note("arch");
            }
        } else if (race.userFlight()) {
            if (!observedTrial) {
                observedTrial = true;
                study::note(race.assisted ? "sector" : fullRetry ? "retry" : "course", f.rush.route().key);
            }
            // Selecting a circuit does not start the clock until gate one.
            if (!observedTimer && !race.assisted && f.rush.start >= 0.) {
                observedTimer = true;
                study::note("chrono", f.rush.route().key);
            }
            if (trialFinished() && !observedResult && !replay.pending() && !replay.playing()) {
                observedResult = true;
                study::note("result", f.rush.route().key, race.assisted ? "sector" : f.done ? "finish" : "fail");
            }
        }
    }

    void startTrial(int course, int sector = 0, bool manual = false, bool practice = false) {
        const auto &track = cityTrials.at(course);
        if (alpine() || (path == CityRoute::Quay) != (track.map == 1))
            throw std::invalid_argument("Wrong map for city trial");
        if (manual && !offline)
            race.finish(f);
        if (!f.rush.active)
            freeHud = hud;
        resetView(false);
        f.launchTrial(course, sector);
        lastTrial = course;
        environment();
        race.begin(f, manual && !offline, practice);
        observedTrial = observedResult = fullRetry = observedTimer = false;
        if (radio.active())
            radio.needCentre = true;
        camera = 1;
        downView = false;
        hud = true;
        aim(f.a, F2(0));
    }

    void startLastTrain() {
        streetPlan.reset();
        follow.start(true, true);
        startMode = SPORT;
        lighting = 2;
        weather = 0;
        christmas = false;
        hud = true;
        launch(train::site, false);
    }
    void startCharonne(int site) {
        // Use the surveyed street for Home. The high start faces into the two courts.
        const bool lappe = site == 3;
        const char *name = lappe ? "Rue de Lappe" : "Rue de Charonne";
        const auto ids = nav::search(name, 1);
        if (ids.empty() || nav::places()[ids.front()].name != name)
            throw std::runtime_error(tr("Rue introuvable", "Street unavailable"));
        const street_launch::Request point = lappe ? street_launch::Request{5994.6, 341.65, 3.4, 127.15}
            : site == 2 ? street_launch::Request{6895.5, 331.1, 25., 160.7}
                        : street_launch::Request{6159.5, 582.8, 3.7, 26.4};
        streetPlan = StreetPlan{int(ids.front()), point, site == 2 ? "100 rue de Charonne" : name, site == 2};
        startStreet();
    }
    void startBarbes() {
        const street_launch::Request point{4410., -2944., 14., 68.};
        const int road = nav::nearest(point.x, point.z, 6.);
        if (road < 0)
            throw std::runtime_error(tr("Boulevard de la Chapelle introuvable", "Boulevard de la Chapelle unavailable"));
        streetPlan = StreetPlan{road, point, "Barbès-Rochechouart"};
        startStreet();
    }
    void startClignancourt() {
        const street_launch::Request point{4079.59, -4449.15, 8., 333.};
        const int road = nav::nearest(point.x, point.z, 6.);
        if (road < 0)
            throw std::runtime_error(tr("Boulevard Ornano introuvable", "Boulevard Ornano unavailable"));
        streetPlan = StreetPlan{road, point, "Porte de Clignancourt"};
        startStreet();
    }
    void startJoffrin() {
        // Over rue Ordener, looking across the forecourt to the church.
        const street_launch::Request point{4050., -3933., 6.5, 21.};
        const int road = nav::nearest(point.x, point.z, 6.);
        if (road < 0)
            throw std::runtime_error(tr("Jules Joffrin introuvable", "Jules Joffrin unavailable"));
        streetPlan = StreetPlan{road, point, "Jules Joffrin"};
        startStreet();
    }
    void startLachaise() {
        // Start on the boulevard 17 m from the gate, aligned with the main avenue.
        const street_launch::Request point{7281.031, -284.073, 2.84, 62.281};
        const int road = nav::nearest(point.x, point.z, 6.);
        if (road < 0)
            throw std::runtime_error(tr("Porte introuvable", "Main gate unavailable"));
        streetPlan = StreetPlan{road, point, "Père-Lachaise"};
        startStreet();
    }

    void startGambetta() {
        const auto ids = nav::search("Place Gambetta", 1);
        if (ids.empty() || nav::places()[ids.front()].name != "Place Gambetta")
            throw std::runtime_error(tr("Place Gambetta introuvable", "Place Gambetta unavailable"));
        auto point = street_launch::snap(int(ids.front()), 7943., -827.);
        point.height = 8.;
        point.heading = 69.;
        streetPlan = StreetPlan{int(ids.front()), point, "Place Gambetta"};
        startStreet();
    }

    void startLyon() {
        // The Van Gogh tunnel runs beneath the elevated forecourt. Its surveyed
        // centreline gives the correct XY, the terrain query finds the upper deck.
        const auto ids = nav::search("Rue Van Gogh", 1);
        if (ids.empty() || nav::places()[ids.front()].name != "Rue Van Gogh")
            throw std::runtime_error(tr("Parvis introuvable", "Forecourt unavailable"));
        streetPlan = StreetPlan{int(ids.front()), {6090.8, 1360.6, 2., 130.}, "Gare de Lyon"};
        startStreet();
    }

    void startFree(unsigned site, Mode mode = SPORT) {
        if (f.rush.active) {
            camera = preferredView == LaunchSettings::topDown ? 1 : preferredView;
            hud = freeHud;
        }
        startMode = mode;
        launch(site, false);
    }

    // Test path: same controller, contacts, fixed clock and lens as a live
    // flight, without input polling, device effects or user data writes.
    void advanceSticks(const Sticks &input, int ticks) {
        if (demo || ticks < 0)
            throw std::invalid_argument("Invalid stick sequence");
        if (paused || follow.waiting || follow.reviewing)
            return;
        if (ticks)
            scripted = true;
        if (ticks && f.rush.active && !trialFinished())
            race.scripted();
        now += ticks * step;
        fly(input, ticks, ticks * step, false);
    }
    void advanceTrial(const Sticks &input, int ticks) {
        if (!f.rush.active)
            throw std::logic_error("No active trial");
        advanceSticks(input, ticks);
    }

    // Benchmark entry point. Evaluating a pose never polls a controller,
    // advances physics or samples the system clock.
    void route(double seconds) {
        scripted = true;
        cityRoute(f, path, seconds, traffic);
        f.rpm.fill(f.a.rpm);
        aim(f.a, F2(0));
    }
    // Sample all four regular camera rigs from the same observation
    // course. Nothing is written to the pilot's input or preferences.
    void observePose(const Pose &pose, double seconds, bool gpsMount = false) {
        scripted = true;
        f.flying = seconds;
        f.started = true;
        f.grounded = false;
        f.a = pose;
        f.rpm.fill(f.a.rpm);
        aim(f.a, F2(0), {}, {}, gpsMount);
    }
    // Route cuts jump farther than a velocity prediction can reach. Sample
    // the real route, including the 30 s loop, without touching live physics.
    std::optional<F> upcomingCut() const {
        if (!demo || alpine())
            return std::nullopt;
        const double t = f.flying;
        const double cut = path == CityRoute::Paris && t < 20. ? 20.
                         : path == CityRoute::Quay && t < 22. ? 22.
                         : path == CityRoute::Quay && traffic && t < 26. ? 26.
                                                                        : 30.;
        if (t < cut - 3. || t >= cut)
            return std::nullopt;
        Flight probe;
        cityRoute(probe, path, cut == 30. ? 0. : cut, traffic);
        return F(probe.a.p);
    }
    void selectCamera(int choice) {
        if (f.rush.active || choice < 0 || choice > LaunchSettings::topDown)
            return;
        preferredView = choice;
        if (choice != LaunchSettings::topDown)
            camera = choice;
        lookDown(choice == LaunchSettings::topDown);
    }
    void lookDown(bool enabled) {
        if (f.rush.active)
            return;
        downView = enabled;
        rig.last = -10;
        aim(f.a, demo ? F2(0) : radio.head, {}, {}, !demo);
    }
    M vp(float aspect) const { return projection(aspect, false); }
    M vpReverse(float aspect) const { return projection(aspect, true); }

    // Warm collision meshes during rendering without advancing the simulation.
    // Keep the focus (and the traffic cache) at the actual aircraft position.
    // Only the broad phase covers the next 80 ms, capped at two metres.
    std::optional<Bounds> contactWindow() const {
        if (!f.paris || demo || paused || !f.started || f.grounded || f.crashed || f.done || f.drillMiss)
            return {};
        const double speed = glm::length(f.a.v);
        if (!(speed > 1.))
            return {};
        const V p = f.a.p, q = p + f.a.v * min(.08, 2. / speed);
        const V r = f.actorRadius();
        // Cover the complete ground-effect probe as well as the hull.
        // A rooftop can enter the 2.5 m ray before it touches the body.
        const V below(r.x, max(r.y, 2.5), r.z);
        return Bounds{F(glm::min(p, q) - below), F(glm::max(p, q) + r)};
    }
    void warmContacts() const {
        if (auto window = contactWindow())
            (void)perthMap(true).metro.hit(*window, f.a.p, 1. / f.actorRadius(), nullptr);
    }

    void event(const SDL_Event &e) {
        switch (e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            race.finish(f);
            quit = true;
            break;
        case SDL_EVENT_WINDOW_MINIMIZED:
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            pause(true);
            break;
        case SDL_EVENT_TEXT_INPUT:
            if (navigation.editing && e.text.text)
                navigation.input(e.text.text);
            break;
        case SDL_EVENT_KEY_DOWN:
            if (navigation.expanded) {
                if (!e.key.repeat || e.key.key == SDLK_BACKSPACE || e.key.key == SDLK_UP || e.key.key == SDLK_DOWN)
                    key(e.key.key);
                break;
            }
            if (!e.key.repeat) {
                if (e.key.key == SDLK_M && (e.key.mod & SDL_KMOD_SHIFT))
                    return changeMusic();
                if (e.key.key == SDLK_N && (e.key.mod & SDL_KMOD_SHIFT))
                    return nextTrack();
                auto scan = e.key.scancode;
                key(scan == SDL_SCANCODE_F5 || scan == SDL_SCANCODE_F6 ? SDL_SCANCODE_TO_KEYCODE(scan)
                                                                       : e.key.key);
            }
            break;
        case SDL_EVENT_JOYSTICK_ADDED:
        case SDL_EVENT_JOYSTICK_REMOVED:
        case SDL_EVENT_GAMEPAD_ADDED:
        case SDL_EVENT_GAMEPAD_REMOVED:
        case SDL_EVENT_GAMEPAD_REMAPPED:
            if (!offline && radio.deviceEvent(e, adaptive))
                lostController();
            break;
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
            if (!offline)
                radio.switchButton(e.jbutton);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (radio.accepts(e.gbutton) && !(inputInterrupted && radio.needCentre))
                button(SDL_GamepadButton(e.gbutton.button));
            break;
        }
    }

    void advance(double dt) {
        dt = clamp(dt, 0., .20);
        now += dt;
        if (!offline && SDL_WasInit(SDL_INIT_GAMEPAD)) {
            if (radio.update(dt, now))
                lostController();
            // Sample even during a pause so a held switch cannot fire on resume.
            // The usual keys implement mode restrictions and sector restarts.
            const auto action = radio.switches(!paused && !demo && !quit, f.grounded);
            if (action == rc::Action::Reset)
                key(SDLK_R);
            else if (action == rc::Action::Mode)
                key(SDLK_F);
        }
        if (paused || photo.request || mysteryGame.request || (follow.waiting && !follow.reviewing))
            return;
        if (follow.reviewing) {
            follow.cursor += dt;
            if (follow.cursor > follow.duration()) {
                endTrainReview();
                return;
            }
            showTrainReview();
        } else if (replay.pending() || replay.playing()) {
            // The original impact (including a possible immersion) runs to
            // its own end. The five-second clock starts only afterwards.
            if (replay.pending())
                fly({}, 0, dt, !offline);
            const bool wasPlaying = replay.playing();
            replay.advance(dt);
            if (wasPlaying != replay.playing())
                cutReplay();
            else if (replay.playing())
                aim(replay.shown.a, replay.look, {}, {}, true);
        } else if (demo) {
            elapsed += dt;
            const double loop = std::fmod(elapsed, 30.);
            f.streetOffset = elapsed - loop;
            route(loop);
        } else {
            Sticks input{};
            int ticks = 0;
            if (!f.crashed && !trialFinished()) {
                f.acro = f.pilotProfile(radio.acro());
                if (!offline)
                    input = radio.sticks(dt, f.mode, true, &f.acro);
                // Accumulate in ticks so an exact 1/60 s gives eight steps
                // without losing the final tick to repeated subtraction.
                fractionalTicks += dt / step;
                ticks = int(fractionalTicks);
                fractionalTicks -= ticks;
            }
            fly(input, ticks, dt, !offline);
        }
        if (sound.stream && !muted && !replay.held()) {
            F2 sky = worldForecast(f.paris, alpine(), renderWeather(), sceneTime() * (traffic && demo ? 6. : 1.));
            sound.track.prepare(renderFlight(),
                                reviewing() ? Listening::Replay
                                : f.crashed      ? Listening::Crash
                                : demo           ? Listening::Demo
                                                 : Listening::Pilot,
                                sky, 0, 0, traffic);
            sound.pump(renderFlight(), reviewing() || (!f.crashed && !trialFinished()),
                       viewId() == 1 || downView, volume,
                       viewId() == 2 ? .54f * sinf(.29f * float(sceneTime())) : 0.f);
        }
    }

  private:
    CityRoute path;
    const bool offline;
    bool scripted = false;
    bool freeHud = true;
    CameraRig rig;
    int preferredView = 1;
    Sound sound;
    Impact crash;
    Mode startMode = GPS;
    bool showTrack = false, adaptive = false, fromLauncher = false;
    double soundInfoUntil = 0;
    double now = 0, fractionalTicks = 0, elapsed = 0;

    // The impact player and M2 are mutually exclusive. Borrow its display
    // flight, keeping the real physics state and the completed mission intact.
    void showTrainReview() {
        follow.seek(replay.shown);
        body = replay.shown.a;
        train::aim(replay.shown, eye, dir, vertical, fov);
    }
    void beginTrainReview() {
        if (!follow.reviewable())
            return;
        replay.shown = f;
        replay.shown.crashed = replay.shown.grounded = false;
        replay.shown.cause.clear();
        follow.reviewing = true;
        follow.cursor = 0.;
        pause(false);
        showTrainReview();
    }
    void endTrainReview() {
        follow.reviewing = false;
        sound.silence();
        pause(follow.mission.done);
        fly({}, 0, 0., false);
    }

    void cutReplay() {
        rig.last = -10;
        sound.silence();
        sound.follow({});
        sound.followImpact({});
        if (replay.playing())
            aim(replay.shown.a, replay.look, {}, {}, true);
        else
            fly({}, 0, 0., false); // restore the end of the actual impact
    }

    void fly(const Sticks &input, int ticks, double dt, bool live) {
        bool hit = false;
        if (f.crashed) {
            elapsed = min(elapsed + dt, crash.valid() ? crash.duration() : Immersion::length);
        } else if (!trialFinished()) {
            f.actorWeather = weather;
            f.actorLight = lighting;
            const bool record = live && ticks && !scripted && !follow.enabled && !photo.active() &&
                                !mysteryGame.active() && (!f.rush.active || race.userFlight());
            if (record)
                replay.seed(f, input, radio.head);
            for (int i = 0; i < ticks; ++i) {
                if (follow.enabled && f.flying >= follow.mission.endTime() - 1.e-8)
                    break;
                const V before = f.a.p;
                f.tick(input);
                if (follow.mission.elevated && !follow.reference)
                    follow.recordPose(f);
                if (f.rush.active)
                    race.sample(f, input);
                if (f.crashed) {
                    hit = true;
                    if (f.rush.active) {
                        crash = race.log.impact;
                        if (race.log.water.valid())
                            crash.water = race.log.water;
                    } else if (f.inWater())
                        crash.water.start(f.a, f.w, f.c.totalMass(), f.c.arm, f.waterRpm, f.perth);
                    else if (f.impactRpm >= 0)
                        crash.start(f);
                }
                if (record) {
                    const double delay = crash.valid() ? crash.duration()
                                         : crash.water.valid() ? Immersion::length : .35;
                    replay.record(f, input, radio.head, before, delay);
                }
                if (f.crashed || trialFinished())
                    break;
            }
        }
        ImpactView contact{crash.valid() ? &crash : nullptr, elapsed};
        WaterView wet{&crash.water, elapsed - (crash.valid() ? crash.waterAt : 0.)};
        const Pose pose = wet ? wet.pose() : contact ? contact.pose() : f.a;
        if (f.crashed)
            downView = false;
        aim(pose, live ? radio.head : F2(0), wet, contact, true);
        if (live) {
            sound.followImpact(contact);
            sound.follow(wet);
            radio.effects(f, !f.crashed && !trialFinished(), now, hit, wet ? wet.time : -1.);
        }
    }

    void setupManual() {
        f.select(startMode);
        f.acro = f.pilotProfile(radio.acro());
        aim(f.a, F2(0), {}, {}, true);
    }
    void resetView(bool automatic) {
        replay.reset();
        scripted = false;
        navigation.reset();
        follow.restart();
        photo.start(photo.active());
        mysteryGame.retry();
        streetPad.reset();
        inputInterrupted = paused = false;
        demo = automatic;
        rig.last = -10;
        downView = fromLauncher && preferredView == LaunchSettings::topDown;
        radio.keyboard = {};
        radio.lockArm();
        if (radio.mapped())
            radio.needCentre = true;
        radio.head = F2(0);
        elapsed = fractionalTicks = 0.;
        crash = {};
        sound.silence();
        sound.follow({});
        sound.followImpact({});
    }
    void environment() {
        f.unlimited = true;
        f.continuousTraffic = true;
        f.liveTraffic = traffic && f.paris;
        f.liveWaterfront = traffic && !f.paris;
        f.actorLight = lighting;
        f.actorWeather = weather;
    }
    void startStreet() {
        // Validate the saved coordinates against the same scene that will fly.
        // Never substitute the legacy site used for race selection as a home.
        resetView(false);
        environment();
        const auto start = street_launch::launch(f, streetPlan->id, streetPlan->point);
        if (!start.ok)
            throw std::runtime_error(streetPlan->label + " • " + start.reason());
        if (streetPlan->courtyard) {
            // Validate the approach from the street over the ridge before
            // placing the drone above the first garden. Repeat on reset.
            const V above{6906.30, start.position.y, 354.47};
            if (perthMap(true).intersects(start.position, above, f.actorRadius() + V(.16, .10, .16)))
                throw std::runtime_error(tr("Survol du jardin bloqué", "Garden approach blocked"));
            f.a.p = above;
            downView = true;
        }
        navigation.customHome = f.a.p;
        startMode = GPS;
        setupManual();
    }
    void launch(unsigned site, bool automatic) {
        resetView(automatic);
        f.reset();
        if (alpine()) {
            const auto &pad = alpineSites.at(site);
            V to = pad.target - pad.probe;
            f.departure = site;
            f.freeFly = true;
            f.countFreeGates = true;
            f.a.p = pad.probe + up * foot;
            f.a.q = glm::angleAxis(atan2(-to.x, -to.z), up);
            f.resting = Site::Pad;
            f.select(GPS);
        } else if (path == CityRoute::Paris && site >= parisSites.size()) {
            streetPad = site - parisSites.size();
            street_pads::launch(f, *streetPad);
        } else
            f.launchCity(path != CityRoute::Quay, site);
        if (follow.enabled) {
            train::launch(f, follow.mission.elevated);
            if (follow.mission.elevated) {
                follow.recordPose(f);
                // The elevated spawn is far from the initial Paris pad.
                // Prime the same contact region as in flight, once per start.
                const V r = f.actorRadius(), below(r.x, max(r.y, 2.5), r.z);
                const Bounds window{F(f.a.p - below), F(f.a.p + r)};
                (void)perthMap(true).metro.hit(window, f.a.p, 1. / r, nullptr);
            }
        }
        environment();
        if (demo)
            route(0.);
        else
            setupManual();
    }
    void lostController() {
        // The results card is already stationary. Pausing it would turn the
        // sector retry button into "leave flight" after a reconnection.
        if (paused || (trialFinished() && !replay.pending() && !replay.playing()))
            return;
        pause(true);
        inputInterrupted = true;
    }
    void pause(bool wanted) {
        if (paused && !wanted)
            radio.discardSwitches();
        if (!wanted)
            inputInterrupted = false;
        navigation.closeMap();
        paused = wanted;
        if (wanted)
            mysteryGame.request = photo.request = false;
        radio.keyboard = {};
        if (radio.active())
            radio.needCentre = true;
        if (wanted)
            sound.silence();
    }
    void changeMystery(int id) {
        // Only the camera pitch and objective change. Keep the aircraft and home intact.
        mysteryGame.select(id);
        aim(f.a, F2(0));
        pause(false);
    }
    void toggleSport() {
        f.select(f.mode == SPORT ? GPS : SPORT);
    }
    void key(SDL_Keycode k) {
        // Confirming a controller interruption should never replace a live
        // flight with the demo, even if the player resumes on the keyboard.
        if (inputInterrupted && (k == SDLK_RETURN || k == SDLK_KP_ENTER))
            return pause(false);
        const bool showing = !paused && (replay.pending() || replay.playing());
        if (showing && replay.control(k))
            return cutReplay();
        if ((!paused && k == SDLK_SPACE && replay.available()) || (showing && k == SDLK_ESCAPE)) {
            const bool wasPlaying = replay.playing();
            replay.toggle();
            if (wasPlaying != replay.playing())
                cutReplay();
            return;
        }
        if (showing && !f.rush.active && (k == SDLK_RETURN || k == SDLK_KP_ENTER))
            k = SDLK_R;
        if (follow.enabled) {
            if (k == SDLK_R)
                launch(train::site, false);
            else if (follow.reviewing) {
                if (k == SDLK_SPACE || k == SDLK_ESCAPE || k == SDLK_B)
                    endTrainReview();
                else if (k == SDLK_P || k == SDLK_RETURN || k == SDLK_KP_ENTER)
                    pause(!paused);
                else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
                    follow.cursor = std::clamp(follow.cursor + (k == SDLK_LEFT ? -5. : 5.), 0., follow.duration());
                    showTrainReview();
                }
            } else if (k == SDLK_SPACE && (!paused || follow.mission.done))
                beginTrainReview();
            else if (paused && k == SDLK_B)
                quit = true;
            else if (follow.mission.done)
                return;
            else if (k == SDLK_ESCAPE || k == SDLK_P)
                pause(!paused);
            else if (!paused && (k == SDLK_RETURN || k == SDLK_KP_ENTER))
                follow.waiting = false;
            return;
        }
        if (mysteryGame.active()) {
            auto &m = mysteryGame;
            const bool enter = k == SDLK_RETURN || k == SDLK_KP_ENTER;
            if (m.browsing()) {
                if (k == SDLK_LEFT || k == SDLK_RIGHT)
                    m.move(k == SDLK_LEFT ? -1 : 1);
                else if (enter && m.cursor != m.mission.id)
                    changeMystery(m.cursor);
                else if (enter || k == SDLK_ESCAPE || k == SDLK_M || k == SDLK_P || k == SDLK_B) {
                    m.cursor = -1;
                    pause(m.restorePause);
                }
                return;
            }
            if (k == SDLK_M && !f.crashed && !m.request) {
                m.browse(paused);
                pause(true);
            } else if (k == SDLK_R) {
                if (streetPlan)
                    startStreet();
                else
                    launch(mystery::places[m.mission.id].site, false);
            } else if (paused && k == SDLK_B)
                quit = true;
            else if (m.result) {
                if (k == SDLK_N && m.suggested >= 0 && m.credited())
                    changeMystery(m.suggested);
                else if (enter || k == SDLK_ESCAPE || k == SDLK_P) {
                    m.retry();
                    pause(false);
                }
            } else if (k == SDLK_ESCAPE || k == SDLK_P)
                pause(!paused);
            else if (k == SDLK_B && !f.crashed && !m.request)
                toggleSport();
            else if (k == SDLK_I && !f.crashed)
                m.mission.hint();
            else if (!paused && !f.crashed && (enter || k == SDLK_F12) && !f.grounded)
                m.request = true;
            return;
        }
        if (photo.active()) {
            if (photo.result) {
                if (k == SDLK_B)
                    quit = true;
                else if (k == SDLK_R)
                    launch(1, false);
                else if (k == SDLK_ESCAPE || k == SDLK_P || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    photo.start(true);
                    pause(false);
                }
                return;
            }
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_F12) {
                if (!paused && !f.crashed && photo.mission.ready())
                    photo.request = true;
                return;
            }
            if (k == SDLK_R) {
                launch(1, false);
                return;
            }
            if (k != SDLK_M && k != SDLK_ESCAPE && k != SDLK_P && !(paused && k == SDLK_B))
                return;
        }
        if (navigation.expanded) {
            if (navigation.key(k))
                return;
            if (k == SDLK_HOME)
                navigation.toggleHome();
            if (k == SDLK_M || k == SDLK_ESCAPE || k == SDLK_P)
                pause(false);
            return;
        }
        if (!paused && navigation.available(f, demo)) {
            if (k == SDLK_HOME)
                return navigation.toggleHome();
            if (k == SDLK_M) {
                pause(true);
                navigation.nearX = f.a.p.x;
                navigation.nearZ = f.a.p.z;
                navigation.openMap();
                return;
            }
        }
        // From the launcher, Esc must never destroy the Vulkan window or
        // discard a flight. Match the classic OpenGL pause and return keys.
        if (fromLauncher && k == SDLK_ESCAPE)
            pause(!paused);
        else if (k == SDLK_ESCAPE || (fromLauncher && paused && k == SDLK_B)) {
            race.finish(f);
            quit = true;
        } else if (k == SDLK_P)
            pause(!paused);
        else if (k == SDLK_F4 && !demo && (!paused || f.rush.active) && !alpine()) {
            if (f.rush.active) {
                race.finish(f);
                if (streetPlan) {
                    hud = freeHud;
                    camera = preferredView == LaunchSettings::topDown ? 1 : preferredView;
                    startStreet();
                } else
                    startFree(returnToRamp ? tunnelPad : f.rush.route().site, GPS);
            } else {
                returnToRamp = f.paris && f.departure == tunnelPad;
                const int map = f.paris ? 0 : 1, course = trial::atPad(map, f.departure, lastTrial);
                startTrial(course >= 0 ? course : defaultTrial(map), 0, true);
            }
        } else if (f.rush.active && paused && (k == SDLK_RETURN || k == SDLK_KP_ENTER))
            pause(false);
        else if (f.rush.active && k == SDLK_E && f.done && !paused)
            race.share(f);
        else if (f.rush.active && (k == SDLK_R || k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
            const bool atResult = trialFinished() && !paused;
            const auto next =
                k == SDLK_R ? trial::retry(f.rush, race.personal, race.assisted, atResult) : trial::Retry{};
            const bool fromCard = atResult && observedResult && race.userFlight();
            startTrial(f.rush.course, next.sector, race.userFlight(), next.practice);
            fullRetry = fromCard && !next.sector && !next.practice;
        } else if (k == SDLK_R && streetPlan)
            startStreet();
        else if (k == SDLK_R)
            launch(currentSite(), false);
        else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !streetPlan)
            launch(currentSite(), !demo);
        else if (k == SDLK_V && !paused && !f.crashed)
            selectCamera(downView ? camera : LaunchSettings::topDown);
        else if (k == SDLK_C && !paused && !f.crashed)
            selectCamera(downView ? camera : (camera + 1) % 3);
        else if (k == SDLK_H && !f.rush.active)
            hud = !hud;
        else if (k == SDLK_G && f.paris && !f.departure && !f.rush.active && !demo)
            ienaGuide = !ienaGuide;
        else if (k == SDLK_M) {
            muted = !muted;
            if (muted)
                sound.silence();
            showTrack = false;
            soundInfoUntil = now + 2.;
        } else if (k == SDLK_F5) {
            weather = (weather + 1) % 4;
            if (path == CityRoute::Quay && weather == 2)
                ++weather;
        } else if (k == SDLK_F6 && traffic)
            christmas = !christmas;
        else if (k == SDLK_L)
            lighting = lighting == 1 ? 2 : 1;
        else if (!demo && !paused && !f.crashed && !f.rush.active) {
            if (k == SDLK_N && f.grounded && !f.started) {
                streetPlan.reset();
                const auto count = alpine() ? alpineSites.size() : f.sites().size();
                launch((currentSite() + 1) % (count + (streetPad ? streetPads.size() : 0)), false);
            } else if (k == SDLK_B)
                toggleSport();
            else if (k == SDLK_F)
                f.select(Mode((f.mode + 1) % modeCount));
        }
    }
    void button(SDL_GamepadButton b) {
        if (!paused && replay.playing())
            if (const auto k = review_controls::key(b); k != SDLK_UNKNOWN)
                return key(k);
        if (mysteryGame.active()) {
            switch (b) {
            case SDL_GAMEPAD_BUTTON_LEFT_STICK: return key(SDLK_M);
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return key(SDLK_N);
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return key(SDLK_LEFT);
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return key(SDLK_RIGHT);
            case SDL_GAMEPAD_BUTTON_WEST: return key(SDLK_R);
            case SDL_GAMEPAD_BUTTON_NORTH: return key(SDLK_I);
            case SDL_GAMEPAD_BUTTON_SOUTH: return key(SDLK_RETURN);
            case SDL_GAMEPAD_BUTTON_START: return key(SDLK_ESCAPE);
            case SDL_GAMEPAD_BUTTON_EAST:
                if (paused)
                    key(SDLK_B);
                return;
            case SDL_GAMEPAD_BUTTON_DPAD_UP:
                if (!paused && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
                    key(SDLK_B);
                return;
            default: return;
            }
        }
        if (follow.enabled && b == SDL_GAMEPAD_BUTTON_WEST)
            return key(SDLK_R);
        if (follow.mission.elevated && b == SDL_GAMEPAD_BUTTON_NORTH)
            return key(SDLK_SPACE);
        if (follow.reviewing) {
            switch (b) {
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return key(SDLK_LEFT);
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return key(SDLK_RIGHT);
            case SDL_GAMEPAD_BUTTON_EAST: return key(SDLK_ESCAPE);
            case SDL_GAMEPAD_BUTTON_START:
            case SDL_GAMEPAD_BUTTON_SOUTH: return key(SDLK_P);
            default: return;
            }
        }
        if (photo.active() && paused && b == SDL_GAMEPAD_BUTTON_WEST)
            return key(SDLK_R);
        if (photo.result) {
            if (b == SDL_GAMEPAD_BUTTON_EAST)
                key(SDLK_B);
            if (b == SDL_GAMEPAD_BUTTON_WEST)
                key(SDLK_R);
            if (b == SDL_GAMEPAD_BUTTON_SOUTH || b == SDL_GAMEPAD_BUTTON_START)
                key(SDLK_RETURN);
            return;
        }
        if (navigation.expanded)
            return key(nav::mapKey(b, navigation.editing));
        if (b == SDL_GAMEPAD_BUTTON_BACK && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) &&
            !paused && navigation.available(f, demo))
            return key(SDLK_M);
        bool shift = radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        switch (b) {
        case SDL_GAMEPAD_BUTTON_LEFT_STICK:
            if (shift)
                nextTrack();
            break;
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
            if (shift)
                changeMusic();
            break;
        case SDL_GAMEPAD_BUTTON_START:
            return key(SDLK_P);
        case SDL_GAMEPAD_BUTTON_EAST:
            if (!shift && !paused && (replay.pending() || replay.playing()))
                return key(SDLK_SPACE);
            // The pause card advertises this chord. Handle it before East
            // alone, which exits a paused flight.
            if (shift && f.paris && !f.departure && !f.rush.active && !demo)
                return key(SDLK_G);
            if (fromLauncher && f.rush.active)
                return key(SDLK_ESCAPE);
            if (paused) {
                race.finish(f);
                quit = true;
            }
            break;
        case SDL_GAMEPAD_BUTTON_SOUTH:
            return key(SDLK_RETURN);
        case SDL_GAMEPAD_BUTTON_NORTH:
            if (!paused && replay.available())
                return key(SDLK_SPACE);
            key(shift ? SDLK_V : SDLK_C);
            break;
        case SDL_GAMEPAD_BUTTON_WEST:
            // Handle the chord before West alone, which returns to the
            // launcher from a paused flight.
            if (shift && (!paused || f.rush.active) && !demo && !alpine())
                return key(SDLK_F4);
            return key(fromLauncher && paused ? SDLK_B : SDLK_R);
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
            if (f.rush.active && f.done)
                return key(SDLK_E);
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            return key(shift ? SDLK_N : SDLK_F);
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            return key(shift ? SDLK_L : SDLK_H);
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            // The Sport shortcut must never issue the pause screen's exit command.
            if (shift && !paused)
                key(SDLK_B);
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            if (shift)
                key(SDLK_F5);
            break;
        default:
            break;
        }
    }
    void aim(const Pose &pose, F2 look, WaterView wet = {}, ImpactView hit = {}, bool gpsMount = false) {
        body = pose;
        if (follow.enabled && !f.crashed) {
            train::aim(f, eye, dir, vertical, fov);
            return;
        }
        if (mysteryGame.active() && !f.crashed) {
            mystery::aim(f, mysteryGame.mission.id, eye, dir, vertical, fov);
            return;
        }
        if ((photo.active() || photo.referenceLens) && !f.crashed) {
            // Fixed gimbal elevation, with the aircraft's yaw and roll.
            eye = F(pose.p);
            dir = glm::normalize(F(Flight::flatForward(pose.q)) + F(up) * std::tan(glm::radians(2.f)));
            F top = F(pose.q * up);
            vertical = glm::normalize(top - dir * glm::dot(top, dir));
            fov = 46.f;
            return;
        }
        if (downView) {
            // A stabilised camera at the airframe, never above a ceiling.
            eye = F(pose.p);
            dir = -F(up);
            vertical = F(Flight::flatForward(pose.q));
            fov = 94.f;
            return;
        }
        // Aspect only affects the OpenGL title shot. Projection is built
        // separately at the actual swapchain aspect ratio.
        const auto &view = renderFlight();
        rig.place(pose, float(sceneTime()), 1.f, false, viewId(), look, wet, view.perth, view.mode, view.paris,
                  hit, view.acro, gpsMount ? &view.c : nullptr);
        eye = rig.eye;
        dir = rig.dir;
        vertical = rig.vertical;
        fov = rig.fov;
        if (camera == 1 && hit && alpine() && cabinContact(V(eye)))
            eye = F(pose.p);
    }
    M projection(float aspect, bool reverseZ) const {
        constexpr float near = .038f;
        const float far = alpine() ? 3100.f : 5900.f;
        M p = glm::perspective(glm::radians(fov), aspect, near, far);
        if (reverseZ) {
            p[2][2] = near / (far - near);
            p[3][2] = far * p[2][2];
        }
        // Evaluate orientation at zero to avoid cancellation at kilometre scale.
        return glm::translate(p * glm::lookAt(F(0), dir, vertical), -eye);
    }
};
} // namespace ik::gpu
