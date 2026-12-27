#pragma once
#include "sim.hpp"
#include <iomanip>
namespace ik::freestyle {
// Local course coordinates are right, altitude, distance along the river.
struct Frame {
    V origin, forward, side;
    Q heading;
    explicit Frame(bool paris)
        : origin(paris ? ienaPier + 17.5 * acrossIena : V(74, 0, -85)),
          forward(paris ? glm::normalize(upstream) : ahead), side(glm::cross(forward, up)),
          heading(glm::angleAxis(atan2(-forward.x, -forward.z), up)) {}
    V local(V d) const { return {glm::dot(d, side), d.y, glm::dot(d, forward)}; }
    V world(V d) const { return side * d.x + up * d.y + forward * d.z; }
    Q pose(double yaw, double pitch = 0, double roll = 0) const {
        return heading * glm::angleAxis(glm::radians(-yaw), up) * glm::angleAxis(glm::radians(pitch), right) *
               glm::angleAxis(glm::radians(roll), ahead);
    }
};
inline Flight startFlight() {
    Flight f;
    f.launchParis();
    f.freeFly = f.unlimited = f.started = f.continuousTraffic = true;
    f.liveTraffic = true;
    f.grounded = f.env.breeze = false;
    f.resting = Site::None;
    f.acro.rate = {780, 780, 490};
    f.acro.tilt = 18;
    f.acro.fov = 83;
    const Frame m(true);
    f.a.p = m.origin + m.world({0, 29, -69});
    f.a.v = m.world({0, 0, -12});
    f.a.q = m.pose(180, -18);
    f.rpm.fill(f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN)));
    f.select(ACRO);
    return f;
}
// Invert the collective curve, leaving motor dynamics, desaturation, the
// mixer, propwash, drag and collision handling entirely to Flight::tick.
inline Sticks steer(const Flight &f, Q aim, double lift) {
    auto err = glm::normalize(glm::conjugate(f.a.q) * aim);
    if (err.w < 0.)
        err = -err;
    const V v(err.x, err.y, err.z);
    const double n = glm::length(v);
    V rate = glm::degrees(v * (n < 1.e-7 ? 30. : 30. * atan2(n, err.w) / n));
    const auto &c = f.c;
    double peak = 4. * c.maxN * sq(f.volts / 22.2) / c.totalMass();
    const double ratio = clamp((lift - gravity) / (peak - gravity), 0., 1.);
    const double g =
        lift <= gravity ? sqrt(max(0., lift) / gravity) - 1. : (sqrt(.46 * .46 + 2.16 * ratio) - .46) / 1.08;
    return {g, clamp(-rate.y / f.acro.rate[2], -1., 1.), clamp(-rate.z / f.acro.rate[0], -1., 1.),
            clamp(-rate.x / f.acro.rate[1], -1., 1.)};
}
inline Sticks track(const Flight &f, const Frame &m, V target, double yaw) {
    const V p = m.local(f.a.p - m.origin), v = m.local(f.a.v);
    const V body = glm::conjugate(f.a.q) * f.a.v;
    const double hover = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    V air = acro_air::planar(body, f.w, f.c.arm, f.c.drag, f.rpm, hover).force;
    air.y = acro_drive::drag(body.y, f.c.drag.y);
    V a = V(2.4, 3.8, 2.4) * (V(target.x, clamp(1.4 * (target.y - p.y), -14., 16.), target.z) - v);
    if (horiz(a) > 19.) {
        double factor = 19. / horiz(a);
        a.x *= factor;
        a.z *= factor;
    }
    a.y = clamp(a.y, -8., 31.);
    V net = m.world(a) + gravity * up - f.a.q * air / f.c.totalMass();
    net.y = max({net.y, 2., .57 * horiz(net)});
    auto top = glm::normalize(net), dir = m.pose(yaw) * ahead;
    V lateral = glm::cross(dir, up);
    const V side = glm::normalize(lateral - top * glm::dot(lateral, top));
    Q aim = glm::quat_cast(glm::dmat3(side, top, glm::cross(side, top)));
    double load = clamp(glm::dot(net, f.a.q * up), 1.2, 68.);
    double still = load;
    for (int i = 0; i < 3; i++)
        still = max(0., still + load -
                            4. * acro_drive::thrust(still * f.c.totalMass() * .25, body) / f.c.totalMass());
    // Ease corrections between tricks. Limit the combined body rate here
    // only, so rolls and flips retain the full Acro range.
    auto u = steer(f, aim, still);
    const V rates(f.acro.rate[0] * u.roll, f.acro.rate[1] * u.pitch, f.acro.rate[2] * u.yaw);
    const double factor = max(1., glm::length(rates) / 320.);
    u.pitch /= factor;
    u.roll /= factor;
    u.yaw /= factor;
    return u;
}
inline V lens(const Flight &f) {
    return f.a.q * (glm::angleAxis(double(f.acro.angle()), right) * ahead);
}
constexpr int ticks = 8;
static_assert(step * ticks == 1. / 60.);
struct Sample {
    Flight flight;
    Sticks in;
    const char *move;
    void write(std::ostream &o, size_t frame) const {
        const auto &a = flight.a;
        o << frame << ',' << (flight.paris ? "Paris" : "Perth") << ',' << move << ',' << flight.flying << ','
          << a.p.x << ',' << a.p.y << ',' << a.p.z << ',' << a.v.x << ',' << a.v.y << ',' << a.v.z << ','
          << a.q.w << ',' << a.q.x << ',' << a.q.y << ',' << a.q.z << ',' << lens(flight).y << ',' << in.gas
          << ',' << in.pitch << ',' << in.roll << ',' << in.yaw;
    }
    static constexpr auto fields =
        "frame,map,move,seconds,x,y,z,vx,vy,vz,qw,qx,qy,qz,dir_y,gas,pitch,roll,yaw";
};

