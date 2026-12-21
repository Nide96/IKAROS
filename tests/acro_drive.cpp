#include "sim.hpp"
using namespace ik;
namespace drive = ik::acro_drive;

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
    f.select(ACRO);
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    return f;
}

static void scope() {
    Params c;
    std::istringstream bad("mass = .85\nacro_drive = 0.5\n"), off("acro_drive = 0\n"), on("acro_drive = 1\n");
    check(!c.load(bad) && c.acroDrive && c.mass == .665, "Reject invalid drive settings atomically");
    check(c.load(off) && !c.acroDrive && c.load(on) && c.acroDrive, "Phase 3 switch");
    std::istringstream invalidLift("mass = .85\nacro_lift = .25\n"), phase3("acro_lift = 0\n"),
        phase4("acro_lift = 1\n");
    check(!c.load(invalidLift) && c.acroLift && c.mass == .665, "Lift switch atomicity");
    check(c.load(phase3) && !c.acroLift && c.load(phase4) && c.acroLift, "Phase 4 switch");
    for (int test = 0; test < 5; ++test) {
        auto a = fly();
        if (test == 0)
            a.c.acroPid = false;
        if (test == 1)
            a.c.acroAero = false;
        if (test == 2)
            a.rush.active = true;
        if (test == 3)
            a.unlimited = false;
        if (test == 4)
            a.freeFly = false;
        a.a.v = {2, 3, -8};
        auto b = a;
        b.c.acroDrive = false;
        a.dynamics({.42}, step);
        b.dynamics({.42}, step);
        check(a.rpm == b.rpm && a.thrust == b.thrust && a.a.v == b.a.v, "Phase 3 outside its scope");
    }
    // At a fixed RPM, activating the phase 4 setting must affect only
    // the in-plane force law and only when the phase 3 drive is enabled.
    for (bool enabled : {false, true}) {
        auto current = fly();
        current.c.acroDrive = enabled;
        current.a.v = 18. * ahead;
        auto previous = current;
        previous.c.acroLift = false;
        current.dynamics({}, step);
        previous.dynamics({}, step);
        check(current.rpm == previous.rpm, "Changing lift changed motor response");
        check(enabled ? current.force < previous.force : current.thrust == previous.thrust,
              "Incorrect dependency on the drive setting");
    }
}

static void motors() {
    for (int i = 0; i < 4096; ++i) {
        drive::Quad startRPM{}, goal{};
        for (int j = 0; j < 4; ++j) {
            startRPM[j] = unit(8 * i + j) * 26000.;
            goal[j] = unit(8 * i + 4 + j) * 26000.;
        }
        auto next = startRPM;
        drive::advance(next, goal, step, .012 + .078 * unit(i), true);
        for (int j = 0; j < 4; ++j)
            check(next[j] >= min(goal[j], startRPM[j]) && next[j] <= max(goal[j], startRPM[j]),
                  "No overshoot with mixed commands");
    }
    for (int rig = 0; rig < 4; ++rig) {
        const auto f = fly(rig);
        const double tau = f.c.motorTau * (.040 / .031);
        for (double goal : {0., 24000.}) {
            auto r = f.rpm;
            drive::Quad targets;
            targets.fill(goal);
            for (int i = 1; i <= 480; ++i) {
                drive::advance(r, targets, step, f.c.motorTau, true);
                const double expected = goal + (f.a.rpm - goal) * exp(-i * step / tau);
                check(abs(r[0] - expected) < 1e-8, "First-order motor lag");
            }
        }
        auto u = f.rpm, v = u;
        drive::Quad turn{12000., 4500., 3000., 17000.};
        drive::advance(u, turn, step, f.c.motorTau, true);
        drive::advance(v, turn, step, f.c.motorTau, false);
        check(u == v, "Keep differential rate response");
        auto a = f, b = f;
        b.c.acroDrive = false;
        a.tick({.5});
        b.tick({.5});
        check(a.rpm[0] > f.a.rpm && a.rpm[0] < b.rpm[0] && a.force < b.force, "Active motor response");
    }
}

