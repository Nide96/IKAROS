#pragma once
#include "sim.hpp"
#include "i18n.hpp"
#include <cmath>

namespace ik::blue {
inline constexpr V zone{-35., 150., -522.};
inline constexpr double radius = 45., tolerance = 25., hold = 3.;
inline constexpr double maxSpeed = .55, maxSpin = glm::radians(3.);

// The iron mesh spans y=6.96..336.96, with its feet on the Iéna axes.
// Include the near feet in the framing test: they project lower than the base centre.
inline constexpr V summit = eiffel + 330. * up;
inline constexpr double footSpan = 62.69;
inline constexpr std::array<V, 5> silhouette{{eiffel - footSpan * acrossIena - footSpan * upstream,
                                              eiffel - footSpan * acrossIena + footSpan * upstream,
                                              eiffel + footSpan * acrossIena - footSpan * upstream,
                                              eiffel + footSpan * acrossIena + footSpan * upstream, summit}};

struct Score {
    int composition = 0, stability = 0, distance = 0, horizon = 0, visibility = 0;
    int total() const { return composition + stability + distance + horizon + visibility; }
};

// A segment through the static Paris mesh. Avoid long collision sweeps, which
// would evict the current flight's contact neighbourhood on every probe.
struct Sight {
    V a, d;
    bool crosses(const Bounds &box) const {
        double enter = 0., exit = 1.;
        for (int i = 0; i < 3; ++i) {
            if (std::abs(d[i]) < 1.e-9) {
                if (a[i] < box.lo[i] || a[i] > box.hi[i])
                    return false;
                continue;
            }
            const double l = (box.lo[i] - a[i]) / d[i], h = (box.hi[i] - a[i]) / d[i];
            enter = std::max(enter, std::min(l, h));
            exit = std::min(exit, std::max(l, h));
            if (exit < enter)
                return false;
        }
        return true;
    }
    bool blocked(std::span<const QuayVertex> vertices) const {
        // Two-sided Möller-Trumbore. Ignore decorative fountain spray.
        for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
            if (vertices[i].id == 30)
                continue;
            const V origin(vertices[i].p), b = V(vertices[i + 1].p) - origin,
                                           c = V(vertices[i + 2].p) - origin;
            const V p = glm::cross(d, c);
            const double det = glm::dot(b, p);
            if (std::abs(det) < 1.e-10)
                continue;
            const V v = a - origin;
            const double u = glm::dot(v, p) / det;
            if (u < 0. || u > 1.)
                continue;
            const V q = glm::cross(v, b);
            const double w = glm::dot(d, q) / det;
            if (w < 0. || u + w > 1.)
                continue;
            const double t = glm::dot(c, q) / det;
            if (t > 0. && t < 1.)
                return true;
        }
        return false;
    }
    bool blocked() const {
        const auto &city = perthMap(true);
        // Keep only blocks in the envelope of possible shots from this zone.
        // This index is immutable and shared across restarts.
        static const auto blocks = [] {
            Bounds region;
            region.add(F(zone) - F(radius + 2, tolerance + 2, radius + 2));
            region.add(F(zone) + F(radius + 2, tolerance + 2, radius + 2));
            for (auto p : silhouette)
                region.add(F(p));
            const auto &blocks = perthMap(true).metro.blocks;
            std::vector<unsigned> possible;
            for (unsigned i = 0; i < blocks.size(); ++i)
                if (region.overlaps(blocks[i]))
                    possible.push_back(i);
            return possible;
        }();
        for (const auto &cell : city.cells) {
            // The Eiffel mesh is itself the subject, including its lattices.
            if (cell.hi.y >= summit.y - .1 && cell.lo.x <= summit.x && cell.hi.x >= summit.x &&
                cell.lo.z <= summit.z && cell.hi.z >= summit.z)
                continue;
            if (crosses(cell) && blocked({city.vertices.data() + cell.first, cell.levels.back()}))
                return true;
        }
        // Only decompress streamed blocks if the sightline enters their actual bounds.
        for (unsigned i : blocks)
            if (crosses(city.metro.blocks[i]) && blocked(city.metro.load(i)))
                return true;
        return false;
    }
};
inline int clearSamples(V eye) {
    constexpr std::array<V, 5> points{{eiffel - 57. * acrossIena - 57. * upstream + 10. * up,
                                       eiffel - 57. * acrossIena + 57. * upstream + 10. * up,
                                       eiffel - 36. * acrossIena + 58. * up,
                                       eiffel - 20. * acrossIena + 116. * up, summit}};
    int hits = 0;
    for (auto point : points)
        if (!Sight{eye, point - eye}.blocked())
            ++hits;
    return hits;
}