// Fly the entire routine through the normal 480 Hz physics and contact solver.
// Keep one state per displayed frame so both maps can be prepared before takeoff.
class Course {
    Flight f = startFlight();
    Frame m{true};
    int tick = 0;
    const char *move = "split-s";
    std::vector<Sample> samples;
    template <class Control> void fly(double seconds, Control input) {
        const int count = int(std::lround(seconds / step));
        for (int i = 0; i < count; ++i) {
            const auto u = input(sm(0., seconds, i * step));
            f.tick(u);
            ++tick;
            if (f.crashed || f.grounded || f.inWater() || !f.acroAirActive() ||
                !std::isfinite(glm::length(f.a.p)) || !(std::abs(f.flying - tick * step) < 1.e-6))
                throw std::runtime_error(std::string("Vol interrompu • ") + move + " • " +
                                         std::to_string(tick * step));
            if (tick % ticks == 0)
                samples.push_back({f, u, move});
        }
    }
    // Angles in degrees, collective as thrust per mass in m/s².
    void pose(double seconds, double yaw, double pitch, double roll, double lift) {
        const auto first = f.a.q, goal = m.pose(yaw, pitch, roll);
        fly(seconds, [&](double t) { return steer(f, glm::slerp(first, goal, t), lift); });
    }
    void pitch(double seconds, double yaw, double from, double to, double lift) {
        fly(seconds, [&](double t) { return steer(f, m.pose(yaw, std::lerp(from, to, t)), lift); });
    }
    void roll(double seconds, double yaw, double from, double to, double lift) {
        fly(seconds, [&](double t) { return steer(f, m.pose(yaw, 0, std::lerp(from, to, t)), lift); });
    }
    // Local horizontal speed (m/s) and absolute altitude (m). On a line
    // constrain the transverse position, e.g. through a bridge opening.
    void cruise(double seconds, double vx, double height, double vs, double yaw) {
        fly(seconds, [&](double) { return track(f, m, {vx, height, vs}, yaw); });
    }
    void line(double seconds, double x, double height, double vs, double yaw) {
        fly(seconds, [&](double) {
            const double offset = x - m.local(f.a.p - m.origin).x;
            return track(f, m, {clamp(1.3 * offset, -12., 12.), height, vs}, yaw);
        });
    }
    void bridge() {
        move = "split-s";
        line(1.8, 0, 29, -12, 180);
        pose(.26, 180, 0, 0, 22);
        roll(.44, 180, 0, f.paris ? 180. : -180., 1);
        pose(.30, 0, -95, 0, 1);
        pose(.47, 0, -42, 0, 33);
        line(8.6, 0, 3, 16, 0);
        move = "power-loop";
        pose(.45, 0, 42, 0, 62);
        pose(.76, 0, 82, 0, 53);
        pitch(.48, 0, 82, 96, 53);
        pitch(1.57, 0, 96, 187, 3);
        pitch(1.45, 0, 187, 258, 1);
        pitch(.48, 0, 258, 279, 1);
        pitch(.74, 0, 279, 352, 49);
        line(4.1, 0, 3, 16, 0);
        move = "reversal";
        pose(.53, 0, 42, 0, 35);
        pose(.53, 0, 55, 0, 28);
        pose(.65, 180, -13, 0, 6);
        line(6.25, 0, 20, -11, 180);
        move = "matty-flip";
        pitch(.51, 180, -13, -151, 1.0);
        pitch(.88, 180, -151, -228, 0.6);
        pitch(.36, 180, -228, -301, 19);
        pitch(.5, 180, -301, -354, 50);
        line(5, 0, 3, 12, 180);
    }

