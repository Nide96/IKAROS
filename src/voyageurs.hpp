#pragma once
#include "street_motion.hpp"
#include "rail.hpp"

namespace ik::voyageurs {
// Reject all passenger work outside station areas. Each sphere
// covers the complete service, including its cars in motion between stops.
inline bool near(bool paris, F eye, float radius) {
    if (!paris)
        return false;
    struct Area {
        V center;
        double radius;
    };
    static const auto areas = [] {
        std::array<Area, unsigned(rail::Site::Count)> out{};
        for (auto &s : rail::services()) {
            if (!s.platform)
                continue;
            const size_t k = size_t(s.site);
            const V at = s.point(s.strip * .5);
            if (out[k].radius == 0.)
                out[k].center = at;
            out[k].radius = std::max(out[k].radius, glm::distance(at, out[k].center) + .5 * s.strip + 7.);
        }
        return out;
    }();
    for (auto &a : areas) {
        V d = V(eye) - a.center;
        if (glm::dot(d, d) <= sq(a.radius + radius))
            return true;
    }
    return false;
}

// A pair uses opposite waiting areas at the same doorway. They swap places
// at each stop. The line 2 shuttle serves two platforms per track,
// with one person waiting at each station and one aboard between stops.
struct Group {
    const rail::Service *line;
    unsigned seed;
    int car, door;
    V waiting; // centre of the queue, for scene probes and broad-phase culling
    double lane, reach, exit = 0.;

