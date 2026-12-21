// CPU only. No renderer, controller, clock or user profile.
#include "sim.hpp"

using namespace ik;

// Body velocity (m/s), body rates (rad/s), four speeds relative to hover.
// The calibrated model uses the same implementation as Flight::dynamics.
static int loads() {
    const Params c;
    V v, w;
    std::array<double, 4> ratio;
    while (std::cin >> std::ws && !std::cin.eof()) {
        if (!(std::cin >> v.x >> v.y >> v.z >> w.x >> w.y >> w.z))
            return 2;
        for (auto &r : ratio)
            if (!(std::cin >> r) || r < 0. || !std::isfinite(r))
                return 2;
        const auto old = acro_air::baseline(v, c.drag);
        const auto now = acro_air::planar(v, w, c.arm, c.drag, ratio, 1.);
        std::cout << old.x << ' ' << old.z << ' ' << now.force.x << ' ' << now.force.z << ' ' << now.moment.y
                  << '\n';
    }
    return std::cin.bad() || !std::cout;
}

// Repeatable free-flight input sequence, using the full integrator including the mixer and motor lag.
static int trace(int phase) {
    Flight f;
    f.c.acroAero = phase > 0;
    f.c.acroPid = phase >= 2;
    f.c.acroDrive = phase >= 3;
    f.c.acroLift = phase >= 4;
    f.c.acroWash = f.c.acroRoll = phase >= 5;
    f.grounded = false;
    f.started = f.freeFly = f.unlimited = true;
    f.env.breeze = false;
    f.a.p = {0, 80, -110};
    f.a.v = {4, 0, -13};
    f.a.rpm = f.c.maxRPM * std::sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    f.select(ACRO);
    f.acro.rate[0] = 720;
    std::cout << "t_s,gas,yaw,roll,pitch,x_m,y_m,z_m,vx_m_s,vy_m_s,vz_m_s,qw,qx,qy,qz,"
                 "wx_rad_s,wy_rad_s,wz_rad_s,rpm_fl,rpm_fr,rpm_rr,rpm_rl,volts\n";
    for (int i = 0; i < 4 * 480; ++i) {
        Sticks u{};
        if (i >= 480 && i < 720)
            u.roll = 1.;
        if (i >= 960 && i < 1080)
            u.gas = .45;
        if (i >= 1200 && i < 1440)
            u.yaw = .25;
        f.tick(u);
        if (f.crashed || f.grounded)
            return 1;
        const auto &a = f.a;
        std::cout << (i + 1) * step << ',' << u.gas << ',' << u.yaw << ',' << u.roll << ',' << u.pitch;
        for (double value : {a.p.x, a.p.y, a.p.z, a.v.x, a.v.y, a.v.z, a.q.w, a.q.x, a.q.y, a.q.z, f.w.x,
                             f.w.y, f.w.z, f.rpm[0], f.rpm[1], f.rpm[2], f.rpm[3], f.volts})
            std::cout << ',' << value;
        std::cout << '\n';
    }
    return !std::cout;
}

int main(int argc, char **argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::setprecision(16);
    if (argc == 2) {
        const std::string option = argv[1];
        if (option == "--loads")
            return loads();
        if (option == "--trace-019")
            return trace(0);
        if (option == "--trace-phase1")
            return trace(1);
        if (option == "--trace-phase2")
            return trace(2);
        if (option == "--trace-phase3")
            return trace(3);
        if (option == "--trace-phase4")
            return trace(4);
        if (option == "--trace")
            return trace(5);
    }
    std::cerr << "ikaros_fpv_lab --trace | --trace-phase4 | --trace-phase3 | --trace-phase2 | --trace-phase1 | --trace-019 | --loads\n";
    return 2;
}
