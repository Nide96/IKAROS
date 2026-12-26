#pragma once
#include "city_routes.hpp"
#include "street_pads.hpp"
#include "camera.hpp"
#include "radio.hpp"
#include "sound.hpp"
#include "weather.hpp"
#include "launch_fpv.hpp"
#include "gpu/trial_session.hpp"
#include <optional>

namespace ik::gpu {
// A standalone Vulkan session. Camera placement, physics and contacts are
// shared with OpenGL. The pilot itself never opens a graphics context or saves settings.
struct Pilot {
    // Named Vulkan shortcuts are independent of the saved launcher sites
    // and their preview films. Flight::departure stays a valid menu index.
    static constexpr auto &streetPads = street_pads::pads;
    std::optional<unsigned> streetPad;
    unsigned currentSite() const { return streetPad ? parisSites.size() + *streetPad : f.departure; }
    Flight f;
    TrialSession race;
    Radio radio;
    Pose body;
    F eye{}, dir{}, vertical{};
    int camera = 1;
    int viewId() const { return downView ? 4 : camera; }
    int cameraPreference() const { return preferredView; }
    bool external() const {
        // Keep the lens clear if a wall pushes it up against the rotors.
        return !downView && camera != 1 && body.p.y > -.31 && glm::distance(eye, F(body.p)) > .28f;
    }
    float fov = 79.f;
    int lighting = 1, weather = 0;
    bool paused = false, demo = false, quit = false, hud = true, muted = false;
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
    double sceneTime() const { return f.streetTime() + (f.crashed ? elapsed : 0.); }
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
    void configure(const LaunchSettings &s) {
        fromLauncher = true;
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
        if (s.activity == 3)
            startTrial(s.trial, s.trialSector, true);
        else if (demo)
            aim(f.a, F2(0));
        else
            setupManual();
    }

    bool trialFinished() const { return f.rush.active && (f.done || f.crashed || f.drillMiss); }
    const trial::Ghost *rival() const { return race.rival(f); }
    std::optional<trial::Frame> ghostPose() const { return race.pose(f); }