    bool shuttle() const { return line->stock == rail::Stock::M2; }
    bool metro() const { return line->stock == rail::Stock::Metro || shuttle(); }
    unsigned members() const { return shuttle() ? 3 : 2; }
    // The porcelain tiles lie 26 mm above the structural deck (stations.py).
    double platformHeight() const { return rail::platformHeight(*line) + (shuttle() ? .026 : 0.); }
    V queueCenter(double stop) const {
        const auto c = line->car(stop, car);
        return c.at(c.sign * line->platform * (line->edge + lane), platformHeight(),
                    rail::profile(line->stock).door(c.cab, door));
    }
    double inside() const { return metro() ? .566 : .681; }
    double turn() const { return metro() ? .515 : .72; }
    double straight() const { return line->edge + lane - inside() - turn(); }
    double arc() const { return turn() * .5 * pi; }
    // At the head of the platform the passenger facing the hall keeps
    // walking, while the other one still waits on the far side of the door.
    bool toExit(unsigned member) const { return exit > 0. && flank(member) < 0; }
    double distance(unsigned member) const { return toExit(member) ? exit : reach; }
    double total(unsigned member) const { return straight() + arc() + distance(member) - turn(); }
    double queue() const { return straight() + arc() + 1.15 - turn(); }
    int flank(unsigned member) const {
        if (exit > 0.)
            return member ? -line->platform : line->platform;
        return (seed + member) % 2 ? 1 : -1;
    }
    unsigned id(unsigned member) const {
        // Leave headroom under the lower lintel on the metro.
        unsigned key = seed + 16 * member;
        if (metro())
            while (paris_walk::scaleFor(key) > (shuttle() ? 1.f : 1.016f))
                ++key;
        return key;
    }
};

inline const auto &groups() {
    static const auto list = [] {
        std::vector<Group> result;
        unsigned n = 0;
        for (const auto &s : rail::services()) {
            unsigned line = n++;
            if (!s.platform || s.parked())
                continue;
            const auto body = rail::profile(s.stock);
            const bool metro = s.site == rail::Site::Bastille;
            for (int i = 0; i < s.count; ++i) {
                const auto c = s.car(0., i);
                if (s.stock == rail::Stock::M2) {
                    // Stagger active doors across the two tracks. Keep a clear
                    // strip behind the tactile paving and in front of the seats.
                    for (int d = 0; d < body.doors(); ++d) {
                        if ((i + d + (s.platform > 0)) % 2)
                            continue;
                        const unsigned seed = 0x1c000u + line * 2048u + (i * body.doors() + d) * 83u;
                        const double lane = 1.55 + .70 * unit(seed + 11);
                        const double reach = c.cab && d == 2 ? 2.05 : 2.2 + .95 * unit(seed + 23);
                        Group g{&s, seed, i, d, V(0.), lane, reach};
                        g.waiting = g.queueCenter(0.);
                        result.push_back(g);
                    }
                    continue;
                }
                // Both doors on the leading car, then one per carriage.
                for (int d = i ? 1 : 0; d < 2; ++d) {
                    const unsigned seed = 68491u + 421u * line + 39u * (2 * i + d);
                    // The third northern platform has closer canopy columns.
                    const double lane =
                        s.site == rail::Site::Lyon && s.origin.y < 12.3 ? .695 :
                        s.site == rail::Site::Nord && s.platform > 0 ? .88 : .99 + .13 * unit(seed + 11);
                    double reach = 3.28 + .84 * unit(seed + 23);
                    if (metro)
                        reach = i == 0 ? 1.53 : 2.45 + .40 * unit(seed + 23);
                    const V waiting = c.at(c.sign * s.platform * (s.edge + lane), rail::platformHeight(s),
                                           body.door(c.cab, d));
                    // At Gare de l'Est the glass front starts six metres
                    // behind the rail origin (paris_gares.est, rail::fleet).
                    // Stay on the island, 1.15 m short of the closed hall.
                    const double exit = s.site == rail::Site::Est && i == 0 && d == 1
                                            ? glm::dot(waiting - s.origin, s.direction) + 6. - 1.15
                                            : 0.;
                    result.push_back({&s, seed, i, d, waiting, lane, reach, exit});
                }
            }
        }
        return result;
    }();
    return list;
}

// Exact integral of a trapezoidal speed profile. The derivative vanishes
// at both ends, including a seek directly to the instant of departure.
struct Walk {
    double length, pace, ramp;
    double duration() const { return length / pace + ramp; }
    struct Sample {
        double distance, speed;
    };
    Sample at(double t) const {
        double remaining = duration() - t;
        if (t <= 0.)
            return {0., 0.};
        if (remaining <= 0.)
            return {length, 0.};
        if (t < ramp)
            return {.5 * pace / ramp * sq(t), pace * t / ramp};
        if (remaining < ramp)
            return {length - .5 * pace / ramp * sq(remaining), pace * remaining / ramp};
        return {pace * (t - .5 * ramp), pace};
    }
};

struct Exchange {
    Walk alight, approach, board;
    double out, lineUp, in;
    explicit Exchange(const Group &g, unsigned member) {
        const auto id = g.id(member);
        alight = {g.total(member), 1.19 + .27 * unit(id + 41), .46};
        approach = {alight.length - g.queue(), 1.08 + .21 * unit(id + 42), .27};
        board = {g.queue(), 1.21 + .21 * unit(id + 43), .44};
        const auto &s = *g.line;
        if (g.shuttle()) {
            // The first people step forward as the train slows down. Let
            // others finish boarding up to half a second before closure.
            out = 2.21 + 1.95 * unit(id + 68);
            lineUp = s.period() - .28 - 9. * unit(id + 54);
            in = s.period() + s.dwell - 3.25 - 4.65 * unit(id + 70) - board.duration();
            return;
        }
        const bool metro = s.stock == rail::Stock::Metro;
        out = 2.21 + (metro ? .34 : 1.12) * unit(id + 68);
        // Leave the hall earlier to keep the original queue arrival time.
        const double extra = (g.distance(member) - g.reach) / approach.pace;
        lineUp = s.period() - .28 - 2.43 * unit(id + 54) - extra;
        const double finish = s.dwell - (metro ? 2.98 + .30 * unit(id + 70) : 3.58 + 1.98 * unit(id + 70));
        in = s.period() + finish - board.duration();
    }
};

struct Sample {
    paris_walk::Place body;
    double walk;
    unsigned seed;
    V velocity;
    bool aboard;
};

// A straight threshold, a quarter-circle into the lane, then a
// walk along the platform. Distance along the arc drives both feet and
// heading. The walk clock stops inside the moving carriage.
inline Sample sample(const Group &g, unsigned member, double seconds, const rail::Motion &train) {
    const auto &s = *g.line;
    const auto q = rail::profile(s.stock);
    const auto id = g.id(member);
    const auto e = Exchange(g, member);
    const double period = s.period();
    // A shuttle passenger waits one full period, then travels one leg.
    // Time directly determines both the station and the side of the door,
    // preserving identity when scrubbing a replay, even across t = 0.
    const double interval = g.shuttle() ? .5 * period : period;
    const double cycle = g.members() * interval;
    const double clock = seconds + s.phase + member * interval;
    const double lap = std::floor(clock / cycle);
    const double t = clock - cycle * lap;
    const double arrival = g.members() * lap - member;
    const bool east = g.shuttle() && std::fmod(arrival, 2.) != 0.;
    const double stop = east ? s.travel() : 0.;
    const auto a = e.alight.at(t - e.out), b = e.approach.at(t - e.lineUp), c = e.board.at(t - e.in);
    const double walk = 2. * lap * e.alight.length + a.distance + b.distance + c.distance;
    const double d = std::max(0., a.distance - b.distance - c.distance);
    const double speed = a.speed + b.speed + c.speed;
    const bool aboard = t <= e.out || t >= e.in + e.board.duration();
    const rail::Car car = s.car(aboard ? train.start : stop, g.car);
    const double side = car.sign * s.platform;
    const double z = q.door(car.cab, g.door);
    const V outward = side * car.lateral();
    const int sign =
        g.shuttle() ? (std::fmod(std::floor(.5 * arrival) + g.seed, 2.) == 0. ? -1 : 1) : g.flank(member);
    const V along = double(car.sign * sign) * car.axis;
    const V level = along - along.y * up;
    const double bend = std::clamp(d - g.straight(), 0., g.arc()) / g.turn();
    const double x = g.inside() + std::min(d, g.straight()) + g.turn() * sin(bend);
    const double y = g.turn() * (1. - cos(bend)) + std::max(0., d - g.straight() - g.arc());
    const double localZ = z + car.sign * sign * y;
    const bool metro = s.stock == rail::Stock::Metro;
    // Transfer weight over the step, sharing the measured platform and
    // floor heights with the car mesh. Keep both shoes on the local slope.
    // On line 2 the short plate leads onto a raised coping and tactile
    // tiles. Transfer the weight over the whole strip, not the 10 cm gap.
    const double onset = q.width - (g.shuttle() ? .20 : .018);
    const double end = g.shuttle() ? s.edge + .95 : rail::stepX(s, 1.);
    const double ramp = (g.platformHeight() - q.floor) / (end - onset);
    // Blend over a shoe length on entry and a stride at the outer lip
    // so the trailing foot clears the plate. Grade is the derivative.
    auto ease = [](double d, double r) { return d > r ? d : d < -r ? 0. : sq(d + r) / (4. * r); };
    const double apron = metro ? .695 : .42;
    const double height = q.floor + ramp * (ease(x - onset, .24) - ease(x - end, apron));
    const double slope = ramp * (sat(.5 + .5 * (x - onset) / .24) - sat(.5 + .5 * (x - end) / apron));
    const V p = car.at(side * x, height, localZ);
    const V grade = along.y * level + slope * outward;
    V direction = cos(bend) * outward + sin(bend) * level;
    auto turn = [](V from, V to, double phase) {
        const double angle = .5 * pi * sm(0., 1., phase);
        return cos(angle) * from + sin(angle) * to;
    };
    const double outside = e.out + e.alight.duration();
    const double ready = e.lineUp + e.approach.duration();
    const double inside = e.in + e.board.duration();
    if (t >= inside) {
        const double angle = pi * sm(inside + .23, inside + 1.86, t);
        direction = -cos(angle) * outward + sin(angle) * level;
    } else if (t >= e.in) {
        direction = -direction;
    } else if (t >= ready) {
        const double turnTime = std::min(.67, .5 * (e.in - ready));
        const double weight = std::min(t - ready, e.in - t) / turnTime;
        direction = turn(-level, -outward, weight);
    } else if (t >= e.lineUp) {
        direction = -level;
    } else if (t >= e.lineUp - .74) {
        direction = turn(-outward, -level, (t - e.lineUp + .74) / .74);
    } else if (t >= outside) {
        // Read the signs ahead before looking back down the platform.
        const double pause = g.toExit(member) ? 2.6 : 0.;
        direction = turn(level, -outward, (t - outside - pause) / .78);
    }
    auto pose = paris_walk::manner(id, seconds, speed / 1.19);
    const float rest = 1.f - pose.moving;
    const float platform = float(sm(.46, g.straight() + .2, d));
    const float attention =
        platform * rest *
        float(sm(.18, 1.8, abs(train.speed)) * (1. - sm(7., 32., std::abs(train.start - stop))));
    const float gaze =
        float(glm::dot(g.shuttle() ? double(east ? -car.sign : car.sign) * car.axis : s.direction,
                       glm::cross(direction, up)));
    pose.gaze = std::lerp(pose.gaze, .86f * gaze, attention);
    pose.lookUp += .19f * platform * rest * float(sm(.42, .93, sin(seconds * .47 + id))) * (1.f - attention);
    // Alone in the boarding queue, let the empty hand rest by the coat.
    // Keep the full movement when a passenger actually checks a phone.
    pose.gesture *= platform * (1.f - attention) * (pose.phone ? 1.f : .154f);
    if (g.shuttle()) {
        pose.metroPassenger = true;
        // Check the gap before stepping across, then look towards the
        // platform exit. The actual feet and the collision path still use
        // the same arc length. All channels also work in reverse playback.
        const float gap = float(sm(.07, .52, d) * (1. - sm(.91, 1.67, d)));
        pose.lookUp -= gap * (.16f + .12f * float(unit(id + 119)));
        pose.gaze *= 1.f - .68f * gap;
        // A passenger puts the phone down between checks. Lead the arm
        // with a short glance, and let an arriving train take precedence.
        const float idle = rest * platform * (1.f - attention);
        if (idle > 0) {
            const double clock = seconds * (.37 + .31 * unit(id + 120)) + 2. * pi * unit(id + 121);
            if (pose.phone) {
                pose.gesture *= float(sm(-.55, .27, sin(clock)));
                pose.lookUp -= .091f * idle * float(sm(-.55, .27, sin(clock + .16))) * (1.f - pose.gesture);
            }
            const float scan = idle * (1.f - pose.gesture);
            const float glance = float(sm(.36, .86, cos(clock + 2.14)));
            pose.gaze += (.31f + .19f * float(unit(id + 122))) * scan * glance * (id & 1 ? -1.f : 1.f);
            pose.weight = std::lerp(pose.weight, .72f * float(sin(clock - .4)), .66f * scan);
        }
    }
    const V velocity = aboard ? rail::velocity(s, train, g.car, V(side * x, height, localZ))
                              : speed * (direction + up * glm::dot(grade, direction));
    return {{F(p), F(direction), F(grade), speed, pose}, walk, id, velocity, aboard};
}

template <class Callback>
inline void visit(bool paris, F eye, double seconds, float radius, Callback callback, bool exterior = false) {
    if (!near(paris, eye, radius))
        return;
    const rail::Service *previous = nullptr;
    rail::Motion now{};
    bool inRange = true;
    for (const auto &g : groups()) {
        const auto &s = *g.line;
        V delta = V(eye) - g.waiting;
        const double reach = radius + std::max(g.reach, g.exit) + 4.;
        if (glm::dot(delta, delta) > sq(reach + s.travel()))
            continue;
        if (previous != &s) {
            previous = &s;
            now = s.motion(seconds);
            // A shuttle passenger can be at either terminus or on the
            // moving train. Reject the empty stretch once per service.
            inRange = true;
            if (g.shuttle()) {
                auto nearby = [&](double start) {
                    const V d = V(eye) - s.point(start + .5 * s.length());
                    return glm::dot(d, d) <= sq(radius + .5 * s.length() + 5.);
                };
                inRange = nearby(0.) || nearby(s.travel()) || nearby(now.start);
            }
        }
        if (!inRange || (!g.shuttle() && glm::dot(delta, delta) > sq(reach + now.start)))
            continue;
        for (unsigned j = 0; j < g.members(); ++j) {
            const Sample p = sample(g, j, seconds, now);
            const F d = p.body.point - eye;
            if (glm::dot(d, d) > radius * radius)
                continue;
            // The leaves are opaque. An exterior camera cannot see a rider
            // inside a closed car. Keep them for cabin views and contacts.
            if (exterior && p.aboard && !now.doors && glm::dot(d, d) > 3.f * 3.f)
                continue;
            if constexpr (requires { callback(p.body, p.walk, p.seed, true, p.velocity); })
                callback(p.body, p.walk, p.seed, true, p.velocity);
            else
                callback(p.body, p.walk, p.seed, true);
        }
    }
}
} // namespace ik::voyageurs
