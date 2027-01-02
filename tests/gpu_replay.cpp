// Fixed-step recording, the actual interactive controls and HUD geometry.
// No window, audio device, graphics driver or player directory.
#include "gpu/pilot.hpp"
#include "gpu/hud.hpp"
#include "gpu/review_inspection.hpp"
#include <iostream>

using namespace ik;
using gpu::Pilot;
namespace fs = std::filesystem;
namespace {
void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void key(Pilot &p, SDL_Keycode code) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = code;
    p.event(e);
}

void timeline() {
    gpu::FailureReplay r;
    Flight f;
    f.grounded = false;
    f.started = f.continuousTraffic = true;
    f.streetOffset = 1.5;
    f.rush.begin(trialAt(0, 0));
    const Sticks input{.15, -.4, .6, .3};
    r.seed(f, input, {});
    for (int tick = 1; tick <= 480 * 8 + 3; ++tick) {
        const auto previous = f.a.p;
        f.flying = f.t = tick * step;
        f.a.p = V(f.t, 1., 0.);
        f.a.v = V(1., 0., 0.);
        f.a.q = glm::angleAxis(f.t, up);
        if (tick == 480 * 5)
            ++f.rush.next;
        if (tick == 480 * 8 + 3)
            f.solidHit("Impact urbain", -right);
        r.record(f, input, F2(.1f, 0.f), previous, .5);
    }
    check(r.pending() && r.info.gate == 2 && r.duration() == 5., "Missing five-second contact clip");
    r.advance(.25);
    check(r.pending(), "Cut the original impact short");
    r.advance(.25);
    check(r.playing() && std::abs(r.shown.a.p.x - f.t + 5.) < 1.e-10 &&
              r.shown.rush.next == 0 && !r.shown.crashed && r.controls.yaw == input.yaw,
          "Wrapped timeline or pre-contact controls");
    r.advance(2.121);
    check(std::abs(r.shown.streetTime() - (f.t - 5. + 2.121 + 1.5)) < 1.e-10 &&
              std::abs(glm::length(r.shown.a.q) - 1.) < 1.e-6 && r.shown.rush.next == 1,
          "Pose, street clock or gate progress diverged");
    const auto heldAt = r.position();
    check(r.control(SDLK_LEFT) && r.held() && r.shown.rush.next == 0 &&
              std::abs(r.position() - heldAt + .25) < 1.e-10, "Rewind did not recross the gate");
    const auto still = r.shown.a.p;
    r.advance(2.);
    check(r.held() && r.shown.a.p == still && r.control(SDLK_RIGHT) && r.shown.rush.next == 1 &&
              std::abs(r.position() - heldAt) < 1.e-10, "Held frame or forward step changed history");
    check(r.control(SDLK_DOWN) && !r.held(), "Resume after seeking");
    r.advance(2.9);
    check(r.playing() && r.shown.a.p == f.a.p && r.position() == 5., "Lost final partial frame");
    r.advance(.35);
    r.advance(3.);
    check(!r.playing() && !r.pending() && r.available() && f.crashed, "Replay looped or erased the result");
    r.toggle();
    check(r.playing() && r.position() == 0., "Manual restart did not rewind");
    check(r.control(SDLK_UP) && r.held() && r.position() == 4. &&
              std::abs(r.metresLeft() - 1.) < 1.e-10, "Jump across wrapped history or partial last frame");
    check(r.control(SDLK_RIGHT) && std::abs(r.metresLeft() - .75) < 1.e-10, "Interpolated path length");
    check(r.control(SDLK_UP) && std::abs(r.metresLeft() - 1.) < 1.e-10, "Repeated jump drifted");
    check(r.control(SDLK_DOWN) && !r.held(), "Could not continue from last second");
    r.advance(1.);
    check(r.metresLeft() == 0., "Contact should have no remaining distance");
    r.reset();
    check(!r.available() && r.duration() == 0., "Restart kept a stale failure");
}

void bentPath() {
    gpu::FailureReplay r;
    Flight f;
    f.grounded = false;
    f.started = true;
    f.a.p = V(0);
    r.seed(f, {}, {});
    for (int tick = 1; tick <= 480; ++tick) {
        const auto before = f.a.p;
        f.flying = f.t = tick * step;
        f.a.p = V(std::min(f.t, .5), std::max(0., f.t - .5), 0.);
        f.a.v = tick <= 240 ? V(1, 0, 0) : V(0, 1, 0);
        if (tick == 480)
            f.drillMiss = true;
        r.record(f, {}, F2{}, before, 0.);
    }
    r.advance(0.);
    check(r.control(SDLK_UP) && r.position() == 0. && std::abs(r.metresLeft() - 1.) < 1.e-9,
          "Distance cut across a corner");
    check(r.speeds.front() == 0 && std::abs(r.speeds.back() - 3.6) < .001 &&
              r.speedScale >= r.speeds.back(), "Speed plot scale");
    double t = 14.;
    bool held = false;
    check(review_controls::move(SDLK_UP, t, 10., 15., held) && held && t == 14.,
          "Absolute Blackbox timestamp");
    check(review_controls::move(SDLK_UP, t, 21.75, 22., held) && held && t == 21.75,
          "Short Blackbox interval");
}

