#pragma once
#include "street_motion.hpp"

namespace ik::perth_life {
// Local metres in quay.ikp. Closed paths have two straight lanes and a
// semicircle at either end. Their analytic derivative also steers the wakes.
struct Circuit {
    F2 a, b;
    float radius;
    float length() const { return 2.f * (glm::length(b - a) + float(pi) * radius); }

    paris_walk::Place at(double metres) const {
        float leg = glm::length(b - a), lap = length();
        F2 axis = (b - a) / leg, side(-axis.y, axis.x);
        float s = float(fmod(metres, lap));
        if (s < 0.f)
            s += lap;
        float sign = s < .5f * lap ? 1.f : -1.f;
        if (sign < 0.f)
            s -= .5f * lap;
        float turn = max(0.f, (s - leg) / radius);
        float c = cosf(turn) * sign, d = sinf(turn) * sign;
        F2 p = (sign > 0.f ? a : b) + axis * (sign * min(s, leg) + radius * d) + side * (radius * c);
        F2 f = c * axis - d * side;
        return {{p.x, 0, p.y}, {f.x, 0, f.y}, F(0)};
    }
};

struct Promenade {
    Circuit path;
    int count;
    float height;
    bool footbridge = false;

    paris_walk::Place at(double metres) const {
        auto place = path.at(metres);
        place.point.y = height;
        if (footbridge) {
            // Profile fitted to the crown of the Elizabeth Quay footbridge.
            float x = place.point.x - 77.f;
            place.point.y += -.0016f + .001f * x - .000953f * x * x;
            place.gradient.x = .001f - .001906f * x;
        }
        return place;
    }
};
inline constexpr Promenade walks[]{
    {{{56, -84.5}, {89, -84.9}, .76f}, 8, 6.f, true},   {{{15, -128.6}, {41, -118.2}, .84f}, 6, 2.4f},
    {{{-22, -146.5}, {-154, -138.05}, .95f}, 13, 2.4f}, {{{45, -146}, {53, -166}, .8f}, 4, 2.4f},
    {{{235, -136}, {257, -191}, .85f}, 7, 2.4f},        {{{280.5, 4}, {264.5, 44}, .83f}, 6, 1.85f},
};

// Render culling is deliberately separate. A pedestrian can approach the
// aircraft from behind, or walk into it while the camera faces down.
inline void visit(F eye, double elapsed, float limit, auto callback) {
    for (unsigned k = 0; k < std::size(walks); ++k) {
        const auto &route = walks[k];
        F2 axis = route.path.b - route.path.a;
        F2 delta = F2(eye.x, eye.z) - route.path.a;
        delta -= axis * clamp(glm::dot(delta, axis) / glm::dot(axis, axis), 0.f, 1.f);
        if (glm::dot(delta, delta) > sq(limit + route.path.radius))
            continue;
        double speed = 1.11 + .33 * unit(781 + k);
        double distance = elapsed * speed;
        for (int j = 0; j < route.count; ++j) {
            unsigned seed = 1207 + k * 273 + j * 19;
            auto p = route.at(distance + route.path.length() * (j + .55 * unit(seed)) / route.count);
            p.speed = speed;
            F d = p.point - eye;
            if (glm::dot(d, d) <= limit * limit)
                callback(p, distance, seed, false);
        }
    }
}

// The shuttle turns south of the pontoon. The yachts stay outside its
// corridor and west/east of the mooring pontoons and navigation markers.
struct Sailing {
    Circuit path;
    float speed, offset;
    F paint;
    paris_walk::Place at(double t) const { return path.at(speed * t + offset); }
};
inline constexpr Sailing fleet[]{
    {{{20, 10}, {20, 725}, 36}, 5.2f, -18.f * float(pi), {.055, .61, .46}},
    {{{-94, 36}, {-414, 275}, 48}, 3.35f, 20, {.97, .27, .084}},
    {{{180, 151}, {631, 310}, 64}, 3.9f, 45, {.09, .53, .85}},
    {{{-123, 415}, {-303, 676}, 72}, 3.56f, 186, {.89, .14, .21}},
};

struct VesselPose {
    F center;
    glm::mat3 basis;
};
inline VesselPose vesselPose(unsigned i, double t, float rain = 0.f) {
    auto place = fleet[i].at(t);
    F p = place.point, axis = place.forward;
    float phase = float(fmod(t * 1.63 + i * 1.3, 2 * pi));
    p.y = (.059f + rain * .043f) * sinf(phase);
    float roll = (i ? .115f : .018f) * (.8f + .41f * cosf(phase));
    const F y(0, 1, 0), z(0, 0, 1);
    glm::mat3 basis(glm::cross(y, axis), y, axis);
    return {p, basis * glm::mat3(glm::rotate(M(1), roll, z))};
}

// Cross sections run aft to bow, in fractions of half length and half beam.
inline constexpr F2 sections[]{{-1, .71f}, {-.61f, .97f}, {.38f, 1}, {.77f, .66f}, {1, .055f}};
inline constexpr F mast(0, 13.52, .68), base(0, 2, .68), boom(-.73, 2, -4.46);
inline F sailPeak(bool jib) {
    return jib ? mast - F(0, 1.65f, 0) : mast;
}
inline F sailFoot(bool jib, float u) {
    F tack = jib ? F(0, 1.32, 4.95) : base;
    F clew = jib ? F(-.73, 2.25, 1.08) : boom;
    return glm::mix(tack, clew, u) - F(.53f * sinf(u * float(pi)), 0, 0);
}
} // namespace ik::perth_life

