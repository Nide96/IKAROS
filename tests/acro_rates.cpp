#include "sim.hpp"
using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static Flight fly(int rig = 0) {
    Flight f;
    f.c = preset(Params{}, rig);
    f.freeFly = f.unlimited = f.started = true;
    f.grounded = false;
    f.env.breeze = false;
    f.a.p = {0, 100, -110};
    f.a.v = {4, 0, -13};
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    f.select(ACRO);
    return f;
}

static void checkProfiles() {
    auto f = fly();
    auto &c = f.c;
    AcroProfile user;
    user.rate[1] = 500;
    user.expo[0] = 22;
    user.inverted[0] = true;
    user.tilt = 23;
    check(c.acroPid && !c.acroTii && f.pilotProfile(user) == user, "Keep saved controls");
    std::istringstream bad("acro_pid = 0\nacro_tii = 1.5\n"), wrong("acro_pid = 3\n"), on("acro_tii = 2\n"),
        old("acro_pid = 0\nacro_aero = 0\n");
    check(!c.load(bad) && !c.load(wrong) && c.acroPid && !c.acroTii, "Flag validation and rollback");
    check(c.load(on), "Activate TII");
    const auto p = f.pilotProfile(user);
    check(p.rate == std::array<int, 3>{708, 500, 434} && p.expo == std::array<int, 3>{22, 51, 51} &&
              p.inverted[0] && p.tilt == 23 && !user.rate[0] && user.expo[1] == -1,
          "Per-axis defaults");
    check(p.command({0, 0, 1, 0}, 1.).z > 0 && AcroProfile::curve(1, .72) == 1. &&
              abs(AcroProfile::curve(.5, .72) - .23) < 1e-12,
          "Axis sign, expo and endpoint");
    f.unlimited = false;
    check(f.pilotProfile(user) == user, "Training uses its own rates");
    f.unlimited = true;
    f.rush.active = true;
    check(f.pilotProfile(user) == user, "Rivoli excluded");
    f.rush.active = false;
    f.w = {.5, -.4, .9};
    f.select(GPS);
    f.select(ACRO);
    check(f.filtered == f.w, "Reset gyro filter when entering Acro");
    check(c.load(old) && !c.acroPid && f.pilotProfile(user) == user, "Legacy profile");
}

static void referenceRoll(int sign, bool drive) {
    auto f = fly();
    f.c.acroDrive = drive;
    f.acro.rate[0] = 720;
    Flight old = f;
    old.c.acroPid = false;
    double peak = 0, yaw = 0, heading = 0, pitch = 0, prevYaw = 0;
    for (int i = 0; i < 960; ++i) {
        Sticks u{};
        if (i >= 480 && i < 720)
            u.roll = sign;
        f.tick(u);
        old.tick(u);
        peak = max(peak, -sign * glm::degrees(f.w.z));
        prevYaw = max(prevYaw, abs(glm::degrees(old.w.y)));
        yaw = max(yaw, abs(glm::degrees(f.w.y)));
        pitch = max(pitch, abs(glm::degrees(f.w.x)));
        const V v = f.a.q * ahead;
        heading = max(heading, abs(glm::degrees(atan2(v.x, -v.z))));
        if (i >= 752)
            check(abs(glm::degrees(f.w.z)) < 36., "Roll did not settle");
    }
    check(peak > 700 && peak < 750 && !f.crashed, "Roll authority");
    check(glm::dot(f.a.q * up, up) > cos(glm::radians(3.)), "Roll must finish within three degrees of level");
    check(prevYaw > 18 && prevYaw < 23 && yaw < 6 && pitch < 9 && heading < .2, "Uncommanded rotation");
}

static void reversal(int rig, int axis) {
    auto f = fly(rig);
    f.acro.rate[axis] = axis == 2 ? 300 : 620;
    for (int i = 0; i < 600; ++i) {
        Sticks u{};
        const int sign = i < 160 ? 1 : i < 320 ? -1 : 0;
        if (!axis)
            u.roll = sign;
        else if (axis == 1)
            u.pitch = sign;
        else
            u.yaw = sign;
        f.tick(u);
        const double r = glm::degrees(-V(f.w.z, f.w.x, f.w.y)[axis]);
        check(!f.crashed && std::isfinite(r) && abs(r) < 1.15 * f.acro.rate[axis], "Bounded rate");
        if (i == 159 || i == 319)
            check(r * sign > .94 * f.acro.rate[axis], "Stick reversal");
        for (double rpm : f.rpm)
            check(rpm >= 0. && rpm <= f.c.maxRPM * f.volts / 22.2 + 1.e-6, "Motor limit");
        if (i > 520)
            check(abs(r) < .06 * f.acro.rate[axis], "Release after reversal");
    }
}

// Include the half second after release. At high speed and low throttle
// the largest pitch error can occur after the roll has already stopped.
static V fastRoll(int rig, double sign, bool correction) {
    auto f = fly(rig);
    f.c.acroRoll = correction;
    f.a.v = {4., 0., -25.};
    f.acro.rate[0] = 720;
    V peak(0.);
    for (int i = 0; i < 960; ++i) {
        f.tick({i >= 480 ? -.25 : 0., 0., i >= 480 && i < 720 ? sign : 0., 0.});
        peak = glm::max(peak, glm::abs(glm::degrees(f.w)));
    }
    check(!f.crashed && peak.z > 700. && peak.z < 750. && (f.a.q * up).y > .999, "High-speed roll authority");
    return peak;
}

static void rollCoupling() {
    check(abs(acro_drive::brakingWeight(1., 0., V(0.), .030) - exp(-1.)) < 1e-12 &&
              acro_drive::brakingWeight(1., 0., V(0., 1., 0.), step) == 0.,
          "Pitch damping outlasts roll, yields to yaw");
    for (double sign : {-1., 1.}) {
        check(acro_drive::rollWeight(V(0.), V(0., 0., sign * 7.)) == 1. &&
                  acro_drive::rollWeight(V(0., 0., sign * 7.), V(0.)) == 1.,
              "Roll correction must cover application and release");
        check(acro_drive::rollWeight(V(0., sign, 7.), V(0.)) == 0. &&
                  acro_drive::rollWeight(V(0.), V(0., 0., sign * 1.5)) == 0.,
              "Pilot yaw and gentle bank");
        for (int rig = 0; rig < 4; ++rig) {
            const V before = fastRoll(rig, sign, false);
            const V after = fastRoll(rig, sign, true);
            check(after.y < .8 * before.y && after.x < before.x, "Yaw or pitch during fast roll and release");
            Flight a = fly(rig), b = a;
            b.c.acroRoll = false;
            for (int i = 0; i < 140; ++i) {
                Sticks coordinated{0., sign * .55, -sign, 0.};
                a.tick(coordinated);
                b.tick(coordinated);
                check(a.w == b.w && a.rpm == b.rpm && a.a.q == b.a.q && !a.crashed,
                      "Commanded yaw changed in combined turn");
            }
        }
    }
}

int main() {
    rollCoupling();
    checkProfiles();
    for (int sign : {-1, 1})
        for (bool drive : {false, true})
            referenceRoll(sign, drive);
    for (int rig = 0; rig < 4; ++rig)
        for (int axis = 0; axis < 3; ++axis)
            reversal(rig, axis);
    std::cout << "Acro rates: profiles, roll coupling and three-axis reversals OK\n";
}