static void descent() {
    Params c;
    std::istringstream invalid("acro_roll = 0\nacro_wash = .3\n"), bad("acro_roll = 2\n"),
        old("acro_wash = 0\nacro_roll = 0\n"), mixed("acro_wash = 1\nacro_roll = 0\n");
    check(!c.load(invalid) && !c.load(bad) && c.acroWash && c.acroRoll, "Phase 5 atomic settings");
    check(c.load(old) && !c.acroWash && !c.acroRoll && c.load(mixed) && c.acroWash && !c.acroRoll,
          "Independent phase 5 switches");
    check(drive::wakeTarget(-5., 0.) == 1. && drive::wakeTarget(5., 0.) == 0. &&
              drive::wakeTarget(-7., 6.) == 0. && drive::wakeTarget(0., 0.) == 0.,
          "Flow signs and lateral clearance");
    for (double dt : {step, .002, .001}) {
        double level = 0.;
        for (int i = 0; i < 120; ++i) {
            double next = drive::wakeStep(level, 1., dt);
            check(next >= level && next <= 1., "Progressive wake onset");
            level = next;
        }
        check(abs(level - (1. - exp(-120. * dt / .040))) < 1e-12, "Time based wake");
        for (int i = 0; i < 300; ++i) {
            double next = drive::wakeStep(level, 0., dt);
            check(next >= 0. && next < level, "Progressive wake release");
            level = next;
        }
        check(level < .001, "Stale wake");
    }
    for (int condition = 0; condition < 7; ++condition) {
        auto f = fly();
        f.a.v = -5. * up;
        if (condition == 0)
            f.c.acroLift = false;
        if (condition == 1)
            f.c.acroDrive = false;
        if (condition == 2)
            f.c.acroPid = false;
        if (condition == 3)
            f.unlimited = false;
        if (condition == 4)
            f.rush.active = true;
        if (condition == 5)
            f.select(SPORT);
        auto reference = f;
        reference.c.acroWash = reference.c.acroRoll = false;
        f.dynamics({}, step);
        reference.dynamics({}, step);
        if (condition < 6)
            check(f.thrust == reference.thrust && f.propwash == reference.propwash && !f.wakeMemory,
                  "Wake outside free Acro");
        else {
            check(reference.propwash == 1. && f.propwash > 0. && f.propwash < .06,
                  "Wake starts from a clean rotor");
            f.select(ANGLE);
            f.select(ACRO);
            check(!f.wakeMemory, "Stale wake after changing modes");
        }
    }
}

static void loads() {
    for (double s : {0., .0001, .2, drive::quarter * gravity, 2., 10.6, 20.}) {
        double last = s;
        for (int i = 0; i <= 800; ++i) {
            double speed = i * .05;
            double t = drive::thrust(s, speed * ahead);
            check(t >= last && t <= s * 1.20 + 1.e-12, "Smooth limited lift at every RPM");
            if (speed > 20.)
                check(t == last, "Do not extrapolate beyond 20 m/s");
            last = t;
        }
        check(drive::thrust(s, 3. * up) == drive::thrust(s, 3. * up, false), "Axial law unchanged");
    }
    double hover = drive::quarter * gravity;
    check(drive::thrust(hover, 18. * ahead, false) == 1.30 * hover &&
              drive::thrust(hover, 18. * ahead) < 1.20 * hover,
          "Pull away from the hard ceiling");
    for (int i = 0; i < 8192; ++i) {
        V v = (V(unit(5 * i + 1), unit(5 * i + 2), unit(5 * i + 3)) - .5) * 160.;
        const double s = 20. * unit(5 * i + 4);
        const double t = drive::thrust(s, v);
        check(t >= 0. && t <= 1.30 * s && drive::thrust(0., v) == 0., "Bounds at speed or stopped rotor");
        check(drive::drag(v.y, .085) * v.y <= 0., "Dissipative frame");
        check(drive::thrust(s, V(0)) == s, "Static thrust");
        check(drive::thrust(s, v + up) <= t + 1.e-12, "Increasing inflow");
    }
    check(drive::thrust(3., 10. * ahead) > 3. && drive::thrust(3., 10. * up) < 3., "Disc and axial flow");
    check(drive::thrust(3., 10. * ahead) == drive::thrust(3., 10. * right), "Disc symmetry");
    check(drive::thrust(3., -4. * up) > 3. && drive::remaining(3., -4.) == 3., "Signed inflow");
    check(drive::thrust(3., 80. * up) == 0., "No reverse thrust");
}

static void attitude() {
    const auto f = fly();
    const double weight = f.c.totalMass() * gravity;
    auto drift = f;
    drift.env.breeze = true;
    drift.a.q = glm::angleAxis(.6, ahead);
    drift.a.v = drift.env.wind(drift.a.p, drift.t);
    drift.dynamics({}, step);
    check(glm::length(drift.wind) > .1 && abs(drift.force - weight) < 1.e-10, "Airspeed relative to wind");
    for (int deg : {0, 30, 60, 90, 135, 180}) {
        auto a = f;
        a.a.q = glm::angleAxis(glm::radians(-double(deg)), right);
        const V axis = a.a.q * up;
        a.dynamics({}, step);
        check(abs(a.force - weight) < 1.e-10, "No extra cosine in still air");
        check(glm::length(a.a.v / step - (axis - up) * gravity) < 1.e-9, "Single thrust projection");
        for (double speed : {6., 12., 25.}) {
            auto b = f;
            b.a.q = a.a.q;
            b.a.v = speed * ahead;
            const double z = glm::dot(axis, b.a.v);
            const double h = glm::length(b.a.v - axis * z);
            b.dynamics({}, step);
            const double expected = 4. * drive::thrust(weight * .25, V(h, z, 0));
            check(abs(b.force - expected) < 1.e-9, "Relative airflow follows bank and pitch");
        }
    }
    auto spin = f;
    spin.acro.rate[1] = 720;
    spin.w = spin.filtered = right * 10.;
    spin.dynamics({0., 0., 0., -10. / glm::radians(720.)}, step);
    check(spin.thrust[0] < spin.thrust[2], "Local inflow across opposite hubs");
}

int main() {
    scope();
    descent();
    motors();
    loads();
    attitude();
    std::cout << "Acro drive: scope, RPM response, thrust bounds, projection and local airflow OK\n";
}
