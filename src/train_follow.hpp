#pragma once
#include "blue_hour.hpp"
#include "rail.hpp"

namespace ik::train {
inline constexpr unsigned site = 0;
inline constexpr double delay = 3., duration = 28., gap = 6., height = 4.65;
inline constexpr int frames = int(duration * 60);
inline const rail::Service &line(bool elevated = false) {
    return rail::services()[elevated ? 18 : 6];
}

// Car zero faces backwards during departure. Use its rear fairing, not the
// centre of the carriage (which would aim through the train roof).
inline V tail(const rail::Motion &motion, bool elevated = false) {
    const auto &s = line(elevated);
    return s.car(motion.start, 0).at(0., 2.1, rail::profile(s.stock).end());
}
inline V heading(const rail::Service &s, const rail::Motion &motion) {
    if (!s.track)
        return s.direction;
    V v = -s.car(motion.start, 0).axis;
    v.y = 0.;
    return glm::normalize(v);
}
inline void launch(Flight &f, bool elevated = false) {
    const auto &s = line(elevated);
    if (elevated) {
        if (!f.paris || f.departure != site || s.stock != rail::Stock::M2 || s.parked() || !s.track ||
            s.count != 5 || s.dwell < delay)
            throw std::runtime_error(tr("Départ de Barbès indisponible", "Barbès departure unavailable"));
    } else if (!f.paris || f.departure != site || s.site != rail::Site::Lazare || s.parked() ||
               s.count != 4 || s.dwell - s.phase != delay || s.run < duration - delay)
        throw std::runtime_error("Départ de Saint-Lazare indisponible");
    f.started = f.unlimited = f.liveTraffic = f.continuousTraffic = true;
    f.grounded = false;
    f.resting = Site::None;
    f.t = f.flying = f.streetOffset = f.env.breeze = 0.;
    if (elevated)
        f.streetOffset = s.dwell - s.phase - delay;
    const auto motion = s.motion(f.streetTime());
    const V nose = heading(s, motion);
    f.a.p = tail(motion, elevated) - nose * gap + up * (height - 2.1);
    f.a.q = glm::angleAxis(atan2(-nose.x, -nose.z), up);
    f.select(SPORT);
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
}

// Fixed downward gimbal and level horizon. Yaw and framing stay with the pilot.
inline void aim(const Flight &f, F &eye, F &dir, F &vertical, float &fov) {
    eye = F(f.a.p);
    dir = glm::normalize(F(gap * Flight::flatForward(f.a.q) - (height - 2.1) * up));
    vertical = glm::normalize(F(up) - dir.y * dir);
    fov = 60.f;
}

// Reuse the two-sided triangle test from Blue Hour, but index only the
// active corridor. Separate caches keep both courses valid after a retry.
template <bool Elevated = false> inline bool clearView(V from, V to) {
    const auto &city = perthMap(true);
    static const auto blocks = [] {
        Bounds region;
        const auto &s = line(Elevated);
        const double start = Elevated ? s.dwell - s.phase : 0.;
        const double end = Elevated ? s.run : duration;
        for (double t = 0.; t <= std::ceil(end); t += 1.) {
            F p(tail(s.motion(start + std::min(t, end)), Elevated));
            region.add(p - F(23.f));
            region.add(p + F(23.f));
        }
        const auto &blocks = perthMap(true).metro.blocks;
        std::vector<unsigned> selected;
        for (unsigned i = 0; i < blocks.size(); ++i)
            if (region.overlaps(blocks[i]))
                selected.push_back(i);
        return selected;
    }();
    blue::Sight ray{from, to - from};
    for (const auto &cell : city.cells)
        if (ray.crosses(cell) && ray.blocked({city.vertices.data() + cell.first, cell.levels.back()}))
            return false;
    // Retain only blocks intersecting the current sightline. Decoding the
    // station roof repeatedly at 10 Hz would stall an otherwise smooth pass.
    static thread_local std::vector<std::vector<QuayVertex>> cache(blocks.size());
    bool blocked = false;
    for (size_t j = 0; j < blocks.size(); ++j) {
        auto &mesh = cache[j];
        const unsigned i = blocks[j];
        if (!ray.crosses(city.metro.blocks[i])) {
            if (!mesh.empty())
                std::vector<QuayVertex>().swap(mesh);
            continue;
        }
        if (mesh.empty())
            mesh = city.metro.load(i);
        blocked |= ray.blocked(mesh);
    }
    if (blocked)
        return false;
    return true;
}

struct Score {
    int tracking = 0, composition = 0, distance = 0, smoothness = 0;
    int total() const { return tracking + composition + distance + smoothness; }
};
struct Mission {
    Score score;
    bool elevated = false;
    double take() const { return elevated ? line(true).run : duration - delay; }
    double endTime() const { return delay + take(); }
    double elapsed = 0., distance = 0., speed = 0., droneSpeed = 0., tracked = 0.;
    F2 offset{0};
    bool visible = false, framed = false, done = false;
    enum class Stop { None, Train, Obstacle, Landing, Unavailable };
    Stop stop = Stop::None;
    bool interrupted() const { return stop != Stop::None; }
    double trackedTenths() const {
        // Never announce 25 s while there is still time to lose the subject.
        return std::floor(10. * tracked + 1.e-7) / 10.;
    }
    const char *medal() const {
        if (interrupted())
            return tr("INTERROMPU", "INTERRUPTED");
        const int n = score.total();
        return n >= 90   ? tr("OR", "GOLD")
               : n >= 75 ? tr("ARGENT", "SILVER")
               : n >= 60 ? "BRONZE"
                         : tr("À REFAIRE", "TRY AGAIN");
    }
    const char *tip() const {
        if (elapsed < delay)
            return tr("Attends le départ", "Wait for departure");
        if (behind < 2.)
            return tr("Repasse derrière la rame", "Fall behind the train");
        if (!framed && std::abs(turn) > .25)
            return turn > 0 ? tr("Pivote à droite", "Turn right") : tr("Pivote à gauche", "Turn left");
        if (distance > 20.)
            return tr("Rattrape la rame", "Catch up with the train");
        if (distance < gap - 1.5)
            return tr("Ralentis un peu", "Slow down a little");
        if (!framed && std::abs(offset.y) > .20f)
            return offset.y > 0 ? tr("Monte légèrement", "Climb a little")
                                : tr("Descends légèrement", "Descend a little");
        if (!framed)
            return tr("Recadre la cabine", "Frame the rear cab");
        if (!visible)
            return tr("Dégage la vue", "Clear the view");
        if (distance > gap + 1.5)
            return tr("Rapproche-toi", "Move closer");
        if (droneSpeed < speed - 1.5)
            return tr("Accélère un peu", "Speed up a little");
        if (droneSpeed > speed + 1.5)
            return tr("Ralentis un peu", "Slow down a little");
        return tr("Garde le rythme", "Hold this pace");
    }
    const char *feedback() const {
        switch (stop) {
        case Stop::Train:
            return tr("Choc avec la rame. Freine plus tôt.", "Train impact. Brake sooner.");
        case Stop::Obstacle:
            return tr("Collision. Reste dans l’axe des rails.", "Impact. Stay over the tracks.");
        case Stop::Landing:
            return tr("Atterrissage. Garde ton altitude.", "Early landing. Hold your altitude.");
        case Stop::Unavailable:
            return tr("Rame indisponible. Relance le vol.", "Train unavailable. Restart the flight.");
        case Stop::None:
            break;
        }
        if (score.tracking < 34)
            return tr("Suis les feux rouges dès le départ.", "Follow the red lights from the start.");
        if (score.composition < 21)
            return tr("Centre la cabine dans le viseur.", "Centre the cab in the frame.");
        if (elevated && score.distance < 17)
            return tr("Garde la rame en vue sans coupure.", "Keep the cab in sight throughout.");
        if (score.distance < 17)
            return tr("Garde 6 m derrière la rame.", "Stay 6 m behind the train.");
        if (score.smoothness < 13)
            return tr("Accélère plus progressivement.", "Build up speed gradually.");
        return tr("La cabine reste bien cadrée.", "The cab stays in frame.");
    }
    void sample(const Flight &f, F eye, F dir, F vertical, float fov, float aspect) {
        if (done)
            return;
        const double now = f.streetTime();
        const double clock = elevated ? f.flying : now;
        const double end = endTime();
        const double t = std::abs(clock - delay) < 1.e-8 ? delay : std::clamp(clock, 0., end);
        const double dt = t - elapsed;
        if (dt < 0.) {
            const bool route = elevated;
            *this = {};
            elevated = route;
        }
        if (!visible || dt > .5)
            streak = 0.;
        const double interval = std::max(0., t - std::max(delay, elapsed));
        elapsed = t;
        if (f.crashed || f.grounded || !f.paris || !f.liveTraffic) {
            done = true;
            if (f.crashed)
                stop = f.cause == "Impact avec un train" || f.cause == "Impact avec une rame de métro"
                           ? Stop::Train
                           : Stop::Obstacle;
            else
                stop = f.grounded ? Stop::Landing : Stop::Unavailable;
            visible = framed = false;
            return;
        }
        done = t >= end - 1.e-8;
        const auto &s = line(elevated);
        const auto motion = s.motion(now);
        const V axis = heading(s, motion);
        const V target = tail(motion, elevated), rel = target - V(eye);
        speed = motion.speed;
        droneSpeed = glm::dot(f.a.v, axis);
        behind = glm::dot(rel, axis);
        distance = horiz(rel);
        visible = framed = false;
        turn = 0.;
        offset = {};
        if (aspect <= 0 || fov <= 0 || fov >= 179 || glm::length(glm::cross(dir, vertical)) < .01f)
            return;
        const V front = glm::normalize(V(dir)), right = glm::normalize(glm::cross(front, V(vertical)));
        const V top = glm::cross(right, front);
        turn = std::atan2(glm::dot(glm::cross(front, up), rel), front.x * rel.x + front.z * rel.z);
        const double depth = glm::dot(front, rel);
        if (depth < .1)
            return;
        const double scale = std::tan(glm::radians(double(fov)) * .5);
        auto project = [&](V v) {
            return F2(glm::dot(v, right) / aspect, glm::dot(v, top)) / float(scale * glm::dot(front, v));
        };
        offset = project(rel);
        const auto profile = rail::profile(s.stock);
        const V side = glm::cross(axis, up);
        for (double x : {-profile.width, profile.width})
            for (double y : {-2.1, profile.top - 2.1}) {
                const V v = rel + side * x + up * y;
                if (glm::dot(front, v) < .1 || glm::any(glm::greaterThan(glm::abs(project(v)), F2(1.f))))
                    return;
            }
        framed = true;
        if (behind < 2. || distance > 20. || std::abs(rel.y) > 18.)
            return;
        if (now - checked >= .1 || glm::distance(eye, lastEye) >= 1.5f ||
            glm::distance(target, lastCab) >= 1.5) {
            clear = elevated ? clearView<true>(V(eye), target) : clearView(V(eye), target);
            checked = now;
            lastEye = eye;
            lastCab = target;
        }
        visible = clear;
        if (!visible || dt > .5 || interval <= 0.)
            return;
        // Score against the entire take, never just the visible frames.
        tracked += interval;
        centered +=
            interval * sat(1. - std::max(0., glm::length(V(offset.x * aspect, offset.y, 0.)) - .07) / .64);
        if (elevated) {
            streak += interval;
            spaced = std::max(spaced, streak);
        } else
            spaced += interval * sat(1. - std::max(0., std::abs(distance - gap) - .65) / 5.);
        const double slip = glm::length(f.a.v - speed * axis);
        const double spin = glm::degrees(std::abs(f.w.y));
        smooth += interval * sat(1. - std::max(0., slip - .5) / 4. - std::max(0., spin - 5.) / 45.);
        auto points = [end](int max, double seconds) {
            return int(std::lround(max * sat(seconds / (end - delay))));
        };
        score = {points(40, tracked), points(25, centered), points(20, spaced), points(15, smooth)};
    }

  private:
    double streak = 0., behind = 0., centered = 0., spaced = 0., smooth = 0., checked = -1.;
    double turn = 0.;
    bool clear = false;
    F lastEye{0};
    V lastCab{0};
};
} // namespace ik::train
