#pragma once
#include "mystery_catalog.hpp"
#include "blue_hour.hpp"
#include <bit>

namespace ik::mystery {
inline constexpr double hold = 2.;
inline void aim(const Flight &f, int id, F &eye, F &dir, F &vertical, float &fov) {
    const auto &p = places.at(id);
    const V delta = p.target - p.eye;
    eye = F(f.a.p);
    dir = F(glm::normalize(horiz(delta) * Flight::flatForward(f.a.q) + delta.y * up));
    const F top = F(f.a.q * up);
    vertical = glm::normalize(top - glm::dot(top, dir) * dir);
    fov = p.fov;
}

struct Score {
    int composition = 0, angle = 0, stability = 0, visibility = 0, horizon = 0;
    int total() const { return composition + angle + stability + visibility + horizon; }
};

namespace detail {
// The target is often inside a building. Place five probes just in front of
// the photographed surface rather than treating the facade itself as a wall.
// Depth was sampled at the centre and at four offsets in the reference image.
inline int clearSamples(V eye, V origin, V subject, double face) {
    const V delta = subject - origin;
    const V right = glm::normalize(glm::cross(delta, up));
    const V vertical = glm::normalize(glm::cross(right, delta));
    const double extent = glm::length(delta) * .085;
    std::array<blue::Sight, 5> rays{};
    Bounds bounds;
    bounds.add(F(eye));
    int n = 0;
    for (V axis : {V(0.), right, -right, vertical, -vertical}) {
        const V at = origin + face * (delta + extent * axis);
        bounds.add(F(at));
        rays[n++] = {eye, at - eye};
    }
    const auto &city = perthMap(true);
    int visible = 31;
    auto candidates = [&](const Bounds &cell) {
        int mask = 0;
        if (bounds.overlaps(cell))
            for (int j = 0; j < 5; ++j)
                if ((visible & (1 << j)) && rays[j].crosses(cell))
                    mask |= 1 << j;
        return mask;
    };
    auto trace = [&](int mask, std::span<const QuayVertex> vertices) {
        for (int j = 0; j < 5; ++j)
            if ((mask & (1 << j)) && rays[j].blocked(vertices))
                visible &= ~(1 << j);
    };
    for (const auto &cell : city.cells)
        if (const int mask = candidates(cell))
            trace(mask, {city.vertices.data() + cell.first, cell.levels.back()});
    // Resolve each intersecting stream block once for the whole bundle.
    for (unsigned i = 0; i < city.metro.blocks.size() && (visible & 1); ++i)
        if (const int mask = candidates(city.metro.blocks[i]))
            trace(mask, city.metro.load(i));
    // The central subject must be present. Four clear corners are insufficient.
    return (visible & 1) ? std::popcount(unsigned(visible)) : 0;
}
inline int clearSamples(V eye, const Place &p) {
    return clearSamples(eye, p.eye, p.target, p.face);
}

// From the opposite pavement, sight the arch itself rather than a point
// 56 m behind it. Once through the arch, look down the aisle. Keep the
// corridor narrow so an adjacent shop or a rooftop cannot count.
struct Approach {
    double gap;     // remaining distance to a valid camera zone
    V waypoint;     // heading cue, never used for scoring
    V subject;
    bool entrance;
};
inline Approach approach(const Place &place, V eye) {
    const double radius = std::max(12., 1.5 * place.radius);
    Approach result{std::max(0., glm::distance(eye, place.eye) - radius), place.eye, place.target, false};
    if (!place.portal || result.gap == 0.)
        return result;
    const V door = *place.portal;
    const V axis = glm::normalize(place.eye - door);
    const double along = glm::dot(eye - door, axis);
    const double length = glm::distance(door, place.eye);
    const double lateral = glm::length((eye - door) - along * axis);
    // Compare both parts even before crossing the threshold. This avoids
    // jumping from the street width to the aisle width on the approach.
    auto gap = [&](double low, double high, double width) {
        const double end = along - std::clamp(along, low, high);
        const double side = std::max(0., lateral - width);
        return std::max(std::hypot(end, side), std::abs(eye.y - door.y) - 4.);
    };
    const double street = gap(-14., 0., 7.), aisle = gap(0., length, 3.5);
    if (std::min(street, aisle) >= result.gap)
        return result;
    result.gap = std::min(street, aisle);
    result.waypoint = door + axis * (street <= aisle ? -5. : std::clamp(along, 0., length));
    result.entrance = result.gap == 0.;
    const double focus = std::min(std::max(0., 2. * (along + 3.)), along + 10.);
    result.subject = door + axis * std::min(length, focus);
    return result;
}
} // namespace detail

struct Mission {
    int id = 0, level = 0, hints = 0;
    bool active = false, inZone = false, framed = false, still = false, entrance = false;
    double stable = 0., turn = 0., zoneDistance = 0.;
    static constexpr double range = 100.;
    double gap = range;
    V waypoint{};
    bool proximityVisible() const { return inZone || (effectiveLevel() < 2 && gap < range); }
    double proximity() const { return inZone ? 1. : std::clamp(1. - gap / range, 0., 1.); }
    F2 offset{0};
    Score score;
    int effectiveLevel() const { return level - hints; }
    void start(int index, int difficulty) {
        if (size_t(index) >= places.size() || difficulty < 0 || difficulty > 2)
            throw std::invalid_argument("Paris Mystère");
        *this = {};
        id = index;
        level = difficulty;
        active = true;
    }
    bool hint() {
        if (!active || effectiveLevel() <= 0)
            return false;
        ++hints;
        return true;
    }
    // The shutter is always available in flight. This predicate only determines
    // whether the saved photo earns a discovery and a score in the journal.
    bool ready() const {
        return active && inZone && framed && score.visibility > 0;
    }
    const char *tip() const {
        if (!inZone)
            return effectiveLevel() ? tr("Trouve le point de vue", "Find the viewpoint")
                                    : tr("Rejoins la zone photo", "Fly into the photo zone");
        if (!framed && std::abs(turn) > .12)
            return turn > 0. ? tr("Pivote à droite", "Turn right") : tr("Pivote à gauche", "Turn left");
        if (!framed)
            return offset.y > 0. ? tr("Monte pour recadrer", "Climb to reframe")
                                 : tr("Descends pour recadrer", "Descend to reframe");
        if (!score.visibility)
            return tr("Dégage la vue", "Clear the view");
        return tr("Photo prête", "Ready to shoot");
    }
    void sample(const Flight &f, F eye, F dir, F vertical, float fov, float aspect, bool shutter = false) {
        const double now = f.flying, dt = now - last;
        last = now;
        score = {};
        framed = still = inZone = entrance = false;
        gap = range;
        turn = 0.;
        offset = {};
        if (!active || !f.paris || f.crashed || f.grounded || !(aspect > 0 && fov > 0 && fov < 179) ||
            !(glm::length(glm::cross(dir, vertical)) > .01f)) {
            resetHold();
            return;
        }
        const Place &p = places.at(id);
        const V front = glm::normalize(V(dir)), right = glm::normalize(glm::cross(front, V(vertical)));
        const V top = glm::cross(right, front);
        const auto cue = detail::approach(p, V(eye));
        gap = cue.gap;
        waypoint = cue.waypoint;
        zoneDistance = glm::distance(V(eye), p.eye);
        const double radius = std::max(12., 1.5 * p.radius);
        inZone = gap == 0. && (cue.entrance ? glm::distance(f.a.p, V(eye)) < .1
                                               : glm::distance(f.a.p, p.eye) <= radius);
        entrance = inZone && cue.entrance;
        const V subject = cue.subject;
        const V target = subject - V(eye);
        const V ahead = Flight::flatForward(f.a.q);
        turn = std::atan2(glm::dot(target, glm::cross(ahead, up)), glm::dot(target, ahead));
        const double depth = glm::dot(target, front);
        if (!inZone || !(depth > .1)) {
            resetHold();
            return;
        }
        const double scale = depth * std::tan(.5 * glm::radians(double(fov)));
        offset = F2(glm::dot(target, right) / (scale * aspect), glm::dot(target, top) / scale);
        const double error = glm::length(offset * F2(aspect, 1.f));
        framed = std::abs(offset.x) <= 1.f && std::abs(offset.y) <= 1.f;
        const double motion = std::max(glm::length(f.a.v) / blue::maxSpeed, glm::length(f.w) / blue::maxSpin);
        still = motion <= 1.;
        if (!framed) {
            resetHold();
            return;
        }
        // Limit geometry checks during motion. Always verify the actual shutter pose.
        const float moved = glm::distance(lastEye, eye);
        if (shutter || lastEntrance != entrance || dt < 0. || checked < 0. ||
            (now - checked >= .1 && moved > .05f)) {
            clear = entrance ? detail::clearSamples(V(eye), V(eye), subject, 1.)
                             : detail::clearSamples(V(eye), p);
            lastEntrance = entrance;
            checked = now;
            lastEye = eye;
        }
        score.visibility = 3 * clear;
        if (!clear) {
            resetHold();
            return;
        }
        score.composition = points(30, 1. - std::max(0., error - .03) / 1.25);
        // Difference from the intended viewpoint includes both the viewing
        // angle and backing away along the same axis.
        // The original postcard still earns all 25 viewpoint points.
        score.angle = points(25, p.portal ? radius / (radius + zoneDistance) : 1. - zoneDistance / radius);
        const double roll = glm::degrees(std::abs(std::atan2(right.y, top.y)));
        score.horizon = points(10, 1. - roll / 12.);
        if (!still) {
            resetHold();
        } else if (!tracking || dt < 0. || dt > .5) {
            resetHold();
            tracking = true;
        } else {
            stable += dt;
            quality += std::clamp(1.1 - motion, 0., 1.) * dt;
            if (stable >= hold - 1.e-9) {
                quality *= hold / stable;
                stable = hold;
            }
        }
        score.stability = points(20, quality / hold);
    }

  private:
    double last = -1., checked = -1., quality = 0.;
    F lastEye{0};
    int clear = 0;
    bool tracking = false, lastEntrance = false;
    void resetHold() {
        stable = quality = 0.;
        tracking = false;
    }
    static int points(int weight, double factor) {
        return int(std::lround(weight * std::clamp(factor, 0., 1.)));
    }
};
} // namespace ik::mystery
