// CPU only. Compare rate loops through the production Flight::tick path.
#include "sim.hpp"
using namespace ik;

static Flight flying(int rig, bool pid) {
    Flight f;
    f.c = preset(Params{}, rig);
    f.c.acroPid = pid;
    f.grounded = false;
    f.resting = Site::None;
    f.started = f.freeFly = f.unlimited = true;
    f.env.breeze = false;
    f.a.p = {0, 100, -110};
    f.select(ACRO);
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    return f;
}

// Positive right roll, nose down and right yaw, in pilot axis order.
static V rates(const Flight &f) {
    return glm::degrees(-V(f.w.z, f.w.x, f.w.y));
}

static void advance(Flight &f, Sticks u) {
    f.tick(u);
    if (f.crashed || f.grounded || f.done || !std::isfinite(glm::length(f.w)) ||
        !std::isfinite(glm::length(f.a.v)))
        throw std::runtime_error("Invalid flight window");
}

// Match the approximate 25% hover stick of the piloted logs to the simulated
// quad. Endpoints remain zero and full throttle. Same mapping for both loops.
static double throttle(const Flight &f, double gas) {
    const double hover = sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN)) * 22.2 / f.volts;
    const double t = (gas + 1.) * .5;
    const double raw = t < .25 ? hover * t / .25 : hover + (1. - hover) * (t - .25) / .75;
    return 2. * raw - 1.;
}

static int replay(int phase) {
    const bool drive = phase >= 3, lift = phase >= 4;
    int profile;
    if (!(std::cin >> profile) || profile < 1 || profile > 2)
        return 2;
    Flight initial = flying(0, drive);
    initial.c.acroDrive = lift;
    initial.c.acroLift = phase >= 5;
    initial.c.acroWash = initial.c.acroRoll = false;
    initial.c.acroTii = profile;
    initial.acro = initial.pilotProfile({});
    initial.acro.throttle = 1;
    auto &p = initial.acro;
    for (int v : p.rate)
        std::cout << v << ' ';
    for (int e : p.expo)
        std::cout << e << ' ';
    std::cout << '\n';
    while (std::cin >> std::ws && !std::cin.eof()) {
        auto a = initial;
        auto &q = a.a.q;
        auto &v = a.a.v;
        V gyro;
        if (!(std::cin >> q.x >> q.y >> q.z >> q.w >> v.x >> v.y >> v.z >> gyro.x >> gyro.y >> gyro.z))
            return 2;
        if (abs(glm::length(q) - 1.) > 1e-6)
            return 2;
        a.w = a.filtered = glm::radians(-V(gyro.y, gyro.z, gyro.x));
        Flight b = a;
        b.c.acroPid = true;
        b.c.acroDrive = drive;
        b.c.acroLift = lift;
        b.c.acroWash = b.c.acroRoll = phase >= 5;
        for (int tick = 0; tick < 480; ++tick) {
            double axis[4];
            for (double &u : axis)
                if (!(std::cin >> u) || abs(u) > 1. || !std::isfinite(u))
                    return 2;
            for (int j = 0; j < 3; ++j)
                axis[j] = AcroProfile::curve(axis[j], p.expo[j] * .01);
            Sticks s{throttle(a, axis[3]), axis[2], axis[0], axis[1]};
            if (tick == 0) {
                a.a.rpm = b.a.rpm = a.c.maxRPM * (a.volts / 22.2) * (.5 + .5 * s.gas);
                a.rpm.fill(a.a.rpm);
                b.rpm = a.rpm;
            }
            advance(a, s);
            advance(b, s);
            auto first = rates(a), second = rates(b);
            std::cout << first.x << ' ' << first.y << ' ' << first.z << ' ' << second.x << ' ' << second.y
                      << ' ' << second.z << '\n';
        }
    }
    return std::cin.bad() || !std::cout;
}

static void pulse(int rig, int axis, int rate, int sign, double forward, double gas, int phase) {
    Flight f = flying(rig, phase >= 2);
    f.c.acroAero = phase != 0;
    f.c.acroDrive = phase >= 3;
    f.c.acroLift = phase >= 4;
    f.c.acroWash = f.c.acroRoll = phase >= 5;
    f.a.v = {forward == 0. ? 0. : 4., 0., -forward};
    f.acro.rate[axis] = rate;
    double rise = 0., peak = 0., recoil = 0., settle = 0., yaw = 0., pitch = 0., heading = 0.;
    double roll = 0., previous = 0.;
    for (int i = 0; i < 960; ++i) {
        Sticks u{};
        if (i >= 480)
            u.gas = gas;
        if (i >= 480 && i < 720) {
            if (axis == 0)
                u.roll = sign;
            if (axis == 1)
                u.pitch = sign;
            if (axis == 2)
                u.yaw = sign;
        }
        advance(f, u);
        if (i < 480)
            continue;
        const V r = rates(f);
        const double current = r[axis] * sign;
        if (i < 720) {
            if (!rise && current >= .90 * rate)
                rise = (i - 479) * 1000. * step;
            peak = max(peak, current);
        } else {
            recoil = max(recoil, -current);
            if (abs(current) > .05 * rate)
                settle = (i - 718) * 1000. * step;
        }
        yaw = max(yaw, abs(r.z));
        pitch = max(pitch, abs(r.y));
        if (axis == 0) {
            const auto dir = f.a.q * ahead;
            heading = max(heading, abs(glm::degrees(atan2(dir.x, -dir.z))));
            // Unwrap the actual bank, including motion after releasing the stick.
            const V vertical = glm::conjugate(f.a.q) * up;
            const double angle = -atan2(vertical.x, vertical.y);
            roll += std::remainder(angle - previous, 2. * pi);
            previous = angle;
        }
    }
    std::cout << phase << ',' << rig << ',' << axis << ',' << rate << ',' << sign << ',' << forward << ','
              << gas << ',' << rise << ',' << peak << ',' << recoil << ',' << settle << ',' << yaw << ','
              << pitch << ',' << heading << ',' << glm::degrees(roll) << '\n';
}

static int pulses(int latest) {
    std::cout << "phase,rig,axis,rate,sign,forward,gas,rise_ms,peak_dps,recoil_dps,settle_ms,yaw_dps,pitch_"
                 "dps,heading_deg,roll_deg\n";
    for (int phase = latest == 2 ? 0 : latest - 1; phase <= latest; ++phase)
        for (double speed : {0., 13., -13., 25.})
            for (double gas : {0., .25, -.25})
                for (int rig : {0, 1, 2, 3})
                    for (int axis : {0, 1, 2})
                        for (int rate : {360, 720, 950})
                            for (int sign : {-1, 1})
                                pulse(rig, axis, rate, sign, speed, gas, phase);
    return !std::cout;
}

int main(int argc, char **argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::setprecision(14);
    const std::string flag = argc == 2 ? argv[1] : "";
    if (flag == "--replay" || flag == "--replay-drive" || flag == "--replay-lift")
        return replay(flag == "--replay" ? 2 : flag == "--replay-drive" ? 3 : 4);
    if (flag == "--replay-phase5")
        return replay(5);
    if (flag == "--pulses-phase5")
        return pulses(5);
    if (flag == "--pulses" || flag == "--pulses-drive" || flag == "--pulses-lift")
        return pulses(flag == "--pulses" ? 2 : flag == "--pulses-drive" ? 3 : 4);
    std::cerr << "ikaros_rates_lab --replay | --pulses | --replay-drive | --pulses-drive | --replay-lift | --pulses-lift | --replay-phase5 | --pulses-phase5\n";
    return 2;
}
