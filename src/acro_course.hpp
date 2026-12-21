#pragma once
#include "sim.hpp"

namespace ik::acro_course {
// Deterministic paired flights. Reset only between manoeuvres. No pilot
// profile, saved config or wall-clock delta enters these physics steps.
enum class Map { Lake, Perth, Paris };
enum class Move { Roll, Flip, Recovery, Slalom, Fast, Sink, Left };
constexpr std::array moves{Move::Roll, Move::Flip, Move::Recovery, Move::Slalom,
                           Move::Fast, Move::Sink, Move::Left};
constexpr std::array phases{4, 5, 5, 4};
constexpr auto label(Map m) {
    return m == Map::Lake ? "alpine" : m == Map::Paris ? "paris" : "perth";
}
constexpr int ticks = 8;
constexpr int frames(Move m) {
    return m == Move::Roll || m == Move::Left || m == Move::Flip ? 120 : 180;
}
constexpr auto name(Move m) {
    switch (m) {
    case Move::Roll:
        return "roll";
    case Move::Flip:
        return "flip";
    case Move::Recovery:
        return "recovery";
    case Move::Slalom:
        return "slalom";
    case Move::Fast:
        return "fast";
    case Move::Sink:
        return "sink";
    case Move::Left:
        return "roll_left";
    }
    throw std::invalid_argument("Acro manoeuvre");
}

inline Flight begin(Map map, Move m, int phase) {
    Flight f;
    if (map != Map::Lake)
        f.launchCity(map == Map::Paris);
    f.freeFly = f.unlimited = f.started = f.continuousTraffic = true;
    f.liveTraffic = f.paris;
    f.liveWaterfront = !f.paris;
    f.grounded = f.env.breeze = false;
    f.resting = Site::None;
    f.c.acroDrive = phase >= 3;
    f.c.acroLift = phase >= 4;
    f.c.acroWash = f.c.acroRoll = phase >= 5;
    f.acro.rate = {720, 720, 360};
    f.acro.tilt = 12;
    const V origin = map == Map::Paris   ? ienaPier + 24. * acrossIena - 108. * upstream
                     : map == Map::Perth ? V(74, 0, 9)
                                         : V(-5, 0, -12);
    const auto dir = f.paris ? upstream : ahead;
    f.a.q = glm::angleAxis(atan2(-dir.x, -dir.z), up);
    const bool low = m == Move::Slalom || m == Move::Fast;
    f.a.p = origin + (low ? 4.5 : (m == Move::Recovery || m == Move::Sink) ? 31. : 22.) * up;
    f.a.v = f.a.q * (m == Move::Roll       ? V(4, 0, -13)
                     : m == Move::Recovery ? V(0, -4, -12)
                                           : ahead * (m == Move::Slalom ? 7.5
                                                      : low             ? 18.
                                                                        : 14.));
    // The original moving recovery mostly clears the wake. Add a
    // vertical descent and a second 360-degree roll with reduced thrust.
    if (m == Move::Sink)
        f.a.v = -4. * up;
    if (m == Move::Left)
        f.a.v = f.a.q * V(4., 0., -25.);
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    f.select(ACRO);
    return f;
}

inline Sticks input(Move m, int tick) {
    switch (m) {
    case Move::Roll:
        return {0, 0, tick >= 480 && tick < 720 ? 1. : 0., 0};
    case Move::Flip:
        return {0, 0, 0, tick >= 240 && tick < 480 ? -1. : 0.};
    case Move::Left:
        return {tick >= 480 ? -.25 : 0., 0, tick >= 480 && tick < 720 ? -1. : 0., 0};
    case Move::Sink:
    case Move::Recovery:
        return {tick < 432 ? -.9 : tick < 720 ? .62 : 0., 0, 0, 0};
    case Move::Slalom:
    case Move::Fast: {
        const double turn = tick < 120 || (tick >= 600 && tick < 840) || tick >= 1320     ? 1.
                            : (tick >= 240 && tick < 480) || (tick >= 960 && tick < 1200) ? -1.
                                                                                          : 0.;
        return {0, 0, .14 * turn, 0};
    }
    }
    throw std::invalid_argument("Acro input");
}

struct State {
    int index = 0;
    double peakYaw = 0., peakRate = 0., recoveryMin = 0., recoveryMax = 0.;
    void advance(Flight &f, Move m) {
        for (int i = 0; i < ticks; ++i) {
            f.tick(input(m, index++));
            if (f.crashed || f.grounded || f.done || !f.acroAirActive() || !f.c.acroPid ||
                !std::isfinite(glm::length(f.a.v) + glm::length(f.a.p) + glm::length(f.w) + f.force))
                throw std::runtime_error(std::string("Vol Acro interrompu • ") + name(m) + " • " + f.cause +
                                         " • " + std::to_string(index));
            peakYaw = max(peakYaw, abs(glm::degrees(f.w.y)));
            peakRate = max(peakRate, abs(glm::degrees(m == Move::Flip ? f.w.x : f.w.z)));
            recoveryMin = min(recoveryMin, f.a.v.y);
            recoveryMax = max(recoveryMax, f.a.v.y);
        }
    }
};
// Shared by the headless reference and the active Vulkan run. Round only
// when writing the trace, after the timing interval.
struct Snapshot {
    int tick;
    V pos, velocity;
    double force, rpm, peakYaw, peakRate, down, climb, wake, yaw, roll;
    Snapshot(const Flight &f, const State &s)
        : tick(s.index), pos(f.a.p), velocity(f.a.v), force(f.force), rpm(f.a.rpm), peakYaw(s.peakYaw),
          peakRate(s.peakRate), down(s.recoveryMin), climb(s.recoveryMax), wake(f.propwash),
          yaw(-glm::degrees(f.w.y)), roll(-glm::degrees(f.w.z)) {}
    static constexpr auto fields =
        "tick,x,y,z,vx,vy,vz,newton,rpm,yaw_peak,rate_peak,vmin,vmax,wake,yaw_dps,roll_dps";
    void write(std::ostream &out) const {
        out << tick;
        for (double v : {pos.x, pos.y, pos.z, velocity.x, velocity.y, velocity.z, force, rpm, peakYaw,
                         peakRate, down, climb, wake, yaw, roll})
            out << ',' << v;
    }
};
} // namespace ik::acro_course
