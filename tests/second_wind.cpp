#include "screens.hpp"
using namespace ik;
int main() {
    int errors = 0;
    auto check = [&](bool ok, const char *what) {
        std::cout << (ok ? "PASS " : "FAIL ") << what << "\n";
        errors += !ok;
    };
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("local");
    Pacing p;
    float scale = .85;
    p.automatic = true;
    p.ceiling = scale;
    for (int i = 0; i < 90; i++)
        p.sample(23, true, scale);
    check(scale < .82, "scale reduces on slow frames");
    for (int i = 0; i < 800; i++)
        p.sample(16, true, scale);
    check(scale == p.ceiling, "scale recovers, never exceeds ceiling");
    std::vector<double> times(200, 10.);
    times[2] = 30;
    times[107] = 50;
    check(abs(lowOne(times) - 25) < .001, "1% low = reciprocal of slowest 1% mean");
    Flight f;
    f.env.breeze = false;
    PhysicsClock clk;
    clk.start();
    Training school;
    Sticks u{.5};
    clk.send(f, school, u, false, true);
    std::this_thread::sleep_for(std::chrono::milliseconds(320));
    clk.send(f, school, u, false, false);
    std::deque<Checkpoint> snapshots;
    bool ok = clk.take(f, school, u, snapshots);
    check(ok && snapshots.size() >= 7 && f.flying > .23 && f.a.p.y > 3.1,
          "simulation advances during renderer stall");
    check(abs(snapshots.back().f.t - snapshots.front().f.t - (snapshots.size() - 1) / 30.) < .0001,
          "30 Hz checkpoints at 480 Hz");
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    check(!clk.take(f, school, u, snapshots), "pause freezes physical state");
    clk.stop();
    Flight cold, warm;
    cold.c.ambient = -10;
    warm.c.ambient = 20;
    cold.reset();
    warm.reset();
    for (int i = 0; i < 650; i++) {
        cold.tick({.52});
        warm.tick({.52});
    }
    check(cold.temperature > -10 && cold.resistance() > warm.resistance() && cold.volts < warm.volts,
          "battery thermal sag");
    check(preset({}, 3).totalMass() > preset({}, 2).totalMass(), "pack changes flying mass");
    for (int i = 0; i < 4; i++) {
        Flight drone;
        drone.c = preset({}, i);
        drone.reset();
        for (int k = 0; k < 480 * 50 && !drone.crashed && !drone.done; k++)
            drone.tick(drone.tutor());
        std::cout << profiles[i] << " • " << drone.score() << " • " << drone.landing << " m/s\n";
        check(drone.done && drone.passed == 3 && drone.landing < 1.65, "profile completes guided flight");
    }
    Flight hard;
    hard.a.v = {2, -3, 1};
    hard.hit("test");
    check(hard.health[0] != hard.health[1] && hard.health[0] < 1, "asymmetric blade damage");
    f.a.p = finish + up * 1.;
    f.a.v.y = -2.5;
    f.rpm = {18000, 4000, 4000, 14000};
    auto alert = Radio::mix(f, true, .01);
    auto normal = Radio::mix(f, true, .22);
    check(alert.warning && alert.low > normal.low && alert.high > normal.high && normal.low > normal.high,
          "haptics include descent and left-right imbalance");
    check(Radio::mix(f, false, 0).low == 0 && Radio::mix(f, false, 0, true).low == 53000, "mute and impact");
    f.mah = f.c.capacity;
    check(Radio::mix(f, false, 1).color.x > Radio::mix(f, false, 1).color.y, "battery LED");
    check(Coach::model(R"({"data":[{"id":"other"},{"id":"Qwen4-35B-A3B-exl3-4.0bpw-hq"}]})")
              .starts_with("Qwen4"),
          "Qwen4 selection");
    check(Coach::model(R"({"data":[{"id":"Qwen3.8"},{"id":"Qwen4-DFlash2"}]})").empty(),
          "no other or draft model");
    check(decodeAdvice(
              R"({"choices":[{"message":{"content":"{\"conseil\":\"Vise le centre.\",\"exercice\":6}"}}]})")
                  .next == 5,
          "advice schema");
    check(decodeAdvice(R"({"choices":[{"message":{"content":"{\"conseil\":\"Test\",\"exercice\":42}"}}]})")
                  .next < 0,
          "reject arbitrary lessons");
    Session g;
    g.reset(false, true);
    for (int i = 0; i < 2300 && g.page == Page::Fly; i++)
        g.tick(1. / 60, false);
    check(g.f.done && g.bestScore == -1 && g.saved, "assisted flight excluded from personal record");
    auto files = listLogs();
    Log stored;
    check(!files.empty() && readLog(files.front(), stored) && stored.frames.size() == g.log.frames.size(),
          "saved flight round trip");
    Review report;
    report.examine(stored, files.front());
    check(report.offset[2] >= 0 && report.time[1] > report.time[0] && report.next == 7,
          "timeline matches crossings");
    g.key(SDLK_J);
    g.key(SDLK_P);
    g.key(SDLK_DOWN);
    check(g.rate == .25 && g.page == Page::Replay, "slow motion");
    g.key(SDLK_SPACE);
    double before = g.playback().play;
    g.tick(.5, false);
    check(g.playback().play == before, "playback pause");
    g.escape();
    g.escape();
    g.home();
    g.reset(false, false, 5);
    g.u = {.65};
    for (int i = 0; i < 430; i++)
        g.tick(1. / 60, false);
    g.f.a.p = gate[0] + right * hoop;
    g.tick(.009, false);
    double crashTime = g.f.flying, draw = g.f.mah;
    check(g.f.crashed && g.recoverable() && g.delay > g.timer, "training collision");
    g.tick(2.7, false);
    check(g.page == Page::Pause && !g.f.crashed && g.log.assisted && abs(crashTime - g.f.flying - 5) < .05 &&
              g.f.mah < draw && g.f.rpm[0] > 0,
          "rewind restores battery, rotors and 5 s");
    g.select();
    g.tick(.1, false);
    check(g.log.frames.back().t > g.log.frames.front().t && !g.f.crashed, "pilot may resume");
    g.key(SDLK_ESCAPE);
    g.key(SDLK_J);
    g.review.weak = 2;
    g.review.offset[2] = 2.8;
    g.review.next = 5;
    g.key(SDLK_N);
    check(g.f.started && g.school.focus == 2 && g.f.passed == 2 && g.log.assisted &&
              g.school.tolerance == 1.7,
          "generated drill near third ring");
    g.f.a.p = gate[2] + V(0., 0., .002);
    g.f.a.v = {0, 0, -4};
    g.tick(.01, false);
    check(g.school.finished && g.f.done && g.bestScore < 0, "drill checks centering without personal record");
    g.key(SDLK_R);
    check(g.school.focus == 2 && g.f.passed == 2, "restart keeps generated challenge");
    g.f.a.p = gate[2] + V(2.4, 0., .002);
    g.f.a.v = {0, 0, -4};
    g.tick(.01, false);
    check(g.f.drillMiss && !g.school.finished, "off-centre passage is not credited");
    g.home();
    g.box();
    g.review.next = 0;
    g.review.descent = 3.12;
    g.key(SDLK_N);
    check(g.school.soft && g.f.started && g.school.index == 1, "generate landing challenge");
    g.f.a.p = start + up * (foot + .0001);
    g.f.a.v = {0, -1.3, 0};
    g.tick(.01, false);
    check(g.f.drillMiss && !g.school.finished, "practice touchdown tolerance");
    g.key(SDLK_R);
    g.f.a.p = start + up * (foot + .0001);
    g.f.a.v = {0, -.8, 0};
    g.tick(.01, false);
    check(g.school.finished, "precision touchdown");
    g.home();
    g.key(SDLK_TAB);
    g.key(SDLK_RIGHT);
    g.dial = 10;
    g.key(SDLK_LEFT);
    auto gain = g.tuning.kp.x;
    g.escape();
    Session restored;
    restored.restoreWorkshop();
    check(restored.rig == 1 && abs(restored.tuning.kp.x - gain) < 1e-8, "workshop persists");
    std::ofstream corrupt("runs/truncated.csv");
    corrupt << "t_s,x_m,y_m,z_m,\n0,nan,0,0,\n";
    corrupt.close();
    Record invalid;
    invalid.base = "runs/truncated";
    check(!readLog(invalid, stored), "skip malformed CSV");
    return errors ? 1 : 0;
}