namespace ik::alpine_life {
// A straight reach between two semicircles. Arc length parameterisation
// keeps the boat moving at a steady speed through the turning basins.
struct Basin {
    float x, south, north, radius, speed, phase;
    double lap() const { return (2. * (south - north) + 2. * pi * radius) / speed; }
};
inline constexpr Basin routes[]{{-32, -46, -123, 13, 2.1f, 8}, {-12, -188, -257, 16, 1.8f, 45}};
struct Paddle {
    F center, heading;
};
inline Paddle position(const Basin &r, double t) {
    constexpr F X(1, 0, 0), Z(0, 0, 1);
    double len = r.south - r.north, turn = pi * r.radius, cycle = 2. * (len + turn);
    double s = std::fmod(t * r.speed + r.phase, cycle);
    if (s < 0.)
        s += cycle;
    F p(r.x, .016f * sin(t * 2.7 + r.x), r.south), dir;
    if (s < len) {
        p += r.radius * X - float(s) * Z;
        dir = -Z;
    } else if (s < len + turn) {
        float a = float((s - len) / r.radius);
        p += r.radius * (cosf(a) * X - sinf(a) * Z) - float(len) * Z;
        dir = -sinf(a) * X - cosf(a) * Z;
    } else if (s < 2. * len + turn) {
        p += -r.radius * X + float(s - 2. * len - turn) * Z;
        dir = Z;
    } else {
        float a = float((s - 2. * len - turn) / r.radius);
        p += r.radius * (-cosf(a) * X + sinf(a) * Z);
        dir = sinf(a) * X + cosf(a) * Z;
    }
    return {p, dir};
}

struct Station {
    float aft, halfWidth, rise;
};
inline constexpr Station lines[]{{-2.10f, .018f, .26f}, {-1.42f, .206f, .184f}, {-.59f, .314f, .16f},
                                 {.63f, .305f, .16f},   {1.52f, .18f, .205f},   {2.18f, .016f, .31f}};

struct Stroke {
    F hip, chest, center, shaft;
    float phase;
};
inline Stroke stroke(Paddle boat, double t) {
    constexpr F y(0, 1, 0);
    F z = boat.heading, x = glm::cross(y, z);
    float phase = float(fmod(3.43 * t + boat.center.x * .03, 2. * pi));
    float lean = .038f * cosf(2.f * phase);
    F hip = boat.center + y * .255f - z * .19f;
    F chest = boat.center + x * (.034f * cosf(phase)) + y * .62f + z * (-.135f + lean);
    F shaft = glm::normalize(x + .78f * sinf(phase) * y + .56f * cosf(phase) * z);
    F center = boat.center + y * .524f + z * (.206f + lean);
    return {hip, chest, center, shaft, phase};
}

// A moored weather buoy marks the upwind side of the training course.
inline constexpr F buoy(11.f, 0.f, -18.f);
inline F buoyAt(double t) {
    return buoy + F(0, .035 * sin(t * 2.22), 0);
}
} // namespace ik::alpine_life