void explanation() {
    Flight f;
    f.rush.begin(int(cityTrials.size()) - 1);
    f.rush.checkpoint = 5; // a real intermediate target, not a sector index
    f.drillMiss = true;
    f.cause = "Porte manquée";
    const auto &track = f.rush.route();
    const auto axis = track.markNormal(5), side = glm::normalize(glm::cross(axis, up));
    const V centre = track.mark(5) + side * (track.markRadius(5) + .25);
    const V previous = centre - axis * .1;
    f.a.p = centre + axis * .1;
    for (bool en : {true, false}) {
        english = en;
        const Incident info(f, &previous);
        check(info.gate == 6 && std::abs(info.offset - .25) < 1.e-6 &&
                  info.advice.find(en ? "left" : "gauche") != std::string::npos &&
                  info.reason == (en ? "Missed gate" : "Porte manquée"),
              "Wrong gate or advice for a right-side miss");
        check(info.gateX > 1. && std::abs(info.gateY) < 1.e-6, "Gate diagram mirrored");
        check(Incident(f).offset == 0., "Invented a distance without a crossing");
    }
}

void bounds(const Pilot &p) {
    gpu::HudLayout hud;
    hud.rasterize();
    hud.replay = &p.replay;
    for (bool en : {true, false}) {
        english = en;
        for (bool held : {true, false}) {
            hud.vertices.clear();
            gpu::replayHint(hud, held);
            check(!hud.vertices.empty(), "Missing frame controls");
            for (const auto &v : hud.vertices)
                check(v.position.x >= 36 && v.position.x <= 354 && v.position.y >= 57 && v.position.y <= 87,
                      "Frame controls outside the replay card");
        }
        for (int width : {800, 1280, 2560})
            for (int pad = 0; pad < 3; ++pad) {
                hud.layout(p.renderFlight(), width, 720, 1, 0, false, false, false, 0., false, pad > 0,
                           pad == 2, false, -1, 0.f, p.viewId(), nullptr, &p.race);
                check(!hud.vertices.empty(), "Missing replay HUD");
                for (const auto &v : hud.vertices)
                    check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= hud.extent.x &&
                              v.position.y <= hud.extent.y, "Replay outside the viewport");
            }
    }
}

