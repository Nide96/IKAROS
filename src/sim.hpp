#pragma once
#include "perth.hpp"
#include "paris_traffic.hpp"
#include "street_contacts.hpp"
#include "paris_moulin.hpp"
#include "paris_funicular.hpp"
#include "water_contacts.hpp"
#include "weather.hpp"
#include "city_trials.hpp"
#include "acro_air.hpp"
#include "acro_drive.hpp"
#include <optional>
#include <span>
namespace ik {
enum Mode { GPS, ALT, ANGLE, ACRO, SPORT };
inline constexpr const char *modes[] = {"GPS", "ALTITUDE", "ANGLE", "ACRO", "SPORT"};
inline constexpr int modeCount = std::size(modes);
inline constexpr bool altitudeHold(Mode mode) {
    return mode == GPS || mode == ALT || mode == SPORT;
}
struct Sticks {
    double gas = 0, yaw = 0, roll = 0, pitch = 0;
}; // Mode 2. Positive = up, right, right, forward
// Manual Acro only. Zero rates follow the current airframe, while -1 keeps
// the previous camera mount, calibration curve or flight.cfg throttle.
struct AcroProfile {
    int tilt = -1, fov = 79, throttle = -1;
    std::array<int, 3> rate{}, expo{-1, -1, -1}; // roll, pitch, yaw
    std::array<bool, 3> inverted{};
    float angle() const { return tilt < 0 ? .113f : glm::radians(float(tilt)); }
    bool raw(bool fallback) const { return throttle < 0 ? fallback : throttle != 0; }
    static double curve(double x, double e) { return x * (1. - e) + e * x * x * x; }
    double limit(int axis, double factor) const {
        return rate[axis] ? rate[axis] : glm::degrees((axis == 2 ? 5.25 : 9.3) * factor);
    }
    V command(Sticks u, double factor) const {
        // Preserve the exact operation order of the original flight controller.
        V result = V(-u.pitch * 9.3, -u.yaw * 5.25, -u.roll * 9.3) * factor;
        if (rate[0])
            result.z = -u.roll * glm::radians(double(rate[0]));
        if (rate[1])
            result.x = -u.pitch * glm::radians(double(rate[1]));
        if (rate[2])
            result.y = -u.yaw * glm::radians(double(rate[2]));
        if (inverted[0])
            result.z = -result.z;
        if (inverted[1])
            result.x = -result.x;
        if (inverted[2])
            result.y = -result.y;
        return result;
    }
    bool valid() const {
        if (tilt < -1 || tilt > 60 || fov < 55 || fov > 110 || throttle < -1 || throttle > 1)
            return false;
        for (int i = 0; i < 3; ++i)
            if ((rate[i] && (rate[i] < 60 || rate[i] > 1000)) || expo[i] < -1 || expo[i] > 90)
                return false;
        return true;
    }
    bool operator==(const AcroProfile &) const = default;
};
struct Params {
    double mass = .665, arm = .084, maxN = 10.6, kYaw = .0154, motorTau = .031;
    double capacity = 1350, resistance = .037, maxRPM = 24800;
    V inertia{.00275, .00465, .00286}, drag{.040, .085, .033};
    V kp{.142, .110, .147}, ki{.062, .037, .064}, kd{.00105, .00056, .00105};
    // mass comprend la batterie de référence de 220 g.
    double pack = .220, ambient = 20, rates = 1, speed = 9;
    double totalMass() const { return max(.23, mass + pack - .220); }
    bool raw = false, acroAero = true, acroPid = true, acroDrive = true, acroLift = true;
    bool acroWash = true, acroRoll = true;
    int acroTii = 0;
    AcroProfile controls(AcroProfile user) const {
        // Defaults fitted on 02p/08p and 14p. Never write these into a saved profile.
        if (!acroAero || !acroTii)
            return user;
        constexpr int ratesTii[2][3]{{379, 358, 376}, {708, 487, 434}};
        constexpr int expoTii[2][3]{{66, 64, 67}, {72, 51, 51}};
        const int row = acroTii == 2 ? 1 : 0;
        for (int i = 0; i < 3; ++i) {
            if (!user.rate[i])
                user.rate[i] = ratesTii[row][i];
            if (user.expo[i] < 0)
                user.expo[i] = expoTii[row][i];
        }
        return user;
    }
    bool load(std::istream &f) {
        Params p = *this;
        std::string line;
        while (std::getline(f, line)) {
            line = line.substr(0, line.find('#'));
            std::replace(line.begin(), line.end(), '=', ' ');
            std::istringstream s(line);
            std::string k;
            double v;
            if (!(s >> k))
                continue;
            if (!(s >> v) || !std::isfinite(v))
                return false;
            auto vec = [&](V &b) {
                b.x = v;
                return bool(s >> b.y >> b.z) && glm::all(glm::greaterThanEqual(b, V(0))) &&
                       glm::all(glm::lessThan(b, V(2)));
            };
            if (k == "mass" && v >= .3 && v <= 1.5)
                p.mass = v;
            else if (k == "battery_kg" && v >= .08 && v <= .55)
                p.pack = v;
            else if (k == "ambient_C" && v >= -15 && v <= 45)
                p.ambient = v;
            else if (k == "arm" && v >= .065 && v <= .15)
                p.arm = v;
            else if (k == "thrust" && v >= 6 && v <= 20)
                p.maxN = v;
            else if (k == "motor_tau" && v >= .012 && v <= .09)
                p.motorTau = v;
            else if (k == "yaw_factor" && v >= .007 && v <= .04)
                p.kYaw = v;
            else if (k == "capacity_mAh" && v >= 400 && v <= 6000)
                p.capacity = v;
            else if (k == "resistance" && v >= .005 && v <= .15)
                p.resistance = v;
            else if (k == "rpm" && v >= 12000 && v <= 42000)
                p.maxRPM = v;
            else if (k == "raw_throttle" && (v == 0 || v == 1))
                p.raw = v != 0;
            else if (k == "acro_aero" && (v == 0 || v == 1))
                p.acroAero = v != 0;
            else if (k == "acro_pid" && (v == 0 || v == 1))
                p.acroPid = v != 0;
            else if (k == "acro_drive" && (v == 0 || v == 1))
                p.acroDrive = v != 0;
            else if (k == "acro_lift" && (v == 0 || v == 1))
                p.acroLift = v != 0;
            else if (k == "acro_wash" && (v == 0 || v == 1))
                p.acroWash = v != 0;
            else if (k == "acro_roll" && (v == 0 || v == 1))
                p.acroRoll = v != 0;
            else if (k == "acro_tii" && (v == 0 || v == 1 || v == 2))
                p.acroTii = int(v);
            else if (k == "inertia" && vec(p.inertia) && glm::all(glm::greaterThan(p.inertia, V(.00049)))) {
            } else if (k == "drag" && vec(p.drag)) {
            } else if (k == "kp" && vec(p.kp)) {
            } else if (k == "ki" && vec(p.ki)) {
            } else if (k == "kd" && vec(p.kd)) {
            } else
                return false;
        }
        *this = p;
        return true;
    }
};
constexpr const char *profiles[] = {"École", "Freestyle", "Racing", "Cinéma"};
inline Params preset(Params p, int n) {
    if (n == 1) {
        p.rates = 1.22;
        p.speed = 12;
        p.motorTau *= .9;
        p.inertia *= .94;
    }
    if (n == 2) {
        p.rates = 1.44;
        p.speed = 16;
        p.motorTau *= .79;
        p.pack = .175;
        p.maxN *= 1.14;
        p.inertia *= .87;
        p.capacity *= .80;
    }
    if (n == 3) {
        p.rates = .59;
        p.speed = 6;
        p.pack = .295;
        p.motorTau *= 1.10;
        p.inertia *= 1.16;
        p.capacity *= 1.30;
    }
    return p;
}
struct Pose {
    V p = start + foot * up, v{0};
    Q q{1, 0, 0, 0};
    double rpm = 0;
};
// En inclinaison, le patin le plus bas ou le disque d'hélice touche le lac en premier.
inline V lowerPoint(Q orientation, double arm) {
    V low = orientation * V(0, -.027, -.085);
    V localUp = glm::conjugate(orientation) * up;
    V rim = V(-localUp.x, 0, -localUp.z) * (.063 / max(1.e-8, horiz(localUp)));
    for (double x : {-arm, arm})
        for (double z : {-arm, arm})
            for (V pt : {V(x, -foot, z), V(x, .02, z) + rim}) {
                V offset = orientation * pt;
                if (offset.y < low.y)
                    low = offset;
            }
    for (double z : {-.04, .042}) {
        V top = orientation * V(0, .057, z);
        if (top.y < low.y)
            low = top;
    }
    return low;
}
enum class Approach { Ready, Slope, Edge, Speed, Attitude };
struct Flight {
    TrialClock rush;
    Params c;
    std::optional<Params> launchAcro;
    AcroProfile acro;
    World env;
    Mode mode = GPS;
    bool captureStop = false, captureHeight = false;
    Pose a;
    V w{0}, integ{0}, filtered{0}, anchor = a.p, wind{0}, bodyTorque{0};
    std::array<double, 4> rpm{}, health{1, 1, 1, 1}, thrust{};
    double wakeMemory = 0., rollBrake = 0.;
    double t = 0, flying = 0, mah = 0, volts = 25.2, amps = 0, propwash = 0, force = 0, maxSpeed = 0,
           maxHeight = 0, dist = 0;
    double temperature = 20;
    double waterRpm = -1;
    V impactNormal{0}, impactVelocity{0};
    double impactRpm = -1;
    bool inWater() const { return waterRpm >= 0; }
    double cold() const { return sat((20 - temperature) / 35.); }
    double resistance() const { return c.resistance * (1 + 1.25 * cold()); }
    double accuracy = 0, landing = 0, altI = 0;
    int passed = 0;
    bool drillMiss = false;
    // Paris is already moving on the launch pad. Keep this offset separate
    // from race times, and reuse it during replay and collision queries.
    double streetOffset = 0;
    // Ground stops pause flight time, never a moving street or vessel.
    // Extra actors are present only when their map layer is enabled.
    bool continuousTraffic = false;
    bool liveTraffic = false, liveWaterfront = false;
    int actorWeather = 0, actorLight = 1;
    double streetTime() const { return flying + (perth || continuousTraffic || liveWaterfront ? streetOffset : 0.); }
    bool grounded = true, started = false, crashed = false, done = false, freeFly = false;
    // Optional ring progress in free flight. Landing still allows another takeoff.
    bool countFreeGates = false;
    // Some lessons are also freeFly (no gates), but still use a real pack and hard limits.
    bool unlimited = false;
    // perth is the historical urban-flight flag, also used by water and pacing.
    bool perth = false, paris = false;
    V port() const { return paris ? seinePad : pontoon; }
    V chartCenter() const { return paris ? parisCenter : quay; }
    double chartRadius() const { return paris ? parisRadius : perthRadius; }
    std::span<const LaunchSite> sites() const {
        return paris ? std::span<const LaunchSite>(parisSites) : std::span<const LaunchSite>(perthSites);
    }
    int beacon = 0;
    IenaCrossing iena;
    Site resting = Site::None;
    int stops = 0;
    static constexpr int totalBeacons = 37;
    V waypoint(int i) const {
        double t = i * (2 * pi / (totalBeacons - 1));
        return paris ? seineLap(t) : eight(1.5 * pi + t);
    }
    unsigned departure = 0;
    void launchPerth(unsigned index = 0) { launchCity(false, index); }
    void launchParis(unsigned index = 0) { launchCity(true, index); }
    void launchCity(bool inParis, unsigned index = 0) {
        rush = {};
        iena = {};
        paris = inParis;
        (void)perthMap(paris);
        // Load both sets of spatial queries before the first fixed step.
        (void)roadTraffic(paris);
        if (!paris)
            (void)perth_life::footpaths();
        if (index >= sites().size())
            throw std::out_of_range("Départ inconnu");
        const auto &site = sites()[index];
        departure = index;
        freeFly = perth = true;
        a.q = Q(1, 0, 0, 0);
        a.p = port() + foot * up;
        if (paris)
            a.q = glm::angleAxis(atan2(-upstream.x, -upstream.z), up);
        resting = Site::Pad;
        if (index) {
            auto s = perthMap(paris).below(site.probe, 400);
            V to = site.target - site.probe;
            a.q = s.tilt() * glm::angleAxis(atan2(-to.x, -to.z), up);
            if (!perthMap(paris).clearToLand(s, a.q, c.arm))
                throw std::runtime_error(std::string(site.name) + " • départ sans appui");
            a.p = s.point + up * (foot / s.normal.y);
            resting = s.kind;
        }
        select(GPS);
    }
    void launchTrial(int course, int sector = 0) {
        const auto &track = cityTrials.at(course);
        reset();
        launchCity(track.map == 0, track.site);
        rush.begin(course, sector);
        started = unlimited = true;
        grounded = false;
        resting = Site::None;
        a.p = track.startPosition(rush.first);
        // The airborne start can be in a different collision cell from the
        // nearby launch pad. Resolve the ground-effect query before takeoff.
        (void)groundBelow(2.5);
        if (track.tunnel() || track.cathedral())
            a.v = 5. * track.normal(rush.first);
        a.q = glm::angleAxis(atan2(-track.normal(rush.first).x, -track.normal(rush.first).z), up);
        select(SPORT);
        a.rpm = c.maxRPM * sqrt(c.totalMass() * gravity / (4. * c.maxN));
        rpm.fill(a.rpm);
    }
    std::string cause;
    void reset() {
        auto cfg = c;
        auto overlay = launchAcro;
        auto controls = acro;
        auto weather = env;
        Mode m = mode;
        bool f = freeFly;
        *this = Flight{};
        c = cfg;
        launchAcro = overlay;
        acro = controls;
        temperature = c.ambient;
        env = weather;
        mode = m;
        freeFly = f;
    }
    void select(Mode m) {
        if (mode != m)
            wakeMemory = rollBrake = 0.;
        bool assisted = m == SPORT || (mode == SPORT && m == GPS);
        captureStop = assisted && horiz(a.v) > .5;
        captureHeight = assisted && abs(a.v.y) > .5;
        mode = m;
        anchor = a.p;
        integ = V(0);
        if (acroAirActive() && acroParams().acroPid)
            filtered = w; // Avoid differentiating the previous mode's filter state.
        altI = 0;
    }
    double battery() const { return unlimited ? 1. : sat(1 - mah / (c.capacity * (1 - .23 * cold()))); }
    int score() const {
        if (rush.active)
            return (rush.cleared() - rush.first) * 1000 / 3;
        if (perth)
            return int(900. * beacon / totalBeacons) + (done ? 100 : 0);
        return int(
            clamp(accuracy * 230. +
                      (done ? 210. * sat(1 - landing / 2.) + 100. * sat(1 - horiz(a.p - finish) / pad) : 0.),
                  0., 1000.) +
            .5);
    }
    V target() const { return passed < 3 ? gate[passed] : finish + up * foot; }
    static V flatForward(Q q) {
        V f = q * ahead;
        f.y = 0;
        return horiz(f) > .001 ? glm::normalize(f) : ahead;
    }
    void hit(const char *msg) {
        crashed = true;
        cause = msg;
        V relative = a.v - impactVelocity;
        double energy = .5 * c.totalMass() * glm::dot(relative, relative);
        V dir = glm::conjugate(a.q) * relative / max(.01, glm::length(relative));
        for (unsigned i = 0; i < 4; i++) {
            double facing = glm::dot(dir, glm::normalize(V(i == 1 || i == 2 ? 1 : -1, -.38, i < 2 ? -1 : 1)));
            health[i] = sat(health[i] - (.18 + .92 * sat(facing) + .09 * i) * energy / 17.);
        }
        rpm.fill(0);
        a.rpm = 0;
    }
    // Keep the pre-stop rotor speed and the contact normal for the crash
    // animation. Water and sector boundaries use hit() directly.
    void solidHit(const char *msg, V normal, V velocity = V(0)) {
        impactVelocity = velocity;
        V relative = a.v - velocity;
        if (glm::length(normal) < 1.e-9)
            normal = glm::length(relative) > 1.e-9 ? -relative : up;
        impactNormal = glm::normalize(glm::dot(normal, relative) > 0 ? -normal : normal);
        impactRpm = a.rpm;
        hit(msg);
    }
    // Démonstration et test bout en bout, uniquement via les quatre voies de la radio.
    Sticks quayTutor() const {
        // The helper drives the same four stick channels as a pilot. It never writes a pose.
        bool returning = beacon == totalBeacons;
        V offset = (returning ? port() + foot * up : waypoint(beacon)) - a.p;
        V nose = flatForward(a.q), side = glm::cross(nose, up);
        double range = horiz(offset);
        double gas = clamp((2. - a.p.y) * .45, -.27, .45);
        if (returning && range < 1.1 && horiz(a.v) < 1.1)
            gas = -.20;
        V demand = offset * min(returning ? .82 : 1.55, 4. / max(.01, range));
        if (!beacon && a.p.y < 1.7)
            demand *= .16;
        double angle = atan2(glm::dot(demand, side), glm::dot(demand, nose));
        return {gas, range < 1.4 ? 0. : clamp(angle * 1.22, -.82, .82),
                clamp(glm::dot(demand, side) / c.speed, -1., 1.),
                clamp(glm::dot(demand, nose) / c.speed, -1., 1.)};
    }
    Sticks tutor() const {
        if (perth)
            return quayTutor();
        V to = target() - a.p;
        V f = flatForward(a.q), r = glm::cross(f, up);
        double speed = clamp(-to.z * 1.1, 1., 6.);
        if (passed == 3)
            speed = clamp(-to.z * .66, -3., 5.);
        V vel{clamp(to.x * .91, -3.6, 3.6), clamp(to.y * .84, -1.7, 2.7), -speed};
        if (passed == 3 && horiz(to) > 2)
            vel.y = clamp((max(finish.y + 2.6, target().y) - a.p.y) * .86, -1.5, 2.);
        if (passed == 3 && horiz(to) <= 2)
            vel.y = clamp(-.58 - abs(to.y) * .42, -1.25, -.48);
        if (passed == 0 && a.p.y < 5)
            vel.z = -.9;
        return {vel.y / (vel.y > 0 ? 4. : 3.), clamp(-f.x * .95, -1., 1.),
                clamp(glm::dot(vel, r) / c.speed, -1., 1.), clamp(glm::dot(vel, f) / c.speed, -1., 1.)};
    }
    Surface groundBelow(double depth) const {
        auto s = perthMap(paris).below(a.p, depth);
        const auto padPos = port();
        if (horiz(a.p - padPos) <= pad && a.p.y >= padPos.y && a.p.y - padPos.y <= depth &&
            (!s || s.point.y < padPos.y))
            return {Site::Pad, V(a.p.x, padPos.y, a.p.z), up};
        return s;
    }
    Q restingOrientation(const Surface &s) const {
        auto flat = flatForward(a.q);
        return s.tilt() * glm::angleAxis(atan2(-flat.x, -flat.z), up);
    }
    Approach approach(const Surface &s) const {
        if (!s.supports())
            return Approach::Slope;
        if (s.kind != Site::Pad && !perthMap(paris).clearToLand(s, restingOrientation(s), c.arm))
            return Approach::Edge;
        if (-a.v.y > 1.65 || -glm::dot(a.v, s.normal) > 1.65 || horiz(a.v) > 2.25)
            return Approach::Speed;
        if (glm::dot(a.q * up, s.normal) < .965925826289068 || glm::length(w) > 2.5)
            return Approach::Attitude;
        return Approach::Ready;
    }
    void settle(const Surface &s) {
        landing = max(0., -a.v.y);
        a.p.y = s.point.y + foot / s.normal.y;
        a.q = restingOrientation(s);
        a.v = w = integ = filtered = bodyTorque = V(0);
        grounded = true;
        captureStop = captureHeight = false;
        resting = s.kind;
        if (perth && s.kind != Site::Pad)
            ++stops;
        rpm.fill(0);
        thrust.fill(0);
        a.rpm = force = amps = propwash = altI = 0;
        wakeMemory = rollBrake = 0.;
        anchor = a.p;
    }
    // Resolve a support plane independently of visual detail. The hull still
    // sweeps the entire step, so a nearby wall cannot turn into a touchdown.
    bool cityContact(V prev) {
        auto s = perthMap(paris).below(a.p, .32);
        bool above = s.supports() && s.gap(prev) >= foot - .008 && s.gap(a.p) >= .02;
        const V extent = actorRadius();
        double vertical = extent.y;
        if (s.kind == Site::Pool && s.gap(a.p) <= max(vertical, -lowerPoint(a.q, c.arm).y)) {
            // These are shallow, elevated basins. The river immersion sequence
            // is tied to y=0 and would put the camera beneath the terrain.
            landing = max(0., -a.v.y);
            hit("Chute dans un bassin");
            thrust.fill(0);
            bodyTorque = V(0);
            force = amps = 0;
            return true;
        }
        // An edge can touch the hull on exactly the same tick as a skid.
        // Never allow a landing through that edge, even if the centre is supported.
        bool contact = above && s.gap(a.p) <= -lowerPoint(glm::conjugate(s.tilt()) * a.q, c.arm).y + 1.e-7 &&
                       glm::dot(a.v, s.normal) <= .001;
        Surface impact;
        if (perthMap(paris).intersects(prev, a.p, extent, above ? &s : nullptr, &impact)) {
            if (contact)
                landing = max(0., -a.v.y);
            auto reason = contact && approach(s) == Approach::Edge ? "Appui insuffisant" : "Impact urbain";
            if (impact.kind == Site::Pool)
                hit(reason);
            else
                solidHit(reason, impact.normal);
            return true;
        }
        if (!contact)
            return false;
        landing = max(0., -a.v.y);
        switch (approach(s)) {
        case Approach::Ready:
            settle(s);
            break;
        case Approach::Speed:
            solidHit("Atterrissage brutal", s.normal);
            break;
        case Approach::Attitude:
            solidHit("Attitude instable", s.normal);
            break;
        default:
            solidHit("Appui insuffisant", s.normal);
            break;
        }
        return true;
    }
    double sportSpeed() const { return 21. + .5 * (c.speed - 9.); }
    double ceiling() const { return perth ? perthCeiling : 720.; }
    CityEdge cityEdge() const {
        if (paris)
            return parisBoundary(a.p);
        V delta = a.p - chartCenter();
        delta.y = 0;
        return {delta, chartRadius() - horiz(delta)};
    }
    double edgeDistance() const {
        return perth ? cityEdge().gap : 920. - max(abs(a.p.x), abs(a.p.z + 100.));
    }
    static double edgeSpeed(double gap) {
        constexpr double deceleration = 7.; // m/s²
        return sqrt(2. * deceleration * max(0., gap));
    }
    // Only the outward component is restricted. Allow immediate return and
    // tangential flight, including when both a wall and the ceiling are close.
    void limitMotion(V &velocity, bool project) {
        if (!unlimited)
            return;
        auto brake = [&](V normal, double gap) {
            double outward = glm::dot(velocity, normal);
            if (outward > 0)
                velocity -= normal * max(0., outward - edgeSpeed(gap));
            if (project && gap < 0)
                a.p += normal * gap;
        };
        brake(up, ceiling() - a.p.y);
        if (perth) {
            auto edge = cityEdge();
            double radius = horiz(edge.outward);
            if (radius > 0.)
                brake(edge.outward / radius, edge.gap);
        } else {
            brake({a.p.x < 0 ? -1. : 1., 0, 0}, 920. - abs(a.p.x));
            brake({0, 0, a.p.z < -100 ? -1. : 1.}, 920. - abs(a.p.z + 100.));
        }
    }
    // A circular stick limit keeps diagonal commands on the same speed curve.
    // On release, brake first. Capture the stopping point for station keeping
    // only once the remaining drift is small.
    V sportVelocity(Sticks u, V forward, V side) {
        V input = u.pitch * forward + u.roll * side;
        double amount = horiz(input);
        if (amount > .008) {
            // A key release decays over several frames. Keep braking until
            // the drone is slow enough for the GPS controller to take over.
            if (mode == GPS) {
                captureStop = horiz(a.v) > c.speed * amount + .5;
                anchor.x = a.p.x + .33 * a.v.x;
                anchor.z = a.p.z + .33 * a.v.z;
                return c.speed * input;
            }
            captureStop = true;
            return sportSpeed() * input / max(1., amount);
        }
        if (captureStop) {
            if (horiz(a.v) > .6)
                return V(0);
            anchor.x = a.p.x + .25 * a.v.x;
            anchor.z = a.p.z + .25 * a.v.z;
            captureStop = false;
        }
        V hold = anchor - a.p;
        hold.y = 0;
        return hold * min(1.75, 4. / max(.001, horiz(hold)));
    }
    // For pads and water intersect the actual wash axis. For terrain and
    // city meshes use the local surface under each hub, never the camera.
    double rotorGround(V hub, V top) const {
        if (top.y <= 0.)
            return 1.;
        double gain = acro_air::groundGain(hub.y, top.y);
        auto platform = [&](V p) {
            double gap = hub.y - p.y;
            if (gap >= 0. && gap < acro_air::range * top.y && horiz(hub - top * (gap / top.y) - p) <= pad)
                gain = max(gain, acro_air::groundGain(gap, top.y));
        };
        if (perth) {
            platform(port());
            const auto s = perthMap(paris).below(hub, acro_air::range);
            if (s)
                gain = max(gain, acro_air::groundGain(s.gap(hub), glm::dot(top, s.normal)));
        } else {
            platform(start);
            platform(finish);
            const double terrain = height(hub.x, hub.z);
            if (terrain > 0.)
                gain = max(gain, acro_air::groundGain(hub.y - terrain, top.y));
        }
        return gain;
    }
    bool freeAcroScope() const { return freeFly && unlimited && !rush.active; }
    const Params &acroParams() const { return launchAcro && freeAcroScope() ? *launchAcro : c; }
    const Params &controller() const { return mode == ACRO ? acroParams() : c; }
    bool acroAirActive() const { return mode == ACRO && freeAcroScope() && acroParams().acroAero; }
    AcroProfile pilotProfile(AcroProfile user) const {
        return freeAcroScope() ? acroParams().controls(user) : user;
    }
    void dynamics(Sticks u, double dt) {
        const auto &ctrl = controller();
        const double weight = c.totalMass() * gravity;
        V f = flatForward(a.q), r = glm::cross(f, up);
        V top = a.q * up;
        double cosTilt = clamp(top.y, mode == SPORT ? .25 : .45, 1.);
        V desiredRate(0);
        double collective = weight;
        wind = rush.active ? V(0) : env.wind(a.p, t, perth);
        V air = glm::conjugate(a.q) * (a.v - wind);
        V aero = acro_air::baseline(air, c.drag);
        V sportUp = up;
        // A switch back to GPS at speed must stop ahead, not retrace the
        // braking distance to the position where the pilot pressed the key.
        bool sportControl = mode == SPORT || (mode == GPS && captureStop);
        if (altitudeHold(mode)) {
            double vz = u.gas * (u.gas >= 0 ? 4. : 3.);
            if (mode == SPORT) {
                // Keep L2 (-.255) at landing speed. Full stick commands +12 / -8 m/s.
                double g = clamp(u.gas, -1., 1.);
                vz = g * (g >= 0 ? 6. + 6. * g : 3. + 5. * g * g);
            }
            if (abs(u.gas) > .003) {
                anchor.y = a.p.y + a.v.y * .19;
                captureHeight = mode == SPORT;
            } else if (captureHeight) {
                vz = 0;
                anchor.y = a.p.y + a.v.y * .19;
                captureHeight = abs(a.v.y) > .5;
            } else
                vz = clamp(2.3 * (anchor.y - a.p.y), -2.7, 2.7);
            if (unlimited) {
                anchor.y = min(anchor.y, ceiling());
                vz = min(vz, edgeSpeed(ceiling() - a.p.y));
            }
            double e = vz - a.v.y;
            // Do not store a large height correction during a full-stick reversal.
            if (mode == SPORT && abs(e) > 1.)
                altI = 0;
            else
                altI = clamp(altI + e * dt, -1.5, 1.5);
            double lift =
                c.totalMass() * clamp(gravity + 5. * e + 1.6 * altI, mode == SPORT ? -24. : 0., 26.);
            collective = lift / cosTilt;
            if (sportControl) {
                V target = sportVelocity(u, f, r);
                limitMotion(target, false);
                V acceleration = (target - a.v) * 3.25;
                acceleration.y = 0;
                double amount = horiz(acceleration);
                if (amount > 13.)
                    acceleration *= 13. / amount;
                // Compensate body drag with the same four motors and battery.
                // Limit the tilt command while leaving thrust saturation to the mixer.
                V demand = c.totalMass() * acceleration + lift * up - a.q * aero;
                collective = max(0., demand.y) / cosTilt;
                // A steeper dive keeps forward authority when vertical thrust falls.
                double tiltLimit = 1.62 + (mode == SPORT ? 1.6 * sm(0., 6., -vz) : 0.);
                demand.y = max({weight * .4, demand.y, horiz(demand) / tiltLimit});
                // On climb release, avoid a large pitch/yaw correction that forces
                // the motor mixer to add thrust while the collective is at idle.
                if (mode == SPORT)
                    demand.y = max(demand.y, 2. * weight * sm(2., 6., a.v.y - max(0., vz)));
                sportUp = glm::normalize(demand);
            }
        } else {
            double peak = 4 * ctrl.maxN * sq(volts / 22.2);
            bool raw = mode == ACRO ? acro.raw(c.raw) : c.raw;
            collective = raw         ? peak * sq(.5 + .5 * u.gas)
                         : u.gas < 0 ? weight * sq(1 + u.gas)
                                     : weight + (peak - weight) * (.46 * u.gas + .54 * sq(u.gas));
        }
        if (mode == ACRO)
            desiredRate = acro.command(u, ctrl.rates);
        else {
            V targetUp;
            if (sportControl)
                targetUp = sportUp;
            else if (mode == GPS) {
                V vel = c.speed * (u.pitch * f + u.roll * r);
                if (horiz(vel) > .03) {
                    anchor.x = a.p.x + .33 * a.v.x;
                    anchor.z = a.p.z + .33 * a.v.z;
                } else {
                    vel = 1.75 * (anchor - a.p);
                    vel.y = 0;
                    if (horiz(vel) > 5)
                        vel *= 5 / horiz(vel);
                }
                limitMotion(vel, false);
                V acc = (vel - a.v) * 2.65;
                acc.y = 0;
                if (horiz(acc) > 6.7)
                    acc *= 6.7 / horiz(acc);
                targetUp = glm::normalize(up * gravity + acc);
            } else
                targetUp = glm::normalize(up + (f * u.pitch + r * u.roll) * (mode == ALT ? .7 : 1.04));
            V err = glm::conjugate(a.q) * glm::cross(top, targetUp);
            desiredRate = err * 8.6;
            if (sportControl) {
                // Keep the nose on heading while banking. A pure body pitch
                // rate also turns the heading when flying sideways.
                V vertical = glm::conjugate(a.q) * up;
                desiredRate = err * 10.2;
                if (vertical.y > .25)
                    desiredRate.y = -desiredRate.x * vertical.x / vertical.y;
                desiredRate -= vertical * (u.yaw * 3.15 * c.rates);
            } else
                desiredRate.y = -u.yaw * (mode == GPS ? 1.98 : 3.26) * c.rates;
        }
        const bool acroAir = acroAirActive();
        const bool rateControl = acroAir && ctrl.acroPid;
        const bool drive = rateControl && ctrl.acroDrive;
        const bool dynamicWake = drive && ctrl.acroLift && ctrl.acroWash;
        const bool coupled = drive && ctrl.acroLift && ctrl.acroRoll;
        const double rollHold = coupled ? acro_drive::rollWeight(desiredRate, w) : 0.;
        rollBrake = coupled ? acro_drive::brakingWeight(rollBrake, rollHold, desiredRate, dt) : 0.;
        if (drive)
            aero.y = acro_drive::drag(air.y, c.drag.y);
        V error = desiredRate - w;
        V deriv = (w - filtered) / ((rateControl ? .002 : .014) + dt);
        filtered += deriv * dt;
        V potential = glm::clamp(integ + error * dt, V(-.6), V(.6));
        const V proportionalIntegral = ctrl.kp * error + ctrl.ki * potential;
        V tau;
        double peak = ctrl.maxN * sq(volts / 22.2), floorN = .043;
        if (rateControl) {
            // TII rate tracking, axes pitch/yaw/roll. Derivative on the gyro, not the setpoint.
            // Scale down for nonstandard inertias or motors faster than our racing preset.
            constexpr V piGain{10., 6., 10.}, dGain{12.5, 12., 12.5};
            const V response = glm::min(V(1.), c.inertia / (Params{}.inertia * .87)) *
                               min(1., ctrl.motorTau / (.79 * Params{}.motorTau));
            tau = response * (piGain * proportionalIntegral - dGain * ctrl.kd * deriv);
            if (rollBrake > 0.) {
                // Add only P and filtered gyro D. Keep the existing integrator,
                // desaturation and the pilot's full yaw and pitch commands.
                const V pd = piGain * ctrl.kp * error;
                const V damping = dGain * ctrl.kd * deriv;
                tau.y += response.y * rollHold * (acro_drive::yawP * pd.y - acro_drive::yawD * damping.y);
                const double hold = rollBrake * (1. - sm(.10, .60, abs(desiredRate.x)));
                tau.x += response.x * hold * acro_drive::pitchHold * (pd.x - damping.x);
            }
            // Retain mixer authority for yaw while rolling or pitching hard.
            const double limit = .90 * 2. * (peak - floorN) * c.arm;
            tau.z = clamp(tau.z, -limit, limit);
            tau.x = clamp(tau.x, -limit, limit);
        } else
            tau = proportionalIntegral - ctrl.kd * deriv;
        // Mixage en X. Ordre avant gauche, avant droit, arrière droit, arrière gauche.
        constexpr int X[] = {-1, 1, 1, -1}, Z[] = {-1, -1, 1, 1};
        double delta[4], scale, base;
        auto mix = [&] {
            for (int i = 0; i < 4; i++)
                delta[i] =
                    (-Z[i] * tau.x / c.arm + X[i] * tau.z / c.arm + X[i] * Z[i] * tau.y / c.kYaw) * .25;
            double lo = *std::min_element(delta, delta + 4), hi = *std::max_element(delta, delta + 4);
            scale = min(1., (peak - floorN) / max(1e-8, hi - lo));
            base = clamp(collective * .25, floorN - lo * scale, max(floorN - lo * scale, peak - hi * scale));
        };
        mix();
        const double hoverRpm = acroAir ? c.maxRPM * sqrt(weight / (4. * ctrl.maxN)) : 0.;
        if (rateControl) {
            // Predict only the yaw from unequal rotor drag in translation. Keep yaw damping.
            // Apply the correction through the same bounded mixer, never to the state.
            std::array<double, 4> demand;
            for (int i = 0; i < 4; ++i)
                demand[i] = c.maxRPM * sqrt(clamp(base + delta[i] * scale, 0., peak) / ctrl.maxN);
            const double twist = acro_air::planar(air, V(0), c.arm, c.drag, demand, hoverRpm).moment.y;
            const double reserve = .20 * 2. * (peak - floorN) * c.kYaw;
            double correction = .5 * twist;
            if (rollHold > 0.) {
                // Reduce the steady feed-forward once the motors catch up.
                // During reversal the old RPM imbalance can have the opposite sign.
                const double actual = acro_air::planar(air, V(0), c.arm, c.drag, rpm, hoverRpm).moment.y;
                correction -= rollHold * acro_drive::rotorFeedback * actual;
            }
            tau.y -= clamp(correction, -reserve, reserve);
            mix();
        }
        if (scale > .999 && abs(base - collective * .25) < .08)
            integ = potential;
        const double targetWake = acro_drive::wakeTarget(air.y, horiz(air));
        wakeMemory = dynamicWake ? acro_drive::wakeStep(wakeMemory, targetWake, dt) : 0.;
        propwash = dynamicWake ? wakeMemory : targetWake;
        const double meanLoss = dynamicWake ? acro_drive::wakeLoss : .105;
        double ge = 1.;
        if (!acroAir) {
            double surface = 0;
            if (perth)
                surface = groundBelow(2.5).point.y;
            else
                for (V p : {start, finish})
                    if (horiz(p - a.p) < pad)
                        surface = p.y;
            ge = 1 + .13 * exp(-max(0., a.p.y - surface) / .19);
        }
        std::array<double, 4> goals{};
        if (battery() > 0.)
            for (int i = 0; i < 4; ++i)
                goals[i] = c.maxRPM * sqrt(clamp(base + delta[i] * scale, 0., peak) / ctrl.maxN);
        acro_drive::advance(rpm, goals, dt, ctrl.motorTau, drive);
        double power = 6.;
        force = 0;
        bodyTorque = V(0);
        a.rpm = 0;
        for (int i = 0; i < 4; i++) {
            double spin = rpm[i] / c.maxRPM;
            double wake =
                1 - propwash * (meanLoss + .065 * sin(64 * t + 2.45 * i) + .055 * cos(79 * t - 1.6 * i));
            if (acroAir)
                ge = rotorGround(a.p + a.q * (acro_air::hub(i, c.arm) + .02 * up), top);
            double load = ctrl.maxN * sq(spin);
            if (drive)
                load = acro_drive::thrust(load, air + glm::cross(w, acro_air::hub(i, c.arm)), ctrl.acroLift);
            double n = load * health[i] * ge * wake;
            n *= 1. + (1. - health[i]) * .09 * sin(2 * pi * (31 + i * 3) * t);
            thrust[i] = n;
            a.rpm += .25 * rpm[i];
            force += n;
            bodyTorque += V(-Z[i] * c.arm, X[i] * Z[i] * c.kYaw, X[i] * c.arm) * n;
            power += 537 * spin * spin * spin;
        }
        if (acroAir) {
            const auto load = acro_air::planar(air, w, c.arm, c.drag, rpm, hoverRpm);
            aero.x = load.force.x;
            aero.z = load.force.z;
            bodyTorque += load.moment;
        }
        amps = power / max(15., volts);
        if (!unlimited) {
            double s = battery(), ocv = 19.75 + 2.32 * sqrt(s) + 2.05 * s + 1.08 * pow(s, 9);
            double cooling = (1.45 + .13 * glm::length(air)) * (temperature - c.ambient);
            temperature += (amps * amps * resistance() - cooling) * dt / (950 * c.pack);
            volts += (max(15., ocv - resistance() * amps) - volts) * (1 - exp(-dt / .041));
        }
        // Keep the equivalent draw for Blackbox, even on a constant supply.
        mah += amps * dt / 3.6;
        V angularAcc =
            (bodyTorque - glm::cross(w, c.inertia * w) - .0018 * w - .00053 * glm::abs(w) * w) / c.inertia;
        w += dt * angularAcc;
        double wr = glm::length(w);
        if (wr > 1e-12)
            a.q = glm::normalize(a.q * glm::angleAxis(wr * dt, w / wr));
        V acc = a.q * (aero + up * force) / c.totalMass() - up * gravity;
        a.p += a.v * dt + .5 * acc * dt * dt;
        a.v += dt * acc;
    }
    paris_walk::Aircraft streetDrone() const {
        return {F(a.p), F(a.v), perth && started && !grounded && !crashed, rush.active};
    }
    ActorHit actorAt(V point, V radius, double seconds) const {
        if (paris) {
            auto sail = cabaret::contact(point, radius, seconds);
            if (sail.cause)
                return sail;
            auto cabin = funicular::contact(point, radius, seconds);
            if (cabin.cause)
                return cabin;
        }
        if (perth) {
            auto car = vehicleAt(point, radius, seconds, paris);
            if (car.cause)
                return car;
        }
        const F2 sky = worldForecast(paris, !perth, actorWeather, seconds);
        if (perth) {
            const int weather = paris ? (sky.x > .33f ? 1 : sky.y > .33f ? 2 : 0) : int(sky.x > .43f);
            auto person = streetContact(point, radius, seconds, paris, liveTraffic, rush.inGallery(),
                                        weather, liveWaterfront, streetDrone(), actorLight, actorWeather == 3);
            if (person.cause)
                return person;
        }
        return !paris && liveWaterfront ? waterContact(point, radius, seconds, !perth, sky.x) : ActorHit{};
    }
    V actorRadius() const {
        double rim = max(hull, c.arm * sqrt(2.) + .063);
        double y = (a.q * up).y;
        return {rim, sqrt(sq(foot * y) + sq(rim) * max(0., 1. - y * y)), rim};
    }
    bool actorContact(V prev, double dt) {
        if (!perth && !liveWaterfront)
            return false;
        // Normally one query per 480 Hz tick. Subdivide long movements in
        // both space and time so a fast pass can't skip a thin obstacle.
        V radius = actorRadius();
        const int steps = int(clamp(ceil(glm::distance(prev, a.p) / .075), 1., 1024.));
        for (int i = 1; i <= steps; ++i) {
            double u = double(i) / steps;
            V p = i == steps ? a.p : glm::mix(prev, a.p, u);
            auto hit = actorAt(p, radius, max(0., streetTime() - (1. - u) * dt));
            if (hit.cause) {
                a.p = p;
                grounded = false;
                resting = Site::None;
                solidHit(hit.cause, hit.normal, hit.velocity);
                return true;
            }
        }
        return false;
    }
    void contact(V prev, double dt = step) {
        if (unlimited)
            limitMotion(a.v, true);
        else if (edgeDistance() < 0 || a.p.y > ceiling()) {
            hit(!perth  ? "Limite de la vallée"
                : paris ? "Limite du secteur de Paris"
                        : "Limite du secteur de Perth");
            return;
        }
        if (actorContact(prev, dt))
            return;
        if (!perth && cabinContact(a.p)) {
            solidHit("Station lacustre", cabinNormal(prev, a.p));
            return;
        }
        bool onPad = false;
        for (int i = 0; i < (perth ? 1 : 2); ++i) {
            V p = perth ? port() : i == 0 ? start : finish;
            if (horiz(a.p - p) > pad + hull * .45)
                continue;
            if (a.p.y - foot <= p.y && a.p.y >= p.y - 1.05) {
                onPad = true;
                landing = max(0., -a.v.y);
                if (prev.y < p.y + foot - .009 || landing > 1.65 || horiz(a.v) > 2.25 ||
                    (a.q * up).y < .874) {
                    V normal = prev.y >= p.y + foot - .009 ? up
                               : prev.y < p.y - 1.05       ? -up
                                                           : V(a.p.x - p.x, 0, a.p.z - p.z);
                    solidHit("Impact sur la plateforme", normal);
                    return;
                }
                settle({Site::Pad, p, up});
                if ((perth && beacon == totalBeacons) || (p.z < 0 && !freeFly && passed == 3))
                    done = true;
            } else if (a.p.y < p.y - 1.05 && horiz(a.p - p) > pad - .6) {
                solidHit("Ponton", {a.p.x - p.x, 0, a.p.z - p.z});
                return;
            }
        }
        if (onPad)
            return;
        if (perth) {
            if (cityContact(prev))
                return;
            if (!rush.active && beacon < totalBeacons && glm::length(a.p - waypoint(beacon)) < 2.35)
                ++beacon;
        }
        double ground = perth ? -1. : height(a.p.x, a.p.z);
        if (ground < 0 && a.p.y < .31) {
            double contactY = -lowerPoint(a.q, c.arm).y;
            if (a.p.y <= contactY) {
                if (prev.y > contactY)
                    a.p = glm::mix(prev, a.p, sat((prev.y - contactY) / (prev.y - a.p.y)));
                landing = max(0., -a.v.y);
                waterRpm = a.rpm;
                hit("Amerrissage");
                thrust.fill(0);
                bodyTorque = V(0);
                force = amps = 0;
                return;
            }
        }
        if (perth)
            return;
        if (a.p.y <= ground + foot) {
            constexpr double h = .05;
            double x = a.p.x, z = a.p.z;
            solidHit("Relief",
                     {height(x - h, z) - height(x + h, z), 2 * h, height(x, z - h) - height(x, z + h)});
            return;
        }
        if (abs(a.p.x) > 17 || a.p.z > 7 || a.p.z < -389) {
            for (auto idx : nearby(a.p)) {
                const auto &tr = trees()[idx];
                if (abs(a.p.x - tr.p.x) > tr.r + hull || abs(a.p.z - tr.p.z) > tr.r + hull)
                    continue;
                double y = (a.p.y - tr.p.y) / tr.h;
                if (y >= 0 && y <= 1 && horiz(a.p - V(tr.p)) < hull + tr.r * (1 - y)) {
                    V radial = a.p - V(tr.p);
                    radial.y = horiz(radial) * tr.r / tr.h;
                    solidHit("Sapin", radial);
                    return;
                }
            }
        }
        for (int i = 0; i < 3; i++) {
            V d = a.p - gate[i];
            if (abs(d.z) > .65)
                continue;
            double radial = std::hypot(d.x, d.y);
            if (sq(radial - hoop) + sq(d.z) < sq(tube + hull)) {
                solidHit("Contact avec un anneau", d - V(d.x, d.y, 0) * (hoop / radial));
                return;
            }
            if (d.y < -hoop && horiz(d) < .34) {
                solidHit("Mât de balise", {d.x, 0, d.z});
                return;
            }
            if ((!freeFly || countFreeGates) && i == passed && prev.z > gate[i].z && a.p.z <= gate[i].z) {
                V cross = prev + (a.p - prev) * ((prev.z - gate[i].z) / (prev.z - a.p.z)) - gate[i];
                double r = glm::length(cross);
                if (r < hoop - tube - hull) {
                    ++passed;
                    accuracy += sat(1 - sq(r / (hoop - tube - hull)));
                }
            }
        }
    }
    // Keep the samples bracketing each timing plane as well as the usual
    // 30 Hz Blackbox track. A close pass through the rim needs both poses.
    bool gateSample() const {
        if (!rush.active || rush.complete())
            return false;
        const auto &track = rush.route();
        const int mark = rush.nextMark();
        const double remaining = glm::dot(track.mark(mark) - a.p, track.markNormal(mark));
        const double speed = glm::dot(a.v, track.markNormal(mark));
        const double last = track.circuit() ? rush.lastMark : rush.last;
        return (last >= 0. && flying - last <= step) ||
               (speed > 0. && remaining > 0. && remaining <= (speed + .10) * step);
    }
    void tick(Sticks u, double dt = step) {
        if (done || crashed || drillMiss)
            return;
        t += dt;
        if (grounded) {
            if (u.gas <= .075) {
                if (continuousTraffic || perth || liveWaterfront) {
                    streetOffset += dt;
                    actorContact(a.p, dt);
                }
                return;
            }
            grounded = false;
            resting = Site::None;
            started = true;
            anchor = a.p;
            anchor.y += .16;
            for (double &n : rpm)
                n = c.maxRPM * sqrt(c.totalMass() * gravity / (4 * controller().maxN));
        }
        V before = a.p;
        flying += dt;
        dynamics(u, dt);
        contact(before, dt);
        if (paris && !departure && !rush.active && iena.clearedAt < 0.) {
            if (mode == GPS && !crashed && !grounded) {
                if (!iena.braked) {
                    iena.lifted |= a.p.y >= 1.95;
                    iena.steady = iena.lifted && glm::dot(a.v, a.v) < .36 ? iena.steady + dt : 0.;
                    iena.braked = iena.steady >= .55;
                }
                iena.sample(before, a.p, flying);
            } else {
                iena.entrance = 0;
                iena.steady = 0.;
            }
        }
        if (rush.active && !crashed) {
            const char *miss = grounded ? (rush.inGallery() ? "Posé dans la galerie" : "Atterrissage avant l’arrivée")
                                        : rush.advance(before, a.p, flying, dt);
            if (miss) {
                cause = miss;
                drillMiss = true;
            }
            done = rush.complete();
        }
        maxSpeed = max(maxSpeed, glm::length(a.v));
        maxHeight = max(maxHeight, a.p.y);
        dist += glm::length(a.p - before);
    }
};
} // namespace ik