    void startTrial(int course, int sector = 0, bool manual = false) {
        const auto &track = cityTrials.at(course);
        if (alpine() || (path == CityRoute::Quay) != (track.map == 1))
            throw std::invalid_argument("Wrong map for city trial");
        if (manual && !offline)
            race.finish(f);
        if (!f.rush.active)
            freeHud = hud;
        resetView(false);
        f.launchTrial(course, sector);
        environment();
        race.begin(f, manual && !offline);
        if (radio.active())
            radio.needCentre = true;
        camera = 1;
        downView = false;
        hud = true;
        aim(f.a, F2(0));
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
        if (paused)
            return;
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
        cityRoute(f, path, seconds, traffic);
        f.rpm.fill(f.a.rpm);
        aim(f.a, F2(0));
    }
    // Sample all four regular camera rigs from the same observation
    // course. Nothing is written to the pilot's input or preferences.
    void observePose(const Pose &pose, double seconds) {
        f.flying = seconds;
        f.started = true;
        f.grounded = false;
        f.a = pose;
        f.rpm.fill(f.a.rpm);
        aim(f.a, F2(0));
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
        aim(f.a, demo ? F2(0) : radio.head);
    }
    M vp(float aspect) const { return projection(aspect, false); }
    M vpReverse(float aspect) const { return projection(aspect, true); }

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
        case SDL_EVENT_KEY_DOWN:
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
                pause(true);
            break;
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
            if (!offline)
                radio.switchButton(e.jbutton);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (radio.accepts(e.gbutton))
                button(SDL_GamepadButton(e.gbutton.button));
            break;
        }
    }

    void advance(double dt) {
        dt = clamp(dt, 0., .20);
        now += dt;
        if (!offline && SDL_WasInit(SDL_INIT_GAMEPAD)) {
            if (radio.update(dt, now))
                pause(true);
            // Sample even during a pause so a held switch cannot fire on resume.
            // The usual keys implement mode restrictions and sector restarts.
            const auto action = radio.switches(!paused && !demo && !quit, f.grounded);
            if (action == rc::Action::Reset)
                key(SDLK_R);
            else if (action == rc::Action::Mode)
                key(SDLK_F);
        }
        if (paused)
            return;
        if (demo) {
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
        if (sound.stream && !muted) {
            F2 sky = worldForecast(f.paris, alpine(), weather, sceneTime() * (traffic && demo ? 6. : 1.));
            sound.track.prepare(f,
                                f.crashed ? Listening::Crash
                                : demo    ? Listening::Demo
                                          : Listening::Pilot,
                                sky, 0, 0, traffic);
            sound.pump(f, !f.crashed && !trialFinished(), camera == 1 || downView, volume,
                       viewId() == 2 ? .54f * sinf(.29f * float(sceneTime())) : 0.f);
        }
    }

  private:
    CityRoute path;
    const bool offline;
    bool freeHud = true;
    CameraRig rig;
    int preferredView = 1;
    Sound sound;
    Impact crash;
    Mode startMode = GPS;
    bool showTrack = false, adaptive = false, fromLauncher = false;
    double soundInfoUntil = 0;
    double now = 0, fractionalTicks = 0, elapsed = 0;

    void fly(const Sticks &input, int ticks, double dt, bool live) {
        bool hit = false;
        if (f.crashed) {
            elapsed = min(elapsed + dt, crash.valid() ? crash.duration() : Immersion::length);
        } else if (!trialFinished()) {
            f.actorWeather = weather;
            f.actorLight = lighting;
            for (int i = 0; i < ticks; ++i) {
                f.tick(input);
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
                    break;
                }
                if (trialFinished())
                    break;
            }
        }
        ImpactView contact{crash.valid() ? &crash : nullptr, elapsed};
        WaterView wet{&crash.water, elapsed - (crash.valid() ? crash.waterAt : 0.)};
        const Pose pose = wet ? wet.pose() : contact ? contact.pose() : f.a;
        if (f.crashed)
            downView = false;
        aim(pose, live ? radio.head : F2(0), wet, contact);
        if (live) {
            sound.followImpact(contact);
            sound.follow(wet);
            radio.effects(f, !f.crashed && !trialFinished(), now, hit, wet ? wet.time : -1.);
        }
    }

    void setupManual() {
        f.select(startMode);
        f.acro = f.pilotProfile(radio.acro());
        aim(f.a, F2(0));
    }
    void resetView(bool automatic) {
        streetPad.reset();
        paused = false;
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
        environment();
        if (demo)
            route(0.);
        else
            setupManual();
    }
    void pause(bool wanted) {
        if (paused && !wanted)
            radio.discardSwitches();
        paused = wanted;
        radio.keyboard = {};
        if (radio.active())
            radio.needCentre = true;
        if (wanted)
            sound.silence();
    }
    void key(SDL_Keycode k) {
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
                startFree(f.rush.route().site, GPS);
            } else {
                const int map = f.paris ? 0 : 1, course = trialAt(map, f.departure);
                startTrial(course >= 0 ? course : defaultTrial(map), 0, true);
            }
        } else if (f.rush.active && paused && (k == SDLK_RETURN || k == SDLK_KP_ENTER))
            pause(false);
        else if (f.rush.active && k == SDLK_E && f.done && !paused)
            race.share(f);
        else if (f.rush.active && (k == SDLK_R || k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
            const int sector = k == SDLK_R && !f.done ? f.rush.cleared() : 0;
            startTrial(f.rush.course, sector, race.userFlight());
        } else if (k == SDLK_R)
            launch(currentSite(), false);
        else if (k == SDLK_RETURN || k == SDLK_KP_ENTER)
            launch(currentSite(), !demo);
        else if (k == SDLK_V && !paused && !f.crashed)
            selectCamera(downView ? camera : LaunchSettings::topDown);
        else if (k == SDLK_C && !paused && !f.crashed)
            selectCamera(downView ? camera : (camera + 1) % 3);
        else if (k == SDLK_H && !f.rush.active)
            hud = !hud;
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
                const auto count = alpine() ? alpineSites.size() : f.sites().size();
                launch((currentSite() + 1) % (count + (streetPad ? streetPads.size() : 0)), false);
            } else if (k == SDLK_B)
                f.select(f.mode == SPORT ? GPS : SPORT);
            else if (k == SDLK_F)
                f.select(Mode((f.mode + 1) % modeCount));
        }
    }
    void button(SDL_GamepadButton b) {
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
    void aim(const Pose &pose, F2 look, WaterView wet = {}, ImpactView hit = {}) {
        body = pose;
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
        rig.place(pose, float(sceneTime()), 1.f, false, camera, look, wet, f.perth, f.mode, f.paris, hit,
                  f.acro);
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