  public:
    std::vector<Sample> run() {
        (void)perthMap(false);
        (void)perthTraffic();
        (void)perth_life::footpaths();
        samples.reserve(9600);
        bridge();
        move = "climb";
        pose(.76, 14, -33, 32, 19);
        cruise(2.5, 13, 32, 16, 42);
        // The bridge moved 14.6 m upstream. Recover that distance during
        // the climb so the dive and exit stay over the same Paris street.
        cruise(4.1, 21, 45, 4.5, 67);
        cruise(3.4, 18, 51, 10, 53);
        cruise(2.4, 15, 47, 10, 41);
        line(3.5, 224.7, 59, 7, 0);
        move = "dive";
        pose(.68, 0, -99, 0, 1.5);
        pose(2.08, 0, -105, 0, 0);
        pose(.46, 0, -28, 0, 3);
        pose(.52, 0, 10, 0, 52);
        line(2, 225, 12, 12, 0);
        move = "sky";
        pose(.44, 0, -8, 0, 57);
        pose(.58, 48, 43, 0, 37);
        pose(.81, 135, 72, 0, 2);
        // Match on the sky. Only translate the horizontal origin between
        // two disjoint scenes. Keep the clock, velocity, attitude, PID and motors.
        if (lens(f).y < .995)
            throw std::runtime_error("Transition hors du ciel");
        m = Frame(false);
        f.a.p = m.origin + m.world({0., f.a.p.y, -11.2});
        f.paris = false;
        f.liveWaterfront = true;
        f.liveTraffic = false;
        pose(.55, 180, -13, 0, 1);
        line(6, 0, 29, -12, 180);
        bridge();
        move = "climb";
        pose(.77, 28, -33, -30, 20);
        cruise(2.8, 6, 36, 20, 24);
        cruise(3.1, 14, 67, 18, 42);
        cruise(4.7, 22, 82, 8, 74);
        cruise(1.65, 15, 85, 8, 51);
        cruise(3.5, 2, 82, 5, 18);
        move = "dive";
        pose(.68, 18, -99, 0, 1.5);
        pose(2.82, 18, -105, 0, 0);
        pose(.46, 18, -28, 0, 3);
        pose(.50, 18, 10, 0, 54);
        cruise(2, 4.5, 13, 13, 18);
        move = "bank-roll";
        cruise(1.15, 0, 19, 14, 0);
        cruise(1.35, -16, 25, 6, -49);
        cruise(2.4, -22, 27, 0, -89);
        pose(.23, -90, -12, 0, 26);
        roll(.87, -90, 0, 360, 2);
        cruise(2.2, -20, 34, -4, -97);
        cruise(1.7, -10, 32, -17, -144);
        cruise(3.9, -2, 23, -22, -171);
        move = "quay";
        cruise(3.9, -10, 26, -20, -159);
        line(2.4, 0, 7, -17, 180);
        line(6.7, 0, 2.8, -16, 180);
        pose(.58, 180, 19, 0, 44);
        pose(.84, 248, -11, 36, 16);
        cruise(158. - tick * step, -16, 34, -3, -108);
        if (tick % ticks)
            throw std::runtime_error("Dernière image incomplète");
        return std::move(samples);
    }
};
} // namespace ik::freestyle
