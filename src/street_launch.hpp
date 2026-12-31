#pragma once
#include "i18n.hpp"
#include "navigation.hpp"
#include "sim.hpp"
#include <fstream>
#include <numeric>

namespace ik::street_launch {
// Coordinates in the Paris flight frame. Height is above the local supporting
// surface; bearings increase clockwise from north (-Z), in degrees.
struct Request {
    double x = 0., z = 0., height = 5., heading = 0.;
};

enum class Issue { None, Invalid, OffStreet, Outside, Ground, Obstacle, Traffic, Map };

struct Result {
    bool ok = false;
    V position{0};
    int fallback = -1;
    Issue issue = Issue::Invalid;

    const char *reason() const {
        switch (issue) {
        case Issue::None:
            return tr("Départ libre", "Clear for takeoff");
        case Issue::OffStreet:
            return tr("Hors de la voie choisie", "Off the selected street");
        case Issue::Outside:
            return tr("Hors de la zone de vol", "Outside the flight area");
        case Issue::Ground:
            return tr("Sol non praticable", "Unsuitable ground");
        case Issue::Obstacle:
            return tr("Obstacle au décollage", "Obstructed takeoff");
        case Issue::Traffic:
            return tr("Trajectoire occupée", "Moving obstacle");
        case Issue::Map:
            return tr("Carte indisponible", "Map unavailable");
        default:
            return tr("Départ invalide", "Invalid takeoff");
        }
    }
};

inline bool validStreet(int id) {
    return id >= 0 && size_t(id) < nav::places().size() && !nav::places()[id].landmark;
}

// Segments are grouped by street in the packed navigation index.
inline void segments(int id, auto visit) {
    if (!validStreet(id))
        return;
    const auto &edges = nav::detail::atlas().segments;
    auto first = std::lower_bound(edges.begin(), edges.end(), id,
                                  [](const nav::detail::Edge &e, int street) { return e.id < street; });
    for (; first != edges.end() && first->id == id; ++first)
        visit(double(first->a.x), double(first->a.z), double(first->b.x), double(first->b.z));
}

inline Request snap(int id, double x, double z) {
    Request best{0., 0., 0., 0.};
    double distance = std::numeric_limits<double>::infinity();
    segments(id, [&](double ax, double az, double bx, double bz) {
        const double dx = bx - ax, dz = bz - az, length2 = dx * dx + dz * dz;
        if (length2 <= 0.)
            return;
        const double t = std::clamp(((x - ax) * dx + (z - az) * dz) / length2, 0., 1.);
        const double px = ax + t * dx, pz = az + t * dz;
        const double d2 = sq(px - x) + sq(pz - z);
        if (d2 < distance) {
            distance = d2;
            best = {px, pz, 5., std::fmod(360. + glm::degrees(std::atan2(dx, -dz)), 360.)};
        }
    });
    return best;
}

inline Request target(int id) {
    if (!validStreet(id))
        return {0., 0., 0., 0.};
    const auto &place = nav::places()[id];
    return snap(id, place.x, place.z);
}

inline bool nearStreet(int id, Request r) {
    const auto nearest = snap(id, r.x, r.z);
    return nearest.height > 0. && std::hypot(nearest.x - r.x, nearest.z - r.z) <= 6.;
}

namespace detail {
inline bool actorsClear(const Flight &f, V origin) {
    const V radius = f.actorRadius() + V(.12, .10, .12);
    // Launch resets the same clock used by rendering and contact resolution.
    // Screen the initial vertical path at t=0 and the hover for the next second.
    const V delta = f.a.p - origin;
    const int steps = std::max(1, int(std::ceil(std::abs(delta.y) / .20)));
    for (int i = 0; i < steps; ++i)
        if (f.actorAt(origin + delta * (double(i) / steps), radius, 0.).cause)
            return false;
    for (int i = 0; i <= 60; ++i)
        if (f.actorAt(f.a.p, radius, i / 60.).cause)
            return false;
    return true;
}

inline int closestSite(const Flight &f, V at) {
    std::array<int, parisSites.size()> ids{};
    std::iota(ids.begin(), ids.end(), 0);
    std::stable_sort(ids.begin(), ids.end(), [&](int a, int b) {
        return horiz(parisSites[a].probe - at) < horiz(parisSites[b].probe - at);
    });
    Flight pad = f;
    for (int id : ids) {
        try {
            pad.launchParis(id);
        } catch (const std::runtime_error &) {
            continue;
        }
        // A standard pad may sit under a gallery. Verify only the first
        // metre of climb, not the height that failed at the requested spot.
        if (!perthMap(true).intersects(pad.a.p + .3 * up, pad.a.p + 1.2 * up, pad.actorRadius()) &&
            actorsClear(pad, pad.a.p + 1.2 * up))
            return id;
    }
    return -1;
}

inline Issue evaluate(Flight &f, Request r) {
    const auto &map = perthMap(true);
    V probe(r.x, 400., r.z);
    Surface floor;
    // Search below awnings and wires. Never treat a roof as a street or
    // silently start inside a building hidden under a roof.
    for (int layer = 0; layer < 64; ++layer) {
        floor = map.below(probe, 400.);
        if (floor.kind != Site::Obstacle)
            break;
        probe.y = floor.point.y - .005;
    }
    if ((floor.kind != Site::Terrain && floor.kind != Site::Deck) || !floor.supports())
        return Issue::Ground;
    f.a.q = glm::angleAxis(-glm::radians(r.heading), up);
    if (!map.clearToLand(floor, floor.tilt() * f.a.q, f.c.arm))
        return Issue::Ground;
    f.a.p = floor.point + r.height * up;
    const V origin = floor.point + .30 * up;
    const V envelope = f.actorRadius() + V(.16, .10, .16);
    if (map.intersects(origin, f.a.p + up, envelope))
        return Issue::Obstacle;
    f.started = f.unlimited = f.continuousTraffic = true;
    f.grounded = false;
    f.resting = Site::None;
    f.select(GPS);
    f.a.rpm = f.c.maxRPM * std::sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    if (!actorsClear(f, origin))
        return Issue::Traffic;
    return Issue::None;
}

inline Result prepare(Flight &flight, int id, Request r, bool named, bool findPad = true) {
    Result out;
    if (!std::isfinite(r.x) || !std::isfinite(r.z) || !std::isfinite(r.height) || !std::isfinite(r.heading) ||
        r.heading < 0. || r.heading >= 360. || r.height < 2. || r.height > 30.)
        return out;
    const V at(r.x, 0., r.z);
    Flight f = flight;
    f.reset();
    f.actorLight = flight.actorLight;
    f.actorWeather = flight.actorWeather;
    f.liveTraffic = !flight.paris || flight.liveTraffic;
    try {
        f.launchParis(0);
        if (findPad)
            out.fallback = closestSite(f, at);
        if (parisBoundary(at).gap < 1.) {
            out.issue = Issue::Outside;
            return out;
        }
        if (!(named ? nearStreet(id, r) : nav::nearest(r.x, r.z, 6.) >= 0)) {
            out.issue = Issue::OffStreet;
            return out;
        }
        out.issue = evaluate(f, r);
        if (out.issue != Issue::None)
            return out;
    } catch (const std::runtime_error &) {
        out.issue = Issue::Map;
        return out;
    }
    out.position = f.a.p;
    out.ok = true;
    f.departure = out.fallback >= 0 ? unsigned(out.fallback) : 0;
    flight = std::move(f);
    return out;
}
} // namespace detail

inline Result launch(Flight &flight, int id, Request r) {
    return detail::prepare(flight, id, r, true);
}
inline Result launch(Flight &flight, Request r) {
    return detail::prepare(flight, -1, r, false);
}
// Candidates never start a flight. Avoid looking up a second fallback for
// each rejected point. The chosen proposal still goes through inspect()
// before confirmation and launch() in the game.
inline bool available(const Flight &config, int id, Request r) {
    Flight probe = config;
    return detail::prepare(probe, id, r, true, false).ok;
}
inline Result inspect(int id, Request r) {
    Flight probe;
    std::ifstream config("flight.cfg");
    if (config && !probe.c.load(config))
        return {};
    return launch(probe, id, r);
}
inline Result inspect(Request r) {
    Flight probe;
    std::ifstream config("flight.cfg");
    if (config && !probe.c.load(config))
        return {};
    return launch(probe, r);
}
} // namespace ik::street_launch
