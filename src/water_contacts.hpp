#pragma once
#include "water_motion.hpp"
#include "actor_probe.hpp"

namespace ik::water_contacts {
// Thin sections follow the taper at bow and stern. Only close the two
// ends: artificial bulkheads between sections would give spurious normals.
inline bool hull(ActorProbe &q, const auto &stations, auto section) {
    auto a = section(stations[0]);
    for (unsigned j = 1; j < std::size(stations); ++j) {
        auto b = section(stations[j]);
        if (q.point.z + q.radius.z < a[0].z)
            break;
        if (q.point.z - q.radius.z <= b[0].z) {
            bool inside = q.point.z >= a[0].z && q.point.z <= b[0].z;
            for (unsigned k = 0; k < a.size(); ++k) {
                unsigned n = (k + 1) % a.size();
                if (q.triangle(a[k], b[k], b[n]) || q.triangle(a[k], b[n], a[n]))
                    return true;
                // Also resolve an initial pose already inside a solid hull.
                inside &= glm::dot(q.point - a[k], glm::cross(b[k] - a[k], a[n] - a[k])) <= 0.;
            }
            if (inside) {
                q.normal = up;
                return true;
            }
            for (unsigned k = 2; k < a.size(); ++k)
                if ((j == 1 && q.triangle(a[0], a[k - 1], a[k])) ||
                    (j + 1 == std::size(stations) && q.triangle(b[0], b[k], b[k - 1])))
                    return true;
        }
        a = b;
    }
    return false;
}

inline bool shipHull(ActorProbe &q, double x, double length, double beam, double deck) {
    if (q.point.y - q.radius.y > deck || abs(q.point.x - x) > .5 * beam + q.radius.x)
        return false;
    return hull(q, perth_life::sections, [&](F2 s) {
        double w = .5 * beam * s.y, z = .5 * length * s.x;
        auto at = [&](double sign, double h) {
            return V(x + sign * w * (.58 + .42 * h), (deck + .65) * h - .65, z);
        };
        return std::array{at(-1, 1), at(1, 1), at(1, .78), at(1, 0), at(-1, 0), at(-1, .78)};
    });
}

inline bool ferry(ActorProbe &q) {
    // The slot below the catamaran's bridge deck stays flyable.
    if (q.box({0, 1.06, -.46}, {2.81, .195, 9.05}) || q.box({0, 2.265, -.41}, {2.53, 1.035, 7.8}) ||
        q.box({0, 3.418, -.41}, {2.725, .188, 8.175}) || q.box({0, 4.12, 4.8}, {1.775, .55, 1.71}) ||
        q.box({0, 4.75, 4.8}, {1.95, .09, 1.85}) || q.capsule({0, 4.8, 4.3}, {0, 6.35, 4.3}, .063) ||
        q.box({0, 5.84, 4.3}, {.785, .075, .08}))
        return true;
    for (double s : {-1., 1.}) {
        if (shipHull(q, s * 2.12, 21, 1.36, 1.1) ||
            q.capsule({s * 2.75, 2.2, -9.14}, {s * 2.75, 2.2, 8.28}, .05))
            return true;
        for (double z : {-5.6, -2.6, .4})
            if (q.box({s * 1.6, 3.80, z}, {.545, .21, .755}))
                return true;
        if (abs(q.point.x - s * 2.75) < .035 + q.radius.x) {
            double z = 8.27 - 1.74 * clamp(std::round((8.27 - q.point.z) / 1.74), 0., 10.);
            if (q.capsule({s * 2.75, 1.25, z}, {s * 2.75, 2.2, z}, .035))
                return true;
        }
    }
    return false;
}

inline bool yacht(ActorProbe &q) {
    using namespace perth_life;
    if (shipHull(q, 0, 11, 3.36, .78) || q.box({0, 1.08, -.46}, {1.04, .34, 1.875}) ||
        q.capsule({0, 1.35, .68}, V(mast), .08) || q.capsule(V(base), V(boom), .06))
        return true;
    for (double s : {-1., 1.})
        if (q.capsule({s * 1.43, .78, -.21}, V(mast), .017) ||
            q.capsule({s * 1.2, .78, -2.86}, {s * 1.2, 1.2, -2.86}, .09))
            return true;
    if (q.point.y + q.radius.y < 1.32)
        return false;
    for (bool jib : {false, true}) {
        V peak(sailPeak(jib)), a(sailFoot(jib, 0));
        for (int k = 1; k <= 6; ++k) {
            V b(sailFoot(jib, k / 6.f));
            if (q.triangle(a, b, peak))
                return true;
            a = b;
        }
    }
    return q.triangle(V(mast), V(mast) - .42 * up, V(mast) - V(0, .14, 1.1));
}

inline bool kayak(ActorProbe &q, alpine_life::Paddle boat, double t) {
    using namespace alpine_life;
    V z(boat.heading), x = glm::cross(up, z);
    const glm::dmat3 frame(x, up, z);
    ActorProbe local{glm::transpose(frame) * (q.point - V(boat.center)), q.radius};
    if (local.point.y < .36 + q.radius.y && abs(local.point.x) < .32 + q.radius.x &&
        hull(
            local, lines,
            [](Station s) {
                double w = s.halfWidth, z = s.aft;
                return std::array{V(0, s.rise + .05, z), V(w, s.rise, z),      V(.78 * w, .026, z),
                                  V(0, -.157, z),        V(-.78 * w, .026, z), V(-w, s.rise, z)};
            })) {
        q.normal = glm::normalize(frame * local.normal);
        return true;
    }
    auto pose = stroke(boat, t);
    V chest(pose.chest), shaft(pose.shaft), center(pose.center);
    if (q.capsule(V(pose.hip), chest - .06 * up, .17) ||
        q.capsule(chest + .06 * up, chest + .18 * up, .105) ||
        q.capsule(center - .87 * shaft, center + .87 * shaft, .017))
        return true;
    V width = .089 * glm::normalize(glm::cross(shaft, z));
    for (double side : {-1., 1.}) {
        V hand = center + (.351 * side) * shaft;
        V shoulder = chest + side * (.169 * x + .106 * cos(pose.phase) * z);
        V elbow = glm::mix(hand, shoulder, .49) + .106 * side * x - .095 * up;
        V end = center + (1.178 * side) * shaft, root = center + (.81 * side) * shaft;
        if (q.capsule(shoulder, elbow, .059) || q.capsule(elbow, hand, .043) ||
            q.triangle(root - .29 * width, root + .29 * width, end + width) ||
            q.triangle(root - .29 * width, end + width, end - width))
            return true;
    }
    return false;
}

inline ActorHit lake(V p, V r, double t) {
    double reach = max(r.x, r.z);
    if (p.y - r.y > 4.4 || p.y + r.y < -.3)
        return {};
    V d = p - V(alpine_life::buoyAt(t));
    if (sq(d.x) + sq(d.z) <= sq(.51 + reach)) {
        // Use the nearest radial slice of the two circular floats.
        ActorProbe q{d, r};
        auto disk = [&](double y, double radius, double halfHeight) {
            V radial(d.x, 0, d.z);
            V delta = radial * max(0., 1. - radius / max(1e-12, glm::length(radial)));
            delta.y = d.y - y - clamp(d.y - y, -halfHeight, halfHeight);
            return q.resolve(delta / r, r);
        };
        if (disk(0, .51, .14) || disk(.225, .42, .085) || q.capsule(.28 * up, 4.277 * up, .042))
            return {"Impact avec une bouée", q.normal, .035 * 2.22 * cos(2.22 * t) * up};
    }
    if (p.y - r.y > 1.4)
        return {};
    for (auto route : alpine_life::routes) {
        auto boat = alpine_life::position(route, t);
        V delta = p - V(boat.center);
        if (sq(delta.x) + sq(delta.z) > sq(2.2 + reach))
            continue;
        ActorProbe q{p, r};
        if (kayak(q, boat, t))
            return {"Impact avec un kayak", q.normal, V(boat.heading) * double(route.speed)};
    }
    return {};
}
} // namespace ik::water_contacts