struct Mission {
    bool active = false, inZone = false, still = false, framed = false;
    double turn = 0.;
    double stable = 0., zoneDistance = 0., altitudeError = 0.;
    Score score;
    F2 offset{0};
    glm::vec4 bounds{0};
    bool ready() const {
        return active && inZone && still && framed && stable >= hold && score.visibility > 0;
    }
    const char *tip() const {
        if (zoneDistance > radius)
            return tr("Rejoins la zone photo", "Fly into the photo zone");
        if (altitudeError < -tolerance)
            return tr("Monte vers 150 m", "Climb to 150 m");
        if (altitudeError > tolerance)
            return tr("Descends vers 150 m", "Descend to 150 m");
        if (!framed && std::abs(turn) > .12)
            return turn > 0 ? tr("Pivote à droite", "Turn right") : tr("Pivote à gauche", "Turn left");
        if (!framed) {
            if (bounds.w > 1)
                return tr("Monte pour cadrer la pointe", "Climb to fit the tip");
            if (bounds.y < -1)
                return tr("Descends pour voir les pieds", "Descend to fit the base");
            return tr("Cadre la tour en entier", "Fit the entire tower in frame");
        }
        if (!score.visibility)
            return tr("Dégage la vue sur la tour", "Find a clear view of the tower");
        if (!still)
            return tr("Relâche les manches", "Release the sticks");
        if (!ready())
            return tr("Maintiens le vol stationnaire", "Hold the hover");
        return tr("Photo prête", "Ready to shoot");
    }

    void sample(const Flight &f, F eye, F dir, F vertical, float fov, float aspect) {
        const double now = f.flying;
        const double dt = now - last;
        last = now;
        score = {};
        offset = {};
        bounds = {};
        framed = still = false;
        zoneDistance = horiz(f.a.p - zone);
        altitudeError = f.a.p.y - zone.y;
        inZone = active && f.paris && !f.crashed && !f.grounded && zoneDistance <= radius &&
                 std::abs(altitudeError) <= tolerance;
        if (!active || !f.paris || f.crashed || f.grounded || !(aspect > 0 && fov > 0 && fov < 179) ||
            !(glm::length(dir) > .01f) || !(glm::length(glm::cross(dir, vertical)) > .01f)) {
            resetHold();
            return;
        }
        const V front = glm::normalize(V(dir)), right = glm::normalize(glm::cross(front, V(vertical))),
                top = glm::cross(right, front);
        const V towards = eiffel - V(eye);
        const V ahead = glm::normalize(V(front.x, 0., front.z) + V(0., 0., 1.e-12));
        turn = std::atan2(glm::dot(towards, glm::cross(ahead, up)), glm::dot(towards, ahead));
        const double tangent = std::tan(.5 * glm::radians(double(fov)));
        const double roll = glm::degrees(std::abs(std::atan2(right.y, top.y)));
        score.horizon = points(15, 1. - roll / 10.);
        score.distance =
            points(15, 1. - .6 * zoneDistance / radius - .4 * std::abs(altitudeError) / tolerance);
        F2 lo(1.e6f), hi(-1.e6f);
        for (V point : silhouette) {
            V relative = point - V(eye);
            const double depth = glm::dot(relative, front);
            if (!(depth > .1)) {
                resetHold();
                return;
            }
            F2 ndc(glm::dot(relative, right) / (depth * tangent * aspect),
                   glm::dot(relative, top) / (depth * tangent));
            lo = glm::min(lo, ndc);
            hi = glm::max(hi, ndc);
        }
        bounds = glm::vec4(lo, hi);
        offset = (lo + hi) * .5f;
        const auto size = (hi - lo) * .5f;
        framed = lo.x >= -1 && lo.y >= -1 && hi.x <= 1 && hi.y <= 1;
        const double margin = glm::length(offset * F2(aspect, 1.f));
        score.composition = points(35, 1. - std::max(0., margin - .04) * 1.6 -
                                           std::max(0., std::abs(size.y - .80) - .025) * 2.);
        if (!inZone || !framed) {
            resetHold();
            return;
        }
        if (dt < 0. || now - checked >= .25 || glm::distance(eye, checkedAt) > 3.f) {
            clear = clearSamples(V(eye));
            checkedAt = eye;
            checked = now;
        }
        score.visibility = 2 * clear;
        const double motion = std::max(glm::length(f.a.v) / maxSpeed, glm::length(f.w) / maxSpin);
        still = motion <= 1.;
        if (!still || !clear) {
            stable = quality = 0.;
            tracking = false;
            return;
        }
        // Time comes from the flight itself, so pausing the game never earns points.
        // A dropped input history must not count as a three-second hold.
        if (!tracking || dt < 0. || dt > .5) {
            stable = quality = 0.;
            tracking = true;
        } else {
            stable += dt;
            quality += std::clamp(1.1 - motion, 0., 1.) * dt;
            if (stable >= hold - 1.e-9) {
                quality *= hold / stable;
                stable = hold;
            }
        }
        score.stability = points(25, quality / hold);
    }

  private:
    double last = -1., checked = -1., quality = 0.;
    bool tracking = false;
    int clear = 0;
    F checkedAt{0};
    static int points(int weight, double factor) {
        return int(std::lround(weight * std::clamp(factor, 0., 1.)));
    }
    void resetHold() {
        checked = -1.;
        stable = quality = 0.;
        tracking = false;
    }
};
} // namespace ik::blue
