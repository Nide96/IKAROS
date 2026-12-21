// CPU only. Compare the same four TII motor commands with the production laws.
#include "sim.hpp"
using namespace ik;
namespace drive = ik::acro_drive;
using drive::Quad;

static bool readQuad(Quad &u) {
    for (double &x : u)
        if (!(std::cin >> x) || x < 0. || !std::isfinite(x))
            return false;
    return true;
}

// The dataset identifies four output channels but gives no calibrated RPM
// or hub ordering. Use the same centre velocity for all four independent
// channels. Specific forces only, no gravity, ground effect or damage.
static int replay(bool lift, bool phase5) {
    double state = 0.;
    const Params c;
    Quad speed[2]{}, goals;
    double h, z;
    while (std::cin >> std::ws && !std::cin.eof()) {
        if (!(std::cin >> h >> z) || !readQuad(goals) || h < 0. || !std::isfinite(h + z))
            return 2;
        const V v(h, z, 0.);
        const double target = drive::wakeTarget(z, h);
        const double wake = 1. - .105 * target;
        if (phase5)
            state = drive::wakeStep(state, target, .002);
        const double oldDrag = acro_air::baseline(v, c.drag).y;
        const double newDrag = drive::drag(z, c.drag.y);
        // Order: phase 2, motor only, forces only, phase 3.
        Quad load{oldDrag, oldDrag, newDrag, newDrag};
        double updated = newDrag, filtered = newDrag;
        for (int j = 0; j < 2; ++j) {
            drive::advance(speed[j], goals, .002, c.motorTau, j == 1);
            for (int i = 0; i < 4; ++i) {
                const double still = drive::quarter * drive::commandScale * sq(speed[j][i]);
                load[j] += wake * still;
                load[2 + j] += wake * drive::thrust(still, v, false);
                if (lift && j == 1) {
                    const double rotor = drive::thrust(still, v, true);
                    updated += wake * rotor;
                    filtered += (1. - drive::wakeLoss * state) * rotor;
                }
            }
        }
        if (phase5)
            std::cout << updated / acro_air::referenceMass << ' ' << filtered / acro_air::referenceMass;
        else if (lift)
            std::cout << load[3] / acro_air::referenceMass << ' ' << updated / acro_air::referenceMass;
        else
            for (double f : load)
                std::cout << f / acro_air::referenceMass << ' ';
        std::cout << '\n';
    }
    return std::cin.bad() || !std::cout;
}

// Local NumPy pipe. Each record is four native float64 commands or speeds.
static int lag() {
    double ms;
    Quad r{}, goals;
    if (!std::cin.read(reinterpret_cast<char *>(&ms), sizeof(ms)) || !(ms >= 1. && ms <= 100.))
        return 2;
    constexpr auto bytes = 4 * sizeof(double);
    while (std::cin.read(reinterpret_cast<char *>(goals.data()), bytes)) {
        for (double v : goals)
            if (!std::isfinite(v) || v < 0.)
                return 2;
        drive::advance(r, goals, .002, Params{}.motorTau, true, ms * .001);
        std::cout.write(reinterpret_cast<const char *>(r.data()), bytes);
    }
    return std::cin.bad() || std::cin.gcount() != 0 || !std::cout;
}

static int probes() {
    const Params c;
    V v, w;
    Quad rpm, goal;
    while (std::cin >> std::ws && !std::cin.eof()) {
        if (!(std::cin >> v.x >> v.y >> v.z >> w.x >> w.y >> w.z) || !readQuad(rpm) || !readQuad(goal))
            return 2;
        auto next = rpm;
        drive::advance(next, goal, step, c.motorTau, true);
        double force = 0;
        for (int i = 0; i < 4; ++i) {
            const V local = v + glm::cross(w, acro_air::hub(i, c.arm));
            const double still = c.maxN * sq(rpm[i] / c.maxRPM);
            force += still + drive::induced(still, local);
            std::cout << next[i] << ' ' << drive::remaining(still, local.y) << ' ';
        }
        std::cout << force << '\n';
    }
    return std::cin.bad() || !std::cout;
}

static int collective() {
    Quad v[2], goal;
    for (auto &q : v)
        q.fill(10000.);
    goal.fill(20000.);
    for (int i = 0; i <= 96; ++i) {
        std::cout << i * step * 1000. << ' ' << v[0][0] << ' ' << v[1][0] << '\n';
        for (int j = 0; j < 2; ++j)
            drive::advance(v[j], goal, step, Params{}.motorTau, j == 1);
    }
    return !std::cout;
}

// Independent first steps with the same horizontal world velocity and
// hover RPM. Change only pitch and the drive switch between each pair.
static int sweep() {
    Flight initial;
    initial.freeFly = initial.unlimited = initial.started = true;
    initial.env.breeze = initial.grounded = false;
    initial.a.p = {0, 100, -110};
    initial.select(ACRO);
    const auto &c = initial.c;
    initial.a.rpm = c.maxRPM * sqrt(c.totalMass() * gravity / (4. * c.maxN));
    initial.rpm.fill(initial.a.rpm);
    for (int deg = 0; deg <= 90; ++deg) {
        std::cout << deg;
        for (bool enabled : {false, true}) {
            Flight f = initial;
            f.c.acroDrive = enabled;
            f.c.acroLift = false;
            f.a.v = 12. * ahead;
            f.a.q = glm::angleAxis(glm::radians(-double(deg)), right);
            f.dynamics({}, step);
            std::cout << ' ' << f.force;
        }
        std::cout << '\n';
    }
    return !std::cout;
}

int main(int argc, char **argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::setprecision(16);
    const std::string flag = argc == 2 ? argv[1] : "";
    if (flag == "--replay" || flag == "--replay-lift")
        return replay(flag == "--replay-lift", false);
    if (flag == "--replay-phase5")
        return replay(true, true);
    if (flag == "--wake") {
        std::cout << drive::wakeTime * 1000. << ' ' << drive::wakeLoss << '\n';
        return !std::cout;
    }
    if (flag == "--lift") {
        std::cout << drive::liftSlope << ' ' << drive::liftLimit << '\n';
        return !std::cout;
    }
    if (flag == "--lag")
        return lag();
    if (flag == "--probes")
        return probes();
    if (flag == "--step")
        return collective();
    if (flag == "--sweep")
        return sweep();
    if (flag == "--coefficients") {
        std::cout << drive::timeConstant * 1000 << ' ' << drive::commandScale << ' ' << drive::axial << ' '
                  << drive::frame << ' ' << drive::advanceLoss << ' ' << drive::translation << '\n';
        return !std::cout;
    }
    std::cerr << "ikaros_drive_lab --coefficients | --lift | --lag | --replay | --replay-lift | --replay-phase5 | --wake | --probes | --step | --sweep\n";
    return 2;
}