void manual() {
    const int course = trialAt(0, 0);
    const auto &track = cityTrials.at(course);
    Pilot p(true, 0, false, false);
    check(SDL_Init(SDL_INIT_GAMEPAD), "SDL gamepad input");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "IKAROS replay test";
    desc.naxes = 6;
    desc.nbuttons = 16;
    const auto id = SDL_AttachVirtualJoystick(&desc);
    check(id && p.radio.open(id), "Virtual controller");
    auto press = [&](SDL_GamepadButton b) {
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = b;
        p.event(e);
    };
    auto miss = [&] {
        p.startTrial(course, 0, true);
        p.f.a.p = track.mark(0) + (track.markRadius(0) + .4) * up - .45 * track.markNormal(0);
        p.f.a.v = 8. * track.markNormal(0);
    };
    miss();
    p.advanceTrial({}, 150);
    check(p.f.drillMiss && !p.replay.available() && !fs::exists("runs"), "Scripted trial started a replay");
    miss();
    p.advance(.2);
    check(p.f.drillMiss && p.replay.pending() && p.replay.info.offset > .3 && !p.race.record &&
              p.race.saved && listLogs().size() == 1, "Manual gate miss or trial log");
    const auto terminal = p.f;
    const auto samples = p.race.log.frames.size();
    bounds(p);
    for (int i = 0; i < 10 && !p.replay.playing(); ++i)
        p.advance(.05);
    check(p.replay.playing() && p.replay.duration() < .2 && !p.renderFlight().drillMiss &&
              p.sceneTime() < terminal.streetTime(), "Short attempt did not rewind");
    bounds(p);
    press(SDL_GAMEPAD_BUTTON_DPAD_UP);
    check(p.replay.held() && p.replay.position() == 0. && p.replay.metresLeft() > 0. &&
              p.f.flying == terminal.flying && p.race.log.frames.size() == samples,
          "Gamepad jump must clamp to start and leave the attempt untouched");
    press(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    p.advance(.2);
    p.advance(.2);
    check(p.replay.held() && p.replay.position() == p.replay.duration() && p.renderFlight().a.p == terminal.a.p,
          "Short clip skipped its final frame");
    bounds(p);
    key(p, SDLK_LEFT);
    check(p.replay.held() && p.replay.position() == 0., "Negative time in a short clip");
    press(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    check(!p.replay.held(), "Controller did not release frame hold");
    press(SDL_GAMEPAD_BUTTON_START);
    const auto at = p.sceneTime();
    p.advance(.2);
    check(p.paused && p.sceneTime() == at, "Paused replay kept moving");
    press(SDL_GAMEPAD_BUTTON_START);
    press(SDL_GAMEPAD_BUTTON_NORTH);
    check(!p.replay.playing() && p.renderFlight().drillMiss, "Controller did not skip to the result");
    bounds(p);
    key(p, SDLK_SPACE);
    check(p.replay.playing(), "Keyboard did not start a second viewing");
    for (int i = 0; i < 20; ++i)
        p.advance(.1);
    check(!p.replay.playing() && p.f.flying == terminal.flying && p.f.rush.split == terminal.rush.split &&
              p.f.a.p == terminal.a.p && p.race.log.frames.size() == samples && !p.race.record &&
              !p.race.reward.active() && listLogs().size() == 1, "Playback changed a result or wrote a second log");
    press(SDL_GAMEPAD_BUTTON_NORTH);
    check(p.replay.playing(), "Controller did not restart playback");
    press(SDL_GAMEPAD_BUTTON_WEST);
    check(!p.replay.available() && !p.trialFinished(), "Retry did not discard the clip");

    p.startFree(0, GPS);
    p.selectCamera(2);
    p.f.started = true;
    p.f.grounded = false;
    p.f.a.p = p.f.port() + (foot + .32) * up;
    p.f.a.v = -7. * up;
    p.advance(.15);
    check(p.f.crashed && p.replay.pending() && p.f.impactRpm >= 0. && !p.replay.info.gate,
          "Free-flight impact missing");
    for (int i = 0; i < 14; ++i)
        p.advance(.1);
    check(p.replay.pending() && p.viewId() == 2, "Interrupted the impact animation");
    p.advance(.1);
    check(p.replay.playing() && p.viewId() == 1 && p.cameraPreference() == 2 && !p.external(),
          "Replay changed camera preferences");
    key(p, SDLK_SPACE);
    check(!p.replay.playing() && p.viewId() == 2 && p.renderFlight().crashed, "Free-flight skip");
    key(p, SDLK_R);
    check(!p.replay.available() && !p.f.crashed && p.f.grounded, "Free-flight reset");
    p.radio.close();
    SDL_DetachVirtualJoystick(id);
    check(!SDL_WasInit(SDL_INIT_VIDEO), "This test must stay off screen");
}
} // namespace

int main() try {
    timeline();
    bentPath();
    explanation();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
    const auto source = fs::current_path();
    const auto base = source / ".work/replay-qa" /
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    fs::create_directories(base);
    fs::copy_file(source / "flight.cfg", base / "flight.cfg");
    for (auto dir : {"assets", "fonts"})
        fs::create_directory_symlink(source / dir, base / dir);
    fs::current_path(base);
    {
        Pilot isolated(true, 0, false, false, true, false, true);
        std::string shots;
        gpu::long_flight::inspectReview(isolated, [&](std::string_view name) {
            shots += name;
            if (name == "arche-5")
                check(isolated.race.pace(isolated.f) && isolated.ghostPose(), "Invisible inspection opponent");
            else if (name == "premier" || name == "secteurs") {
                const auto review = trial::debrief(isolated.f.rush, isolated.race.personal, false);
                check(isolated.f.done && !isolated.race.userFlight() && !isolated.race.saved &&
                          review.compared == (name == "secteurs"), "Invalid preview of a completed run");
            } else
                check(isolated.replay.info.offset > 0. && isolated.replay.playing(), "Missing diagnosis");
        });
        check(shots == "arche-5arche-6pausepremiersecteurs" && !fs::exists("runs") && !fs::exists("local"),
              "Offscreen inspection produced files or omitted a shot");
    }
    manual();
    SDL_Quit();
    fs::current_path(source);
    fs::remove_all(base);
    std::cout << "CPU replay, gate feedback, controls and HUD OK\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
