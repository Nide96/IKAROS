#pragma once
#include "flight_map.hpp"
#include "flight_map_controls.hpp"
#include "trial_log.hpp"
#include "passport.hpp"
#include "city_routes.hpp"
#include "clock.hpp"
#include "i18n.hpp"
#include "performance.hpp"
#include "instructor.hpp"
#include "incident.hpp"
#include "review_controls.hpp"
#include "radio.hpp"
#include "sound.hpp"
#include "ui.hpp"
#include <deque>
namespace ik {
enum class Page {
    Title,
    Fly,
    Pause,
    Config,
    Result,
    Replay,
    Help,
    School,
    Workshop,
    Archive,
    Photo,
    Splash,
    Impact
};
inline bool inSequence(Page p) {
    return p == Page::Splash || p == Page::Impact;
}
struct Session {
    Flight f;
    mutable nav::FlightMap navigation;
    Log log;
    Training school;
    World normalWeather;
    int subject = 0;
    Radio radio;
    Sound sound;
    bool audioFocused = true;
    Renderer r;
    UI ui;
    Page page = Page::Title, back = Page::Title, returnPage = Page::Result;
    bool run = true, autoFly = false, hud = true, fullscreen = false, showFps = false, saved = false,
         captureRequested = false, muted = false;
    bool fromLauncher = false, adaptiveRequested = false;
    bool autoReviewEnabled = false, reviewingIncident = false;
    Incident incident;
    double reviewStart = 0;
    bool returningToLauncher() const { return fromLauncher && page == Page::Title; }
    static constexpr std::array<int, 9> titleOrder{0, 1, 7, 8, 2, 3, 4, 5, 6};
    int chosen = 0, setting = 0, camera = 0, previousCamera = 0, beforeVertical = 0;
    bool acroTab = false;
    int acroRow = 0;
    std::string acroStatus;
    double timer = 0, acc = 0, volume = .72, fps = 0, lastGate = -100;
    Sticks u{};
    std::string note;
    double noteUntil = 0;
    bool benchBlur = false;
    int benchRestarts = 0;
    PhysicsClock clock;
    Pacing pacing;
    std::array<double, cityTrials.size()> bestTimes{};
    trial::Personal personal;
    trial::Ghost imported;
    int trialGhost = trial::Own;
    bool returnToRamp = false;
    int lastTrial = -1;
    passport::Reward trialReward;
    bool trialRecord = false, trialStored = true;
    // The automatic urban preset leaves explicit command-line and menu choices intact.
    bool preferHighPerth = false;
    int cityPercent = 100;
    int valleyQuality = -1;
    float valleyScale = 1;
    void leavePerth() {
        r.scale = pacing.ceiling;
        if (valleyQuality >= 0) {
            r.quality = valleyQuality;
            r.scale = pacing.ceiling = valleyScale;
            valleyQuality = -1;
        }
    }
    Params initial, tuning;
    Coach coach;
    std::deque<Checkpoint> memory;
    Log archive, bestLog;
    std::vector<Record> files;
    Review review;
    Record selected;
    Page beforeBox = Page::Title;
    int listIndex = 0, bestScore = -1, rig = 0, dial = 0, flightRig = 0;
    bool ghost = true, guide = true, rewind = true, wantBench = false, testing = false, impactPending = false;
    bool inherit = false, studioAuto = false;
    double delay = -1, rate = 1, boxTime = 0;
    double solarTime = 0;
    double sequenceTime = 0;
    bool sequenceFirst = false, replayWeatherOverride = false;
    WaterView immersion() {
        Page source = page == Page::Photo ? photoFrom : page;
        if (source == Page::Replay)
            return playback().immersion();
        if (inSequence(source) || (source == Page::Result && f.crashed))
            return log.immersionAt(sequenceTime);
        return {};
    }
    ImpactView collision() {
        Page source = page == Page::Photo ? photoFrom : page;
        if (source == Page::Replay)
            return playback().collision();
        if (source == Page::Impact || (source == Page::Result && f.crashed))
            return {&log.impact, sequenceTime};
        return {};
    }
    std::array<double, 4> damage{1, 1, 1, 1};
    void tune(int sign) {
        switch (dial) {
        case 0:
            rig = (rig + sign + 4) % 4;
            tuning = preset(initial, rig);
            break;
        case 1:
            tuning.pack = clamp(tuning.pack + .005 * sign, .08, .55);
            break;
        case 2:
            tuning.ambient = clamp(tuning.ambient + sign, -15., 45.);
            break;
        case 3:
            guide = !guide;
            break;
        case 4:
            ghost = !ghost;
            break;
        case 5:
            rewind = !rewind;
            break;
        case 6:
            inherit = !inherit;
            break;
        case 7:
            pacing.automatic = !pacing.automatic;
            pacing.ceiling = r.scale;
            pacing.reset();
            break;
        case 8:
            studioAuto = !studioAuto;
            break;
        case 9:
            solarTime = sign > 0 ? (solarTime >= 4380 ? 0 : min(4380., solarTime + 300))
                                 : (solarTime <= 0      ? 4380
                                    : solarTime == 4380 ? 4200
                                                        : solarTime - 300);
            break;
        default: {
            int i = (dial - 10) / 3, gain = (dial - 10) % 3;
            auto &target = gain == 0 ? tuning.kp : gain == 1 ? tuning.ki : tuning.kd;
            double by = gain == 0 ? .005 : gain == 1 ? .001 : .00005;
            target[i] = clamp(target[i] + by * sign, 0., gain == 0 ? .35 : gain == 1 ? .22 : .003);
        }
        }
    }
    void remember(Checkpoint snap) {
        log.push(snap.f, snap.u, true);
        while (!memory.empty() && memory.front().f.flying < snap.f.flying - 5.04)
            memory.pop_front();
        memory.push_back(std::move(snap));
    }
    bool recoverable() const { return f.crashed && !memory.empty() && !autoFly && !memory.front().f.crashed; }
    void recover() {
        if (!recoverable())
            return;
        clock.stop();
        auto snap = memory.front();
        auto scores = school.best;
        f = snap.f;
        school = snap.lesson;
        school.best = scores;
        u = {};
        radio.keyboard = {};
        while (!log.frames.empty() && log.frames.back().t > f.flying)
            log.frames.pop_back();
        memory.clear();
        memory.push_back(snap);
        log.water = {};
        log.impact = {};
        log.assisted = true;
        saved = false;
        delay = -1;
        acc = 0;
        lastGate = -100;
        damage = f.health;
        page = Page::Pause;
        flash("Reprise prête   /   Entrée pour voler");
    }
    void sync() {
        if (!clock.enabled)
            return;
        int previous = f.passed;
        std::deque<Checkpoint> updates;
        if (!clock.take(f, school, u, updates))
            return;
        for (auto &cp : updates)
            remember(std::move(cp));
        if (f.passed > previous)
            lastGate = timer;
        if ((f.done || f.crashed || f.drillMiss) && (page == Page::Fly || page == Page::Pause))
            finishFlight();
    }
    void ask() {
        if (!archive.frames.empty())
            coach.ask(facts(review, archive, selected));
    }
    void inspect() {
        coach.cancel();
        if (files.empty())
            return;
        selected = files[listIndex];
        if (!readLog(selected, archive)) {
            archive.clear();
            flash("Journal illisible");
            return;
        }
        review.examine(archive, selected);
        boxTime = review.riskAt;
    }
    void box() {
        delay = -1;
        beforeBox = page;
        files = listLogs();
        listIndex = 0;
        archive.clear();
        if (beforeBox == Page::Pause || beforeBox == Page::Result) {
            if (log.frames.empty()) {
                flash("Aucune donnée de vol");
                return;
            }
            coach.cancel();
            archive = log;
            selected = {};
            selected.landing = f.landing;
            selected.score = f.score();
            selected.exercise = school.id + 1;
            selected.result = f.crashed                 ? "crash"
                              : f.rush.active && f.done ? "passed"
                              : school.finished         ? "passed"
                              : f.done                  ? "landed"
                                                        : "stopped";
            selected.cause = f.cause;
            selected.assisted = log.assisted;
            selected.free = f.freeFly;
            selected.unlimited = f.unlimited;
            selected.perth = f.perth;
            selected.paris = f.paris;
            selected.trial = f.rush.active ? f.rush.course : -1;
            selected.firstSector = f.rush.first;
            selected.split = f.rush.split;
            selected.raceSeconds = f.rush.elapsed(f.flying);
            selected.beacons = f.beacon;
            selected.stops = f.stops;
            selected.resting = f.perth && f.grounded && f.started ? f.resting : Site::None;
            review.examine(archive, selected);
            boxTime = review.riskAt;
        } else
            inspect();
        page = Page::Archive;
        if (studioAuto)
            ask();
    }
    Log &playback() { return returnPage == Page::Archive ? archive : log; }
    void positionExercise() {
        int g = school.focus;
        if (g >= 0) {
            // Recréer le décalage que le pilote doit apprendre à corriger.
            f.a.p = gate[g] + V(0, 0, 13) + drillOffset;
            f.passed = g;
            flash(fmt("Cercle %d   /   vise à moins de %.1f m", g + 1, school.tolerance));
        } else {
            f.a.p = start + up * 3.4;
            school.index = 1;
            flash("Descends à moins de 1 m/s");
        }
        f.anchor = f.a.p;
        f.started = true;
        f.grounded = false;
        f.rpm.fill(f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4 * f.c.maxN)));
        f.a.rpm = f.rpm[0];
        log.assisted = true;
    }
    V drillOffset{0};
    void loadTrial(int id) {
        personal.load(id);
        bestTimes[id] = personal.best.seconds();
        imported = {};
        if (trialGhost == trial::Imported && !trial::read(trial::name(id, false), imported, id))
            flash(tr("Fantôme importé indisponible", "Imported ghost unavailable"));
    }
    const trial::Ghost *rival() const {
        if (trialGhost == trial::Off || !f.rush.active)
            return nullptr;
        const auto &pace = trialGhost == trial::Imported ? imported : personal.best;
        return pace.course == f.rush.course ? &pace : nullptr;
    }
    std::optional<trial::Frame> ghostPose(const Flight &a) const {
        auto pace = rival();
        if (!pace || !a.rush.active || a.rush.start < 0 || a.rush.course != pace->course)
            return {};
        double t = a.rush.elapsed(a.flying);
        for (int i = 0; i < a.rush.first; ++i)
            t += pace->split[i];
        return pace->at(t);
    }
    void exportTrial() {
        auto path = trial::exportFile(archive, selected);
        flash(path.empty() ? tr("Export impossible", "Could not export ghost")
                           : tr("Fantôme créé dans runs/partage", "Ghost saved to runs/partage"));
    }
    void startRivoli(int sector = 0) { startTrial(0, sector); }
    void startTrial(int course, int sector = 0, bool practice = false) {
        lastTrial = course;
        if (page != Page::Title)
            record();
        reset(true, false, -1, true, cityTrials.at(course).map == 0);
        f.launchTrial(course, sector);
        loadTrial(course);
        trialReward = {};
        trialRecord = false;
        trialStored = true;
        log.assisted = practice || sector > 0;
        hud = true;
        camera = 1;
    }
    // Both alpine piers can be used in free flight. Aim back at the gates
    // from the far pier, just like the Vulkan pilot. Set the controller
    // mode last so that its position hold uses the new takeoff point.
    void chooseDeparture(unsigned site, Mode mode) {
        clock.stop();
        radio.lockArm();
        if (f.perth)
            f.launchCity(f.paris, site);
        else {
            const auto &pad = alpineSites.at(site);
            const auto to = pad.target - pad.probe;
            f.departure = site;
            f.a.p = pad.probe + foot * up;
            f.a.q = glm::angleAxis(atan2(-to.x, -to.z), up);
            f.resting = Site::Pad;
        }
        f.select(mode);
        r.temporal.invalidate();
        noteUntil = 0;
    }
    void restart() {
        if (f.rush.active) {
            const auto next = trial::retry(f.rush, personal, log.assisted, page == Page::Result);
            return startTrial(f.rush.course, next.sector, next.practice);
        }
        const auto departure = f.departure;
        const auto mode = f.mode;
        auto focus = school.focus;
        bool landing = school.soft;
        double tolerance = school.tolerance;
        record();
        reset(f.freeFly, autoFly, school.id, f.perth, f.paris);
        if (fromLauncher && f.unlimited && !autoFly)
            chooseDeparture(departure, mode);
        if (focus >= 0 || landing) {
            school.soft = landing;
            school.focus = focus;
            school.tolerance = tolerance;
            positionExercise();
        }
    }
    void train() {
        if (archive.frames.empty())
            return;
        int next = review.next;
        {
            std::lock_guard lock(coach.guard);
            if (coach.answer.next >= 0)
                next = coach.answer.next;
        }
        coach.cancel();
        if (beforeBox != Page::Title)
            home();
        if (selected.trial >= 0)
            return startTrial(selected.trial);
        subject = next;
        reset(false, false, next);
        if (next == 5 && review.weak >= 0) {
            school.focus = review.weak;
            drillOffset = review.miss[review.weak];
            drillOffset.z = 0;
            school.tolerance = clamp(review.offset[review.weak] * .65, .55, 1.7);
            positionExercise();
        } else if (next == 0 && review.descent > .95) {
            school.soft = true;
            positionExercise();
        }
    }
    void storeWorkshop() {
        std::ofstream out("local/atelier.cfg.tmp");
        out << std::setprecision(12) << rig << " " << guide << " " << ghost << " " << rewind << " " << inherit
            << " " << pacing.automatic << " " << studioAuto << " " << solarTime << "\n";
        out << tuning.pack << " " << tuning.ambient << "\n";
        for (auto gain : {tuning.kp, tuning.ki, tuning.kd})
            out << gain.x << " " << gain.y << " " << gain.z << "\n";
        out.close();
        std::error_code e;
        if (out)
            std::filesystem::rename("local/atelier.cfg.tmp", "local/atelier.cfg", e);
        if (!out || e)
            flash("Atelier non enregistré");
    }
    void restoreWorkshop() {
        std::ifstream in("local/atelier.cfg");
        int id;
        bool line, opponent, retry, breakage, adaptive, ai;
        double dawn;
        if (!(in >> id >> line >> opponent >> retry >> breakage >> adaptive >> ai >> dawn) || id < 0 ||
            id > 3 || !(dawn >= 0 && dawn <= 4380))
            return;
        Params p = preset(initial, id);
        if (!(in >> p.pack >> p.ambient) ||
            !(p.pack >= .08 && p.pack <= .55 && p.ambient >= -15 && p.ambient <= 45))
            return;
        for (auto gain : {&p.kp, &p.ki, &p.kd})
            for (int i = 0; i < 3; i++) {
                double &v = (*gain)[i];
                if (!(in >> v) || !(v >= 0 && v < 2))
                    return;
            }
        tuning = p;
        rig = id;
        guide = line;
        ghost = opponent;
        rewind = retry;
        inherit = breakage;
        pacing.automatic = adaptive;
        studioAuto = ai;
        solarTime = dawn;
    }
    void flash(std::string msg) {
        note = msg;
        noteUntil = timer + 2.7;
    }
    void init() {
        std::filesystem::create_directories("local");
        std::filesystem::create_directories("runs");
        std::filesystem::create_directories("captures");
        std::ifstream cfg("flight.cfg");
        if (cfg && !f.c.load(cfg))
            throw std::runtime_error("Paramètres flight.cfg invalides");
        tuning = initial = f.c;
        radio.readAcro();
        restoreWorkshop();
        bestScore = loadBest(listLogs(), bestLog);
        r.init();
        ui.init();
        school.load();
    }
    void reset(bool free = false, bool demo = false, int course = -1, bool city = false, bool paris = false) {
        reviewingIncident = false;
        if(sound.stream) sound.silence();
        r.temporal.invalidate();
        clock.stop();
        if (camera == 4)
            camera = beforeVertical;
        if (f.perth && !city)
            leavePerth();
        if (city && !f.perth && preferHighPerth) {
            valleyQuality = r.quality;
            valleyScale = r.scale;
            r.profile(2, cityPercent);
            pacing.ceiling = r.scale;
        }
        delay = -1;
        memory.clear();
        pacing.reset();
        solarTime = std::clamp(solarTime, 0., 4380.);
        if (school.id < 0)
            normalWeather = f.env;
        if (course >= 0)
            camera = course == 7 ? 1 : 0;
        radio.keyboard = {};
        radio.lockArm();
        if (radio.mapped())
            radio.needCentre = true;
        f.c = demo ? Params{} : tuning;
        flightRig = demo ? 0 : rig;
        f.reset();
        if (inherit && free && !demo && course < 0)
            f.health = damage;
        f.freeFly = free;
        if (city)
            f.launchCity(paris);
        navigation.reset();
        autoFly = demo;
        manual = false;
        pressLatched = radio.button(SDL_GAMEPAD_BUTTON_SOUTH);
        if (demo)
            statusInput("départ");
        school.setup(f, course);
        f.unlimited = f.freeFly && course < 0 && !testing;
        f.acro = !demo && !testing && course < 0 ? f.pilotProfile(radio.acro()) : AcroProfile{};
        if (demo)
            f.select(GPS);
        log.clear();
        sequenceFirst = impactPending = false;
        sequenceTime = 0;
        log.assisted = demo;
        acc = 0;
        saved = false;
        page = Page::Fly;
        lastGate = -100;
        noteUntil = 0;
        u = {};
    }
    void record() {
        if (!testing && !saved && log.frames.size() > 1) {
            saved = log.save(f, school, f.freeFly);
            if (saved && !log.assisted && f.done && f.passed == 3 && !f.freeFly && f.score() > bestScore) {
                bestLog = log;
                bestScore = f.score();
            }
            if (!saved)
                flash("Export impossible");
        }
    }
    void finishFlight() {
        clock.stop();
        if (f.rush.active && f.done && f.rush.complete() && !log.assisted && !f.rush.first &&
            !f.crashed && !f.drillMiss && !autoFly && f.mode == SPORT) {
            auto run = trial::fromLog(log, f.rush.course, f.rush.split);
            if (run) {
                double &best = bestTimes[f.rush.course];
                trialRecord = best == 0. || run->seconds() < best;
                trialStored = personal.consider(std::move(*run), !testing);
                if (!testing && trialStored)
                    trialReward = passport::earned(trial::total(personal.previous) == 0.,
                                                   f.rush.route().medals.award(f.rush.elapsed(f.flying)),
                                                   passport::aceRoute(f.rush.course));
                best = personal.best.seconds();
            } else
                trialStored = false;
        }
        if (f.done && school.id >= 0 && !log.assisted)
            school.complete(school.course() ? f.score() : 1000);
        // A collision on the very first physics tick may precede the first sample.
        if (f.inWater() && !log.water.valid())
            log.water.start(f.a, f.w, f.c.totalMass(), f.c.arm, f.waterRpm, f.perth);
        else if (f.crashed && f.impactRpm >= 0 && !log.impact.valid())
            log.impact.start(f);
        record();
        if (f.crashed) {
            impactPending = true;
            damage = f.health;
            if (!testing && log.sequenceLength() > 0) {
                sequenceTime = 0;
                sequenceFirst = true;
                page = log.water.valid() ? Page::Splash : Page::Impact;
                if (page == Page::Impact && school.id >= 0 && rewind && recoverable())
                    delay = timer + 2.6;
                noteUntil = 0;
                sound.impact = 0;
                return;
            }
            sound.impact = 1;
        }
        finishSequence();
    }
    void finishSequence() {
        showResult();
        reviewIncident();
    }
    bool canReviewIncident() const {
        return autoReviewEnabled && page == Page::Result && !testing && !autoFly && !studioAuto &&
               school.id < 0 && (f.crashed || f.drillMiss) && log.frames.size() > 1 && log.duration() > 0.;
    }
    void reviewIncident() {
        if (!canReviewIncident())
            return;
        // Use the last two Blackbox samples, without rewinding the live flight or recording it again.
        incident = Incident(f, &log.frames[log.frames.size() - 2].a.p);
        replay();
        reviewingIncident = true;
        reviewStart = log.play = max(0., log.duration() - 5.);
        camera = 1;
        r.temporal.invalidate();
    }
    void showResult(bool automatic = true) {
        page = Page::Result;
        sequenceTime = log.sequenceLength();
        if (f.crashed && school.id >= 0 && rewind && recoverable() && delay < 0)
            delay = timer + 2.6;
        if (automatic && studioAuto && !testing && !autoFly && delay < 0 && log.frames.size() > 1)
            box();
    }
    void replay() {
        if ((page == Page::Archive ? archive : log).frames.size() < 2)
            return;
        previousCamera = camera;
        returnPage = page;
        page = Page::Replay;
        replayWeatherOverride = false;
        delay = -1;
        playback().play = returnPage == Page::Archive ? max(0., boxTime - 3) : 0;
        rate = returnPage == Page::Archive ? .5 : 1;
        camera = 2;
    }
    void exitReplay() {
        if (reviewingIncident) {
            reviewingIncident = false;
            r.temporal.invalidate();
        }
        page = returnPage;
        camera = previousCamera;
    }
    void open(Page to) {
        if (page == Page::Result)
            delay = -1;
        back = page;
        page = to;
        setting = 0;
        acroTab = false;
        acroStatus.clear();
        radio.stage = 0;
        radio.feedback.clear();
    }
    void home() {
        clock.stop();
        if (f.perth)
            leavePerth();
        delay = -1;
        record();
        if (school.id >= 0) {
            f.env = normalWeather;
            school.id = -1;
        }
        camera = 0;
        page = Page::Title;
        manual = false;
        autoFly = false;
        chosen = 0;
        radio.stage = 0;
        f.reset();
        f.select(GPS);
    }
    const Params &acroEditorParams() const {
        if (back == Page::Pause)
            return f.acroParams();
        return f.launchAcro ? *f.launchAcro : tuning;
    }
    void adjustAcro(int sign, bool invert = false) {
        auto &p = radio.acro();
        const auto &rigParams = acroEditorParams();
        const auto active = rigParams.controls(p);
        int i = (acroRow - 2) / 2;
        if (invert) {
            if (acroRow < 2 || acroRow > 7)
                return;
            p.inverted[i] = !p.inverted[i];
        } else if (acroRow == 0) {
            p.tilt = sign ? std::clamp(int(std::lround(glm::degrees(p.angle()))) + sign, 0, 60) : -1;
        } else if (acroRow == 1) {
            p.fov = sign ? std::clamp(p.fov + sign, 55, 110) : 79;
        } else if (acroRow == 8) {
            p.throttle = sign ? (p.throttle + 4 + sign) % 3 - 1 : -1;
        } else if (acroRow % 2 == 0) {
            int current = int(std::lround(active.limit(i, rigParams.rates) / 20.)) * 20;
            p.rate[i] = sign ? std::clamp(current + sign * 20, 60, 1000) : 0;
            if (!sign)
                p.inverted[i] = false;
        } else {
            int inherited = radio.active() ? int(std::lround(radio.cal.expo * 100)) : 0;
            int current = active.expo[i] < 0 ? inherited : active.expo[i];
            p.expo[i] = sign ? std::clamp(int(std::lround(current / 5.)) * 5 + sign * 5, 0, 90) : -1;
        }
        acroStatus = radio.saveAcro() ? "Profil enregistré" : "Écriture impossible • réglage temporaire";
    }
    // A time trial suppresses wind without changing the pilot's free-flight preference.
    bool windEnabled() const { return !f.rush.active && f.env.breeze; }
    void trialNotice() {
        flash(f.rush.inGallery() ? "Rivoli   /   Sport sans vent"
                                 : tr("Défi   /   Sport sans vent", "Time trial   /   Sport, no wind"));
    }
    void apply(int sign) {
        if (acroTab)
            return adjustAcro(sign);
        if (radio.mapped() && ((setting >= 4 && setting < 7) || setting == 8)) {
            radio.feedback = tr("Axes dans le lanceur, courbes dans Pilotage Acro",
                                "Axes in launcher, curves in Acro controls");
            return;
        }
        auto &c = radio.cal;
        switch (setting) {
        case 0:
            r.profile((r.quality + sign + 3) % 3);
            break;
        case 1:
            r.scale = clamp(r.scale + .05f * sign, .5f, 1.25f);
            break;
        case 2:
            if (f.rush.active)
                trialNotice();
            else if (school.id < 0)
                f.env.breeze = !f.env.breeze;
            else
                flash("Vent imposé par l’exercice");
            break;
        case 3:
            volume = clamp(volume + .05 * sign, 0., 1.);
            muted = false;
            break;
        case 4:
            c.dead = clamp(c.dead + .005 * sign, .01, .29);
            break;
        case 5:
            c.expo = clamp(c.expo + .05 * sign, 0., .9);
            break;
        case 6:
            c.gain = clamp(c.gain + .05 * sign, .35, 1.4);
            break;
        case 7:
            if (radio.sony) {
                adaptiveRequested = radio.adaptive = !radio.adaptive;
                if (!radio.adaptive)
                    radio.resistance(0);
                else
                    radio.resistance(35);
            }
            break;
        case 8:
            radio.confirm();
            break;
        }
        if (setting <= 1) {
            preferHighPerth = false;
            valleyQuality = -1;
            pacing.ceiling = r.scale;
            pacing.reset();
        }
        if (radio.dev && setting >= 4 && setting < 7)
            c.save(radio.path);
    }
    bool manual = false, pressLatched = false, benchTaken = false;
    void radioDisconnected() {
        navigation.closeMap();
        u = {};
        radio.keyboard = {};
        if (page == Page::Photo && photoFrom == Page::Fly)
            photoFrom = Page::Pause;
        if (!testing && page == Page::Fly)
            page = Page::Pause;
        if (page == Page::Replay && reviewingIncident)
            rate = 0.;
        flash(radio.mapped() ? tr("Signal radio indisponible", "Radio signal lost")
                             : tr("Manette déconnectée", "Controller disconnected"));
    }
    void statusInput(const char *origin) const {
        std::string status = testing   ? "BENCHMARK"
                             : autoFly ? "DÉMONSTRATION"
                             : manual  ? "PILOTAGE MANUEL"
                                       : "VOL";
        auto line =
            fmt("%s | %s | %s %s | neutre %s | t %.2f s", status.c_str(), radio.labels(origin).c_str(),
                radio.sony       ? "DualSense"
                : radio.xbox     ? "Xbox"
                : radio.active() ? "SDL"
                                 : "clavier",
                radio.link.c_str(), radio.needCentre ? "en attente" : "validé", f.flying);
        std::cout << "IKAROS  " << line << std::endl;
        std::ofstream out("local/commandes.txt", std::ios::app);
        out << line << "\n";
    }
    void takeControl(const char *from) {
        if (page != Page::Fly || !autoFly)
            return;
        benchTaken = testing;
        testing = false;
        benchBlur = false;
        autoFly = false;
        manual = true;
        radio.discardSwitches();
        radio.keyboard = {};
        u = {};
        log.assisted = true;
        statusInput(from);
        if (const char *notice = radio.notice())
            flash(notice);
        else
            flash(radio.dev && radio.needCentre ? "Relâche les deux sticks" : "Pilotage manuel activé");
    }
    void checkButton(bool down) {
        if (down && !pressLatched && page == Page::Fly && autoFly)
            takeControl("Croix, état SDL");
        pressLatched = down;
    }
    void resumeFlight() {
        navigation.closeMap();
        // A complete switch tap and resume may share one SDL event batch.
        radio.discardSwitches();
        // A pad may have centred once while paused and moved again before resume.
        if (radio.active())
            radio.needCentre = true;
        page = Page::Fly;
    }
    void select() {
        if (page == Page::Fly && autoFly) {
            takeControl("Entrée");
            return;
        }
        if (testing)
            return;
        if (page == Page::Fly && f.perth && f.grounded && !f.started) {
            reset(true, true, -1, true, f.paris);
            return;
        }
        if (page == Page::Workshop) {
            tune(1);
            return;
        }
        if (page == Page::Archive) {
            replay();
            return;
        }
        if (page == Page::Title) {
            if (chosen == 0 || chosen == 1)
                reset(chosen == 1);
            if (chosen == 2)
                reset(false, true);
            if (chosen == 3)
                open(Page::Config);
            if (chosen == 4)
                open(Page::School);
            if (chosen == 5)
                box();
            if (chosen == 7 || chosen == 8)
                reset(true, false, -1, true, chosen == 8);
            if (chosen == 6)
                run = false;
        } else if (page == Page::School)
            reset(false, false, subject);
        else if (page == Page::Pause)
            resumeFlight();
        else if (page == Page::Config)
            apply(1);
        else if (page == Page::Result && f.rush.active)
            startTrial(f.rush.course);
        else if (page == Page::Result)
            restart();
        else if (page == Page::Help)
            page = back;
        else if (page == Page::Replay)
            exitReplay();
    }
    Page photoFrom = Page::Fly;
    double photoOpened = 0, photoDuration = 0;
    void openPhoto() {
        if (testing || (page != Page::Fly && page != Page::Replay && !inSequence(page)))
            return;
        if (page == Page::Fly) {
            clock.send(f, school, u, autoFly, false);
            sync();
            if (page != Page::Fly)
                return;
        }
        photoFrom = page;
        page = Page::Photo;
        r.cam.photo = Photo{};
        photoOpened = timer;
        r.cam.photo.instant = float(timer - photoDuration);
        noteUntil = 0;
    }
    void closePhoto() {
        page = photoFrom;
        photoDuration += timer - photoOpened;
        if (inSequence(page) && delay >= 0)
            delay += timer - photoOpened;
        if (page == Page::Fly) {
            lastGate += timer - photoOpened;
            radio.discardSwitches();
            radio.keyboard = {};
            if (radio.active())
                radio.needCentre = true;
            pressLatched = radio.button(SDL_GAMEPAD_BUTTON_SOUTH);
        }
    }
    bool viewingPerth() {
        Page source = page == Page::Photo ? photoFrom : page;
        return source == Page::Replay && !playback().frames.empty() ? playback().perth : f.perth;
    }
    bool previewHigh(bool perth) const { return perth && !f.perth && preferHighPerth; }
    const char *lightName(bool perth) const {
        constexpr const char *names[]{"Classique", "Soleil", "Heure bleue"};
        return names[previewHigh(perth) ? r.cityLight : r.lighting(perth)];
    }
    void switchLighting() {
        bool perth = viewingPerth();
        if (r.quality != 2 && !previewHigh(perth))
            return flash("Lumière   /   Profil Élevé requis");
        if (perth)
            r.cityLight = (r.cityLight + 1) % 3;
        else
            r.alpineLight = !r.alpineLight;
        flash(std::string(tr("Lumière   /   ", "Light   /   ")) + glText(lightName(perth)));
    }
    void photoKeys(SDL_Keycode k) {
        auto &photo = r.cam.photo;
        if (k == SDLK_O || k == SDLK_F8 || k == SDLK_ESCAPE)
            closePhoto();
        else if (k == SDLK_H)
            photo.guide = !photo.guide;
        else if (k == SDLK_T && viewingPerth())
            switchLighting();
        else if (k == SDLK_T)
            photo.light = (photo.light + 1) % 4;
        else if (k == SDLK_V)
            photo.composition = (photo.composition + 1) % 3;
        else if (k == SDLK_C && r.quality && photo.composition != 2)
            photo.shallow = !photo.shallow;
        else if (k == SDLK_F12 || k == SDLK_RETURN || k == SDLK_KP_ENTER)
            captureRequested = true;
        else if (k == SDLK_F11)
            fullscreen = !fullscreen;
        else if (k == SDLK_PAGEUP || k == SDLK_KP_PLUS)
            photo.orbit(0, 0, .17f);
        else if (k == SDLK_PAGEDOWN || k == SDLK_KP_MINUS)
            photo.orbit(0, 0, -.17f);
    }
    void escape() {
        if (page == Page::Config && acroTab) {
            acroTab = false;
            return;
        }
        if (page == Page::Workshop)
            storeWorkshop();
        switch (page) {
        case Page::Splash:
        case Page::Impact:
            showResult();
            break;
        case Page::Photo:
            closePhoto();
            break;
        case Page::Fly:
            page = Page::Pause;
            break;
        case Page::Pause:
            resumeFlight();
            break;
        case Page::Title:
            run = false;
            break;
        case Page::Replay:
            exitReplay();
            break;
        case Page::Archive:
            coach.cancel();
            page = beforeBox;
            break;
        case Page::Workshop:
        case Page::School:
        case Page::Config:
        case Page::Help:
            radio.stage = 0;
            if (radio.lastPressure)
                radio.resistance(0);
            page = back;
            break;
        case Page::Result:
            home();
            break;
        }
    }
    void changeMusic() {
        if (testing)
            return;
        sound.track.cycleMusic();
        flash(std::string(tr("Musique   /   ", "Music   /   ")) + glText(musicLabel(sound.track.music)));
    }
    void announceTrack() {
        flash(std::string(tr("Musique  /  ", "Music  /  ")) + sound.track.trackName());
    }
    void nextTrack() {
        if (testing)
            return;
        if (muted || sound.track.music == Music::Off)
            return flash(muted ? "Son coupé" : "Musique coupée");
        sound.track.nextTrack();
        announceTrack();
    }
    void key(SDL_Keycode k) {
        if (k == SDLK_SPACE && canReviewIncident())
            return reviewIncident();
        if (page == Page::Replay && reviewingIncident) {
            bool held = rate == 0.;
            if (review_controls::move(k, log.play, reviewStart, log.duration(), held)) {
                rate = held ? 0. : 1.;
                r.temporal.invalidate();
                return;
            }
            if (k == SDLK_ESCAPE || k == SDLK_SPACE)
                return exitReplay();
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_R) {
                exitReplay();
                return k == SDLK_R ? restart() : select();
            }
            if (k != SDLK_F11 && k != SDLK_F12)
                return;
        }
        if (navigation.expanded) {
            if (navigation.key(k))
                return;
            if (k == SDLK_HOME)
                navigation.toggleHome();
            if (k == SDLK_M || k == SDLK_ESCAPE || k == SDLK_P)
                resumeFlight();
            return;
        }
        if (page == Page::Fly && !testing && navigation.available(f, autoFly)) {
            if (k == SDLK_HOME)
                return navigation.toggleHome();
            if (k == SDLK_M) {
                page = Page::Pause;
                radio.keyboard = {};
                navigation.nearX = f.a.p.x;
                navigation.nearZ = f.a.p.z;
                navigation.openMap();
                return;
            }
        }
        if (k == SDLK_M && !testing) {
            muted = !muted;
            if (muted)
                sound.silence();
            flash(muted ? "Son coupé" : "Son activé");
            return;
        }
        if (k == SDLK_F4 && !testing && !autoFly) {
            if (page == Page::Title && chosen == 8)
                return startRivoli();
            if (f.perth && (page == Page::Fly || page == Page::Result || inSequence(page))) {
                if (!f.rush.active) {
                    returnToRamp = f.paris && f.departure == tunnelPad;
                    const int map = f.paris ? 0 : 1;
                    const int course = trial::atPad(map, f.departure, lastTrial);
                    return startTrial(course >= 0 ? course : defaultTrial(map));
                }
                const auto &track = f.rush.route();
                record();
                reset(true, false, -1, true, track.map == 0);
                f.launchCity(track.map == 0, returnToRamp ? tunnelPad : track.site);
                return;
            }
        }
        if (k == SDLK_F5 && !testing && (page == Page::Fly || page == Page::Replay || page == Page::Photo)) {
            Page source = page == Page::Photo ? photoFrom : page;
            bool paris = source == Page::Replay && !playback().frames.empty() ? playback().paris : f.paris;
            if (paris) {
                if (source == Page::Replay && !replayWeatherOverride) {
                    r.weather = playback().at(f).actorWeather;
                    replayWeatherOverride = true;
                }
                r.weather = (r.weather + 1) % 4;
                r.temporal.invalidate();
                constexpr const char *names[]{"Dégagé", "Pluie", "Neige", "Variable"};
                flash(std::string(tr("Météo   /   ", "Weather   /   ")) + glText(names[r.weather]));
            }
            return;
        }
        if (k == SDLK_L && !testing && (page == Page::Fly || page == Page::Replay || page == Page::Photo))
            return switchLighting();
        if (page == Page::Photo)
            return photoKeys(k);
        if (k == SDLK_O || k == SDLK_F8)
            return openPhoto();
        if (inSequence(page)) {
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_ESCAPE || k == SDLK_SPACE)
                return showResult();
            if (k == SDLK_BACKSPACE) {
                recover();
                return;
            }
            if (k == SDLK_R)
                return restart();
            if (k == SDLK_B)
                return home();
            if (k == SDLK_C) {
                camera = (camera + 1) % 3;
                return;
            }
            if (k == SDLK_J || k == SDLK_P)
                showResult(false);
            else if (k != SDLK_M && k != SDLK_F9 && k != SDLK_F3 && k != SDLK_I && k != SDLK_F12 &&
                     k != SDLK_F11 && k != SDLK_H)
                return;
        }
        if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && autoFly && page == Page::Fly) {
            takeControl("Entrée");
            return;
        }
        if (testing && k != SDLK_F9 && k != SDLK_I && k != SDLK_ESCAPE)
            return;
        if (k == SDLK_F10) {
            if (page == Page::Title)
                wantBench = true;
            else
                flash("Benchmark depuis le menu principal");
            return;
        }
        if (k == SDLK_TAB && (page == Page::Title || page == Page::Pause)) {
            open(Page::Workshop);
            return;
        }
        if (k == SDLK_J && (page == Page::Title || page == Page::Result || page == Page::Pause)) {
            box();
            return;
        }
        if (k == SDLK_BACKSPACE && page == Page::Result) {
            recover();
            return;
        }
        if (k == SDLK_F11) {
            fullscreen = !fullscreen;
            return;
        }
        if (k == SDLK_F12) {
            captureRequested = true;
            return;
        }
        if (k == SDLK_F2) {
            instruments = !instruments;
            return;
        }
        if (k == SDLK_F9 || k == SDLK_F3 || k == SDLK_I) {
            showFps = !showFps;
            pacing.detail = false;
            return;
        }
        if (k == SDLK_ESCAPE) {
            escape();
            return;
        }
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            select();
            return;
        }
        if (k == SDLK_F1 && page != Page::Workshop && page != Page::Archive && page != Page::Help &&
            page != Page::Config && page != Page::School) {
            if (page == Page::Fly)
                page = Page::Pause;
            open(Page::Help);
            return;
        }
        int dy = k == SDLK_DOWN ? 1 : k == SDLK_UP ? -1 : 0;
        if (page == Page::Workshop) {
            dial = (dial + 19 + dy) % 19;
            if (k == SDLK_LEFT || k == SDLK_RIGHT)
                tune(k == SDLK_RIGHT ? 1 : -1);
            if (k == SDLK_R) {
                damage.fill(1);
                tuning = preset(initial, rig);
                flash("Configuration restaurée");
            }
            if (k == SDLK_TAB)
                escape();
            return;
        }
        if (page == Page::Archive) {
            if (dy && beforeBox == Page::Title && !files.empty()) {
                listIndex = (listIndex + int(files.size()) + dy) % int(files.size());
                inspect();
            }
            if (!archive.frames.empty()) {
                if (k == SDLK_LEFT || k == SDLK_RIGHT)
                    boxTime = clamp(boxTime + (k == SDLK_RIGHT ? .5 : -.5), 0., archive.duration());
                if (k == SDLK_P)
                    replay();
                if (k == SDLK_Q)
                    ask();
                if (k == SDLK_E && selected.trial >= 0)
                    exportTrial();
                if (k == SDLK_N)
                    train();
            }
            if (k == SDLK_J)
                escape();
            return;
        }
        if (page == Page::School) {
            subject = (subject + 10 + dy) % 10;
            return;
        }
        if (page == Page::Title) {
            int row = std::find(titleOrder.begin(), titleOrder.end(), chosen) - titleOrder.begin();
            chosen = titleOrder[(row + int(titleOrder.size()) + dy) % titleOrder.size()];
            if (k == SDLK_K)
                open(Page::Config);
            if (k == SDLK_SPACE)
                select();
            return;
        }
        if (page == Page::Config) {
            if (k == SDLK_TAB && !radio.stage) {
                acroTab = !acroTab;
                acroStatus.clear();
                return;
            }
            if (acroTab) {
                acroRow = (acroRow + 9 + dy) % 9;
                if (k == SDLK_RIGHT || k == SDLK_LEFT)
                    adjustAcro(k == SDLK_RIGHT ? 1 : -1);
                if (k == SDLK_K || k == SDLK_BACKSPACE)
                    adjustAcro(0);
                if (k == SDLK_V)
                    adjustAcro(0, true);
                return;
            }
            if (!radio.stage)
                setting = (setting + 9 + dy) % 9;
            if (k == SDLK_RIGHT || k == SDLK_LEFT)
                apply(k == SDLK_RIGHT ? 1 : -1);
            if (k == SDLK_K && radio.active()) {
                setting = 8;
                apply(1);
            }
            if (k == SDLK_V && radio.rumble) {
                radio.feedback = SDL_RumbleGamepad(radio.dev, 11500, 17500, 400)
                                     ? "Impulsion envoyée à SDL"
                                     : "Vibration refusée par SDL";
            }
            return;
        }
        if (page == Page::Help)
            return;
        if (k == SDLK_N && page == Page::Fly && !autoFly && !testing && !f.started && f.grounded &&
            (f.perth || (fromLauncher && f.unlimited))) {
            const auto count = f.perth ? f.sites().size() : alpineSites.size();
            return chooseDeparture((f.departure + 1) % count, fromLauncher ? f.mode : GPS);
        }
        if (page == Page::Fly && f.perth) {
            if (f.rush.active && (k == SDLK_G || k == SDLK_B || k == SDLK_F || k == SDLK_T)) {
                trialNotice();
                return;
            }
            if (k == SDLK_V || (k == SDLK_C && camera == 4)) {
                if (camera == 4)
                    camera = beforeVertical;
                else {
                    beforeVertical = camera;
                    camera = 4;
                }
                return;
            }
            if (k == SDLK_G) {
                guide = !guide;
                flash(guide ? (f.paris ? "Circuit d’Iéna" : "Huit guidé") : "Exploration libre");
                return;
            }
            if (k == SDLK_Y) {
                if (r.quality == 0)
                    flash("Y   /   Choisir Équilibré ou Élevé");
                else {
                    auto &textures = (f.paris ? r.parisCity : r.city).surfaces.enabled;
                    textures = !textures;
                    flash(textures ? "Textures détaillées" : "Textures simples");
                }
                return;
            }
            if (k == SDLK_U) {
                if (r.quality != 2) {
                    flash("U   /   Choisir le profil Élevé");
                    return;
                }
                bool finer = pacing.ceiling <= 1.001f;
                r.scale = pacing.ceiling = finer ? 1.25f : 1.f;
                pacing.reset();
                flash(finer ? "125 %   /   Reflets pleine définition" : "100 %   /   Natif");
                return;
            }
            if (k == SDLK_F6) {
                pacing.city60 = !pacing.city60;
                pacing.riverAuto = true;
                r.scale = pacing.ceiling;
                pacing.reset();
                flash(pacing.city60 ? "Cible 60 FPS   /   Reflets adaptatifs"
                                    : "Cible 25 FPS   /   Économie");
                return;
            }
            if (k == SDLK_F7) {
                pacing.riverAuto = !pacing.riverAuto;
                pacing.reset();
                if (!pacing.riverAuto)
                    r.scale = pacing.ceiling;
                flash(pacing.riverAuto ? "Échelle adaptative" : "Échelle fixe");
                return;
            }
        }
        if (k == SDLK_C && school.id == 7 && page != Page::Replay) {
            flash("Cet exercice se pilote en FPV");
            return;
        }
        if (k == SDLK_C)
            camera = (camera + 1) % 3;
        if (k == SDLK_H)
            hud = !hud;
        if (page == Page::Replay) {
            auto &replayLog = playback();
            if (k == SDLK_LEFT || k == SDLK_RIGHT)
                replayLog.play =
                    clamp(replayLog.play + (k == SDLK_LEFT ? -3. : 3.), 0., replayLog.replayLength());
            if (k == SDLK_SPACE)
                rate = rate ? 0 : 1;
            if (dy)
                rate = dy == 1 ? (rate <= .25 ? .25 : rate * .5) : min(2., max(.25, rate * 2));
            return;
        }
        if (k == SDLK_R) {
            restart();
            return;
        }
        if (k == SDLK_P && (page == Page::Pause || page == Page::Result))
            replay();
        if (k == SDLK_B && (page == Page::Pause || page == Page::Result)) {
            home();
            return;
        }
        if (k == SDLK_K && page == Page::Pause)
            open(Page::Config);
        if ((k == SDLK_F || k == SDLK_B || k == SDLK_T) && school.id >= 0 && page == Page::Fly) {
            flash("Réglage imposé par l’exercice");
            return;
        }
        if ((k == SDLK_F || k == SDLK_B) && page == Page::Fly && !autoFly) {
            f.select(k == SDLK_B ? (f.mode == SPORT ? GPS : SPORT) : Mode((f.mode + 1) % modeCount));
            flash(std::string("Mode ") + modes[f.mode]);
            return;
        }
        if (k == SDLK_T && page == Page::Fly) {
            f.env.breeze = !f.env.breeze;
            flash(f.env.breeze ? "Vent actif" : "Air calme");
        }
        if (k == SDLK_X && page == Page::Fly && f.freeFly && school.id == -1)
            finishFlight();
    }
    void padKey(SDL_GamepadButton b) {
        if (b == SDL_GAMEPAD_BUTTON_NORTH && canReviewIncident())
            return reviewIncident();
        if (page == Page::Replay && reviewingIncident) {
            if (const auto k = review_controls::key(b); k != SDLK_UNKNOWN)
                return key(k);
            if (b == SDL_GAMEPAD_BUTTON_SOUTH)
                return key(SDLK_RETURN);
            if (b == SDL_GAMEPAD_BUTTON_WEST)
                return key(SDLK_R);
            if (b == SDL_GAMEPAD_BUTTON_NORTH || b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_START)
                return key(SDLK_SPACE);
            return;
        }
        if (navigation.expanded)
            return key(nav::mapKey(b, navigation.editing));
        if (b == SDL_GAMEPAD_BUTTON_BACK && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) &&
            page == Page::Fly && !testing && navigation.available(f, autoFly))
            return key(SDLK_M);
        if (b == SDL_GAMEPAD_BUTTON_EAST && page == Page::Fly && f.paris && !f.departure &&
            !f.rush.active && !autoFly && !testing && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
            return key(SDLK_G);
        if (b == SDL_GAMEPAD_BUTTON_LEFT_STICK && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
            return nextTrack();
        if (b == SDL_GAMEPAD_BUTTON_RIGHT_STICK && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
            return changeMusic();
        if (page == Page::Config && b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)
            return key(SDLK_TAB);
        if (b == SDL_GAMEPAD_BUTTON_WEST && !autoFly &&
            ((page == Page::Title && chosen == 8) ||
             (page == Page::Fly && f.perth && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))))
            return key(SDLK_F4);
        // Xbox has no clickable touchpad. Keep RB available for settings in pause.
        if (radio.xbox && b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER &&
            (page == Page::Fly || page == Page::Photo || page == Page::Replay || inSequence(page)))
            return key(SDLK_O);
        if (radio.xbox && page == Page::Replay && b == SDL_GAMEPAD_BUTTON_SOUTH)
            return key(SDLK_SPACE);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) &&
            (page == Page::Fly || page == Page::Replay || page == Page::Photo)) {
            Page source = page == Page::Photo ? photoFrom : page;
            if (source == Page::Replay && !playback().frames.empty() ? playback().paris : f.paris)
                return key(SDLK_F5);
        }
        if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) &&
            (page == Page::Fly || page == Page::Replay || page == Page::Photo))
            return key(SDLK_L);
        if (b == SDL_GAMEPAD_BUTTON_TOUCHPAD)
            return key(SDLK_O);
        if (page == Page::Photo) {
            switch (b) {
            case SDL_GAMEPAD_BUTTON_SOUTH:
                return key(SDLK_F12);
            case SDL_GAMEPAD_BUTTON_EAST:
            case SDL_GAMEPAD_BUTTON_START:
                return key(SDLK_ESCAPE);
            case SDL_GAMEPAD_BUTTON_WEST:
                return key(SDLK_V);
            case SDL_GAMEPAD_BUTTON_NORTH:
                return key(SDLK_T);
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                return key(SDLK_H);
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                return key(SDLK_C);
            default:
                return;
            }
        }
        if (page == Page::Fly && autoFly && b == SDL_GAMEPAD_BUTTON_SOUTH) {
            pressLatched = true;
            takeControl("Croix, événement SDL");
            return;
        }
        if (testing && b != SDL_GAMEPAD_BUTTON_START && b != SDL_GAMEPAD_BUTTON_EAST)
            return;
        if (b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER &&
            (page == Page::Result || page == Page::Pause || inSequence(page))) {
            key(SDLK_J);
            return;
        }
        if (b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER && page == Page::Title) {
            key(SDLK_TAB);
            return;
        }
        if (b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER && page == Page::Archive)
            return key(SDLK_E);
        if (b == SDL_GAMEPAD_BUTTON_WEST && page == Page::Archive) {
            key(SDLK_N);
            return;
        }
        if (b == SDL_GAMEPAD_BUTTON_NORTH && page == Page::Archive) {
            ask();
            return;
        }
        if (b == SDL_GAMEPAD_BUTTON_SOUTH)
            key(SDLK_RETURN);
        if (b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_START)
            key(SDLK_ESCAPE);
        if (b == SDL_GAMEPAD_BUTTON_NORTH) {
            bool vertical = page == Page::Fly && f.perth && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
            key(page == Page::Config || vertical ? SDLK_V : SDLK_C);
        }
        if (b == SDL_GAMEPAD_BUTTON_WEST)
            key(page == Page::Config ? SDLK_K : page == Page::Pause ? SDLK_B : SDLK_R);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_UP && page == Page::Fly &&
            radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
            return key(SDLK_B);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_UP)
            key(page == Page::Fly ? SDLK_F2 : SDLK_UP);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN)
            key(page == Page::Fly ? SDLK_T : SDLK_DOWN);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT && page == Page::Fly && !f.started &&
            (f.perth || (fromLauncher && f.unlimited)) && radio.button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
            return key(SDLK_N);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)
            key(page == Page::Fly ? SDLK_F : SDLK_RIGHT);
        if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT)
            key(page == Page::Fly ? SDLK_H : SDLK_LEFT);
        if (b == SDL_GAMEPAD_BUTTON_BACK)
            key(page == Page::Pause || page == Page::Result || inSequence(page) ? SDLK_P : SDLK_F1);
        if (b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER && page == Page::Pause)
            key(SDLK_K);
        if (b == SDL_GAMEPAD_BUTTON_LEFT_STICK && page == Page::Fly && f.freeFly)
            key(SDLK_X);
        if (b == SDL_GAMEPAD_BUTTON_RIGHT_STICK)
            key(SDLK_F9);
    }
    void mouse(float x, float y, bool click) {
        if (navigation.expanded)
            return;
        if (click && autoFly && page == Page::Fly && !testing && abs(x - ui.w / 2) < 312 && y >= ui.h - 105 &&
            y <= ui.h - 68) {
            takeControl("clic");
            return;
        }
        if (testing)
            return;
        float mx = x - ui.w * .5f, my = y - ui.h * .5f;
        if (page == Page::Config && !radio.stage && click && mx >= 240 && mx <= 480 &&
            my >= -264 && my < -210)
            return key(SDLK_TAB);
        if (page == Page::Workshop) {
            if (mx >= -492 && mx < -48 && my >= -210 && my < 190) {
                dial = int((my + 210) / 40);
                if (click)
                    tune(mx < -253 ? -1 : 1);
            } else if (mx >= 128 && mx < 479 && my >= -116 && my < 34) {
                dial = 10 + int((my + 116) / 50) * 3 + int((mx - 128) / 117);
                if (click)
                    tune(fmod(mx - 128, 117) < 58 ? -1 : 1);
            } else if (click && my > 250 && my < 305) {
                if (mx < -343)
                    escape();
                else if (mx < -10)
                    key(SDLK_R);
            }
            return;
        }
        if (page == Page::Archive && click) {
            if (mx > 65 && mx < 490 && my > -20 && my < 30) {
                if (mx >= 294 && trial::eligible(selected))
                    exportTrial();
                else
                    train();
                return;
            }
            if (my > 282 && my < 322 && mx > -490 && mx < 490) {
                if (mx < -360)
                    escape();
                else if (mx < -236)
                    replay();
                else if (mx > -40 && mx < 160)
                    ask();
                else if (mx > 200)
                    train();
                return;
            }
        }
        if (click && (page == Page::Pause || page == Page::Result) && my > 178 && my < 213 && mx >= 210 &&
            mx < 395) {
            box();
            return;
        }
        if (page == Page::Archive && click && !archive.frames.empty() && x >= ui.w / 2 - 490 &&
            x <= ui.w / 2 + 490 && y > ui.h / 2 + 47 && y < ui.h / 2 + 200) {
            boxTime = archive.duration() * sat((x - ui.w / 2 + 490) / 980);
        } else if (page == Page::Title && click && x > ui.w * .074 + 548 && x < ui.w * .074 + 688 &&
                   y > ui.h - 62 && y < ui.h - 27)
            key(SDLK_TAB);
        else if (page == Page::Title && click && x >= ui.w * .074f + 416 && x <= ui.w * .074f + 538 &&
                 y >= ui.h - 62 && y <= ui.h - 27) {
            key(SDLK_F9);
        } else if (page == Page::School && x > ui.w / 2 - 480 && x < ui.w / 2 - 40) {
            int i = int(floor((y - ui.h / 2 + 184) / 40));
            if (i >= 0 && i < 10) {
                subject = i;
                if (click)
                    select();
            }
        } else if (page == Page::Title && x > ui.w * .074 && x < ui.w * .074 + 340) {
            int i = int(floor((y - ui.h * .5 + 53) / 34));
            if (i >= 0 && i < int(titleOrder.size())) {
                chosen = titleOrder[i];
                if (click)
                    select();
            }
        } else if (page == Page::Config && x > ui.w / 2 - 482 && x < ui.w / 2 + 17 && !radio.stage) {
            int i = int(floor((y - ui.h / 2 + 182) / 46));
            if (i >= 0 && i < 9) {
                (acroTab ? acroRow : setting) = i;
                if (click)
                    apply(x > ui.w / 2 - 164 ? 1 : -1);
            }
        }
    }
    void tick(double dt, bool live) {
        timer += dt;
        if (live) {
            bool blocked = radio.needCentre;
            if (radio.update(dt, timer))
                radioDisconnected();
            // Consume edges on inactive pages as well. Restart remains available
            // after a crash, but no switch can dismiss pause, playback or a menu.
            const bool flying = page == Page::Fly;
            const bool enabled = !testing && !autoFly && (flying || inSequence(page) || page == Page::Result);
            const auto action = radio.switches(enabled, f.grounded);
            if (action == rc::Action::Reset)
                key(SDLK_R);
            else if (action == rc::Action::Mode && flying)
                key(SDLK_F);
            checkButton(radio.button(SDL_GAMEPAD_BUTTON_SOUTH));
            if (page == Page::Photo) {
                const bool *keys = SDL_GetKeyboardState(nullptr);
                auto axes = radio.active() && !radio.needCentre ? radio.cal.process(radio.raw) : Sticks{};
                r.cam.photo.orbit(
                    float(dt * 1.52 * (axes.roll + keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT])),
                    float(dt * 1.12 * (axes.pitch + keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN])),
                    float(dt * 1.85 * (radio.lowThrottle() ? axes.yaw : axes.gas)));
            }
            if (manual && page == Page::Fly && blocked && !radio.needCentre && radio.active()) {
                statusInput("sticks au neutre");
                flash("Sticks actifs");
            }
        }
        if (delay >= 0 && (page == Page::Result || page == Page::Impact) && timer >= delay)
            recover();
        if (page == Page::Fly) {
            f.actorWeather = r.weather;
            f.actorLight = r.cityLight;
            if (live && !autoFly) {
                bool customAcro = !testing && school.id < 0;
                f.acro = customAcro ? f.pilotProfile(radio.acro()) : AcroProfile{};
                u = radio.sticks(dt, f.mode, customAcro, &f.acro);
            }
            if (!clock.enabled) {
                acc += dt;
                while (acc >= step) {
                    if (autoFly)
                        u = f.tutor();
                    int was = f.passed;
                    bool wasGrounded = f.grounded;
                    f.tick(u);
                    acc -= step;
                    school.update(f, u);
                    if (f.started && !(wasGrounded && f.grounded) &&
                        ((log.ticks++ % 16) == 0 || f.grounded || f.crashed || f.done || f.drillMiss ||
                         f.gateSample()))
                        remember({f, school, u});
                    if (was < f.passed)
                        lastGate = timer;
                    if (f.crashed || f.done || f.drillMiss) {
                        finishFlight();
                        break;
                    }
                }
            }
        } else if (inSequence(page)) {
            // Le premier rendu doit montrer l'instant du contact même si une trame a tardé.
            if (!sequenceFirst)
                sequenceTime += dt;
            if (sequenceTime >= log.sequenceLength())
                finishSequence();
        } else if (page == Page::Replay) {
            auto &a = playback();
            a.play += dt * rate;
            if (reviewingIncident && rate > 0. && a.play >= a.duration()) {
                a.play = a.duration();
                exitReplay();
            } else if (a.play >= a.replayLength()) {
                a.play = a.replayLength();
                rate = 0;
            }
        }
        sequenceFirst = false;
        if (clock.enabled) {
            clock.send(f, school, u, autoFly, page == Page::Fly && !(testing && benchBlur));
            if (page != Page::Fly)
                sync();
        }
        double speed = page == Page::Replay ? rate : 1.;
        sound.follow((inSequence(page) || page == Page::Replay) ? immersion() : WaterView{}, speed);
        sound.followImpact((page == Page::Impact || page == Page::Replay) ? collision() : ImpactView{},
                           speed);
        if (live) {
            if (page != Page::Config || !radio.adaptive)
                radio.effects(f, page == Page::Fly, timer, impactPending,
                              page == Page::Splash ? sequenceTime : -1.);
            impactPending = false;
            if (sound.stream && !testing) {
                const bool replay = page == Page::Replay;
                if (!audioFocused || muted || !volume || page == Page::Pause || page == Page::Photo ||
                    (replay && rate == 0.)) {
                    if (sound.vol > 0.)
                        sound.silence();
                } else {
                    Flight a = replay ? playback().at(f) : f;
                    if (page == Page::Title && (chosen == 7 || chosen == 8))
                        a.launchCity(chosen == 8);
                    const bool crash = inSequence(page) || (replay && (immersion() || collision()));
                    Listening scene = crash               ? Listening::Crash
                                      : replay            ? Listening::Replay
                                      : page == Page::Fly ? (autoFly ? Listening::Demo : Listening::Pilot)
                                                          : Listening::Menu;
                    int focus = page == Page::Title      ? chosen
                                : page == Page::Config   ? (acroTab ? 20 + acroRow : setting)
                                : page == Page::Workshop ? dial
                                : page == Page::Archive  ? listIndex
                                : page == Page::School   ? subject
                                                         : 0;
                    int weather = replay && !replayWeatherOverride ? a.actorWeather : r.weather;
                    F2 sky = a.paris ? parisForecast(weather, a.streetTime()) : F2(0);
                    sound.track.prepare(a, scene, sky, int(page), focus);
                    sound.pump(a, !crash && (page == Page::Fly || replay), camera == 1, volume,
                               camera == 2 ? .54f * sinf(timer * .29f) : 0.f);
                }
            }
        }
    }
    bool instruments = false;
    void schoolMenu();
    void workshop();
    void blackbox();
    void overlays(const Flight &);
    void graph();
    void trainingHud(const Flight &);
    void title();
    void config();
    void acroConfig();
    void help();
    void display(const Flight &a);
    void trialHud(const Flight &a);
    void result();
    void photoPanel();
    void sequencePanel(WaterView, ImpactView);
    void draw(int w, int h) {
        r.economyMirror = pacing.riverAuto && pacing.economyMirror;
        auto wet = immersion();
        auto hit = collision();
        // A Perth replay and its photo mode share the same temporary quality preset.
        auto renderView = [&](const Flight &a, float time, int menu, int view, F2 look) {
            int originalQuality = r.quality;
            float originalScale = r.scale;
            if (previewHigh(a.perth))
                r.profile(2, cityPercent);
            int currentWeather = r.weather;
            if (!replayWeatherOverride && (page == Page::Replay || (page == Page::Photo && photoFrom == Page::Replay)))
                r.weather = a.actorWeather;
            r.render(w, h, a, time, menu, view, look, wet, hit, !autoFly && !testing);
            r.weather = currentWeather;
            r.quality = originalQuality;
            r.scale = originalScale;
        };
        if (page == Page::Photo) {
            auto &photo = r.cam.photo;
            Flight frozen = photoFrom == Page::Replay ? playback().at(f) : f;
            r.dawn = photo.hour(float(sat((solarTime + frozen.flying * 10) / 4380.)));
            r.ribbon = r.phantom = false;
            r.track = nullptr;
            if (wet)
                frozen.a = wet.pose();
            else if (hit)
                frozen.a = hit.pose();
            renderView(frozen, photo.instant, 0, 3, F2(0));
            if (!captureRequested && (photo.guide || timer < noteUntil)) {
                ui.begin(w, h);
                photoPanel();
                ui.end();
            }
            return;
        }
        Flight a = page == Page::Replay ? playback().at(f) : f;
        if (page == Page::Replay && reviewingIncident) {
            a.drillMiss = false;
            // A Blackbox pose alone has no split data. The live rewind buffer
            // still contains the judge's state at each of these samples.
            if (f.rush.active) {
                for (auto it = memory.rbegin(); it != memory.rend(); ++it)
                    if (it->f.flying <= a.flying) {
                        a.rush = it->f.rush;
                        break;
                    }
            }
        }
        if (page == Page::Title && (chosen == 7 || chosen == 8)) {
            a.perth = true;
            a.paris = chosen == 8;
        }
        bool flying = page == Page::Fly || page == Page::Replay;
        if (wet)
            a.a = wet.pose();
        else if (hit)
            a.a = hit.pose();
        r.dawn = float(sat(((testing ? 0 : solarTime) + a.flying * 10) / 4380.));
        bool path =
            page == Page::Replay ? (returnPage == Page::Archive ? !selected.free : !f.freeFly) : !a.freeFly;
        r.ribbon = path && guide && hud && flying && !testing && !wet && !hit;
        r.track = page == Page::Replay && !wet && !hit ? &playback() : nullptr;
        r.phantom = page == Page::Fly && ghost && !autoFly && !a.freeFly && a.started && school.focus < 0 &&
                    bestScore >= 0 && a.flying < bestLog.duration();
        if (r.phantom) {
            bestLog.play = a.flying;
            r.ghost = bestLog.at(f).a;
        } else if (page == Page::Fly && a.rush.active && !autoFly) {
            if (auto pose = ghostPose(a)) {
                r.ghost = {};
                r.ghost.p = pose->p;
                r.ghost.q = pose->q;
                r.phantom = true;
            }
        }
        if (r.phantom && glm::distance(r.ghost.p, a.a.p) < .38)
            r.phantom = false;
        renderView(a, float(timer - photoDuration),
                   page == Page::Title            ? 1
                   : (flying || inSequence(page)) ? 0
                                                  : 2,
                   camera, radio.head);
        ui.begin(w, h);
        if (navigation.expanded && page == Page::Pause) {
            navigation.draw(ui, a, ui.w, ui.h);
            return ui.end();
        }
        if (page == Page::Workshop)
            workshop();
        if (page == Page::Archive)
            blackbox();
        if (page == Page::Title)
            title();
        if (page == Page::Config)
            config();
        if (page == Page::School)
            schoolMenu();
        if (page == Page::Help)
            help();
        if ((wet || hit) && (inSequence(page) || page == Page::Replay)) {
            if (hud || page == Page::Replay)
                sequencePanel(wet, hit);
        } else if (flying && (hud || page == Page::Replay)) {
            display(a);
            overlays(a);
            if (page == Page::Fly && !instruments && !testing && navigation.available(a, autoFly))
                navigation.draw(ui, a, ui.w, ui.h);
        } else if (page == Page::Fly && !autoFly && !testing && a.grounded && radio.armLocked()) {
            if (const char *notice = radio.notice()) {
                ui.box(ui.w * .5 - 222, ui.h - 104, 444, 33, glass);
                ui.label(notice, ui.w * .5, ui.h - 82, 14, gold, 1, 0, .5);
            }
        }
        if (flying && hud && school.id >= 0 && !school.course() && page == Page::Fly)
            trainingHud(a);
        if (page == Page::Pause || page == Page::Result)
            result();
        if (timer < noteUntil) {
            ui.box(ui.w * .5f - 157, ui.h - 152, 314, 35, glass);
            ui.label(note, ui.w / 2, ui.h - 129, 15, white, 1, .1, .5);
        }
        if (showFps) {
            float left = ui.w - 236;
            ui.box(left, 84, 205, 36, fade(dark, .91f));
            ui.box(left, 84, 3, 36, aqua);
            if (fps > 0) {
                ui.label(fmt("%.1f FPS", fps), left + 13, 108, 16, aqua, 1);
                ui.label(fmt("%.2f ms", 1000. / fps), ui.w - 43, 107, 13, white, 2, 0, 1);
            } else {
                ui.label("FPS  /  Mesure...", left + 13, 107, 14, aqua, 2);
            }
        }
        if (showFps && pacing.detail)
            graph();
        ui.end();
    }
};
} // namespace ik
