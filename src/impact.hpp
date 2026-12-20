#pragma once
#include "immersion.hpp"
namespace ik {
// The recorder ends at first contact. The unpowered tumble has its own clock,
// so scrubbing a replay cannot change damage, flight time or the next launch.
struct Impact {
    static constexpr int ticks = 696;
    static constexpr double length = ticks * step;
    std::vector<Pose> poses;
    Immersion water;
    double waterAt = length;
    V origin{0}, normal{up}, obstacleVelocity{0};
    double intensity = 0, arm = .084;
    bool soft = false;
    bool valid() const { return poses.size() == ticks + 1; }
    double duration() const { return water.valid() ? waterAt + Immersion::length : length; }

    void start(Pose p, V omega, double mass, double radius, double incoming, V n, bool foliage,
               bool city = false, bool paris = false, V velocity = V(0), double streetTime = -1.,
               bool network = false) {
        *this = {};
        if (!std::isfinite(glm::length(p.p) + glm::length(p.v) + glm::length(omega) + glm::length(p.q) +
                           mass + radius + incoming + glm::length(n)) ||
            !std::isfinite(glm::length(velocity)) || glm::length(velocity) > 150. ||
            mass < .2 || mass > 2 || radius < .065 || radius > .15 || incoming < 0 || incoming > 50000 ||
            abs(glm::length(n) - 1) > .001 || abs(glm::length(p.q) - 1) > .001 || glm::length(p.v) > 150 ||
            glm::length(omega) > 200 || glm::length(p.p) > 12000)
            return;
        arm = radius;
        normal = glm::normalize(n);
        soft = foliage;
        p.rpm = incoming;
        p.q = glm::normalize(p.q);
        poses.reserve(ticks + 1);
        poses.push_back(p);
        // Rotate the skid, battery and propeller support function into the
        // contact frame. This works even for an upside-down landing.
        auto extent = [&](V axis) {
            Q turn = axis.y < -.999999 ? Q(0, 1, 0, 0) : glm::normalize(Q(1. + axis.y, -axis.z, 0., axis.x));
            return -lowerPoint(turn * p.q, arm).y;
        };
        origin = p.p - normal * extent(normal);
        // The first impulse is in the obstacle's frame. All subsequent
        // bounces use the stationary world. Preserve the recorded entry pose.
        obstacleVelocity = velocity;
        p.v -= velocity;
        const double approach = max(0., -glm::dot(p.v, normal));
        const V slide = p.v + normal * approach;
        intensity = sat((approach + .27 * glm::length(slide) + .000052 * incoming) * sqrt(mass / .665) / 15.);
        // World-space angular velocity. A glancing scrape and an off-centre
        // strike on a leading rotor do not kick the airframe in the same axis.
        V spin = p.q * omega;
        auto bounce = [&](V axis, bool first) {
            double into = max(0., -glm::dot(p.v, axis));
            V tangent = p.v + axis * into;
            if (first) {
                V lever = p.q * V(.19, .28, -.13);
                spin += glm::cross(lever * into + tangent * .36, axis);
                if (soft)
                    spin *= .58;
                if (glm::length(spin) > 7.)
                    spin *= 7. / glm::length(spin);
            }
            double loss = min(1., (.53 * into + (first ? .55 : 0.)) / max(.001, glm::length(tangent)));
            double rebound = into > .72 ? min(4.5, (first ? .265 : .185) * into) : 0.;
            p.v = tangent * (1. - loss) + axis * rebound;
            if (first && soft)
                p.v *= .32;
            if (!first && into > .7)
                spin = .47 * spin + glm::cross(tangent, axis) * .28;
        };
        bounce(normal, true);
        p.v += velocity;
        const Perth *map = city ? &perthMap(paris) : nullptr;
        const double rim = max(hull, sqrt(2.) * arm + .063);
        const bool onVehicle = map && streetTime >= 0. &&
                               vehicleAt(p.p, V(rim), streetTime, paris, network).cause;
        bool onGround = false;
        for (int j = 0; j < ticks; ++j) {
            V prev = p.p;
            p.v -= up * (gravity * step);
            p.v /= 1. + (.028 / mass) * glm::length(p.v) * step;
            p.p += step * p.v;
            spin *= exp(-step * (onGround ? 16. : .94));
            double rate = glm::length(spin);
            if (rate > 1.e-7)
                p.q = glm::normalize(glm::angleAxis(rate * step, spin / rate) * p.q);
            p.rpm *= exp(-step * (onGround ? 30. : 10. + 8. * intensity));
            onGround = false;
            auto resolve = [&](V point, V axis) {
                double gap = glm::dot(p.p - point, axis) - extent(axis);
                if (gap > 0)
                    return;
                if (glm::dot(p.v, axis) < 0)
                    bounce(axis, false);
                if (axis.y > .72 && glm::dot(p.v, axis) < .1) {
                    onGround = true;
                    // Rest on the skids or on the back of the battery, whichever
                    // is facing the ground, without snapping the heading.
                    V body = p.q * up;
                    if (glm::dot(body, axis) < 0)
                        body = -body;
                    V tilting = glm::cross(body, axis);
                    double sinAngle = glm::length(tilting);
                    if (sinAngle > 1.e-7)
                        p.q = glm::normalize(
                            glm::angleAxis((1. - exp(-step * 17.)) * sinAngle, tilting / sinAngle) * p.q);
                    gap = glm::dot(p.p - point, axis) - extent(axis);
                }
                // A corner can enter the gap between a skid and the motor.
                // Correct residual overlap over several ticks, not in one jump.
                p.p -= max(gap, -.012) * axis;
            };
            // Only keep the initial tangent locally. A gate, the corner of a
            // roof or a tree must not generate an infinite invisible floor.
            const double elapsed = (j + 1) * step;
            V travel = velocity * elapsed;
            if (!onVehicle && glm::distance(p.p, poses.front().p + travel) < .3) {
                p.v -= velocity;
                resolve(origin + travel, normal);
                p.v += velocity;
            }
            if (map) {
                Surface surface;
                V axis = p.q * up;
                V radius = glm::sqrt(V(sq(rim)) + (sq(foot) - sq(rim)) * axis * axis);
                // Recheck the actual moving volume after the first impulse.
                // A car can carry the wreck on its roof, turn or drive away.
                if (onVehicle) {
                    auto contact = vehicleAt(p.p, V(rim, radius.y, rim), streetTime + elapsed, paris, network);
                    if (contact.cause) {
                        V n = contact.normal;
                        V support = p.p + n * (contact.depth - extent(n));
                        p.v -= contact.velocity;
                        resolve(support, n);
                        p.v += contact.velocity;
                    }
                }
                if (map->intersects(prev, p.p, radius, nullptr, &surface) &&
                    glm::length(surface.normal) > .99 && glm::dot(surface.normal, p.p - surface.point) > 0)
                    resolve(surface.point, surface.normal);
                auto floor = map->below(p.p, .3);
                if (floor && floor.normal.y > .72)
                    resolve(floor.point, floor.normal);
            } else {
                if (cabinContact(p.p) && !cabinContact(prev)) {
                    V face = cabinNormal(prev, p.p);
                    if (glm::length(face) > .01) {
                        p.p = prev;
                        resolve(prev, glm::normalize(face));
                    }
                }
                for (auto station : stations) {
                    double sign = station.x > 0 ? 1. : -1.;
                    double x = (p.p.x - station.x) * sign;
                    double roof = cabinRoof(x, p.p.z - station.z);
                    if (roof > 0 && prev.y > station.y + roof - .06) {
                        V slope = glm::normalize(V(sign * (x < .24 ? -.53 : .53), 1., 0.));
                        resolve({p.p.x, station.y + roof, p.p.z}, slope);
                    }
                }
            }
            double y = city ? 0. : max(0., height(p.p.x, p.p.z));
            for (V dock : {city ? (paris ? seinePad : pontoon) : ik::start, finish}) {
                if (horiz(p.p - dock) < pad && prev.y > dock.y)
                    y = max(y, dock.y);
                if (city)
                    break;
            }
            // A ricochet off a pier or a ring can end in the water. Start
            // the existing fluid solver at the first immersed skid or rotor.
            if (y == 0. && p.p.y < .30 && p.p.y <= extent(up)) {
                p.p.y = extent(up);
                water.start(p, glm::conjugate(p.q) * spin, mass, arm, p.rpm, city);
                if (water.valid()) {
                    waterAt = (j + 1) * step;
                    poses.resize(ticks + 1, p);
                    break;
                }
            }
            if (p.p.y < y + .30)
                resolve({p.p.x, y, p.p.z}, up);
            poses.push_back(p);
        }
    }
    void start(const Flight &f) {
        start(f.a, f.w, f.c.totalMass(), f.c.arm, f.impactRpm, f.impactNormal, f.cause == "Sapin", f.perth,
              f.paris, f.impactVelocity, f.streetTime(), f.liveTraffic);
    }
    Pose at(double t) const {
        if (!valid() || !std::isfinite(t))
            return {};
        double u = clamp(t / step, 0., double(ticks));
        size_t i = min(size_t(u), poses.size() - 2);
        auto &a = poses[i], &b = poses[i + 1];
        return {glm::mix(a.p, b.p, u - i), glm::mix(a.v, b.v, u - i), glm::slerp(a.q, b.q, u - i),
                std::lerp(a.rpm, b.rpm, u - i)};
    }
};
struct ImpactView {
    const Impact *event = nullptr;
    double time = 0;
    explicit operator bool() const {
        return event && event->valid() && time >= 0 && (!event->water.valid() || time < event->waterAt);
    }
    Pose pose() const { return event->at(time); }
};
} // namespace ik