namespace ik {
inline ActorHit waterContact(V point, V radius, double seconds, bool alpine, float rain) {
    if (alpine)
        return water_contacts::lake(point, radius, seconds);
    if (point.y - radius.y > 14. || point.y + radius.y < -1.)
        return {};
    for (unsigned i = 0; i < std::size(perth_life::fleet); ++i) {
        const auto &route = perth_life::fleet[i].path;
        const double reach = (i ? 6. : 11.) + max(radius.x, radius.z);
        // Discard the whole circuit before evaluating turns, heave and roll.
        if (point.x < min(route.a.x, route.b.x) - route.radius - reach ||
            point.x > max(route.a.x, route.b.x) + route.radius + reach ||
            point.z < min(route.a.y, route.b.y) - route.radius - reach ||
            point.z > max(route.a.y, route.b.y) + route.radius + reach)
            continue;
        auto ship = perth_life::vesselPose(i, seconds, rain);
        V delta = point - V(ship.center);
        if (sq(delta.x) + sq(delta.z) > sq(reach))
            continue;
        glm::dmat3 frame(ship.basis);
        V localRadius(glm::length(frame[0] * radius), glm::length(frame[1] * radius),
                      glm::length(frame[2] * radius));
        ActorProbe q{glm::transpose(frame) * delta, localRadius};
        if (i ? water_contacts::yacht(q) : water_contacts::ferry(q))
            return {i ? "Impact avec un voilier" : "Impact avec un ferry", glm::normalize(frame * q.normal),
                    frame[2] * double(perth_life::fleet[i].speed)};
    }
    return {};
}
} // namespace ik
