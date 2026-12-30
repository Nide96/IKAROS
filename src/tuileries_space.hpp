#pragma once
#include "tuileries_path.hpp"

namespace ik::tuileries {
// Metres from the first print (u = 86.18). Banks of four fixtures
// alternate on opposite walls at gates 3 and 4 of the Notre-Dame route. Equal and
// opposite changes keep the centreline steady. Fade before either portal.
inline float stripBias(float metres, int side) {
    const float gallery = std::abs(metres - 292.f), bend = std::abs(metres - 636.f);
    const float d = std::min(gallery, bend);
    if (d >= 56.f)
        return 0.f;
    const float envelope = 1.f - glm::smoothstep(24.f, 56.f, d);
    return (gallery < bend ? side : -side) * envelope * std::cos(d * float(pi / 16.));
}

// Find the cross-section by projecting into the local (chainage, offset)
// frame. Station X is strictly increasing, including in the eastern bend.
struct Interior {
    double u{}, lateral{}, height{};
    explicit operator bool() const {
        return u >= entrance && u <= end && std::abs(lateral) < 4. && height > 0. && height < 4.35;
    }
    double wet() const {
        if (!*this)
            return 0.;
        double f = std::clamp(std::min(u - entrance, end - u) / 9., 0., 1.);
        return f * f * (3. - 2. * f);
    }
};
inline Interior locate(V p) {
    if (p.x < 2869. || p.x > 3686. || p.y < .45 || p.y > 7.6 || p.z < -480. || p.z > -180.)
        return {};
    auto b = std::lower_bound(std::begin(path), std::end(path), p.x,
                              [](const Station &a, double x) { return a.x < x; });
    auto &a = b[-1];
    double k = (p.x - a.x) / (b->x - a.x);
    double dz = p.z - std::lerp(a.z, b->z, k);
    if (std::abs(dz) > 7.)
        return {};
    double u = std::lerp(a.u, b->u, k) - dz * std::lerp(a.nx, b->nx, k);
    V c = point(u, 0., 0.);
    V normal = point(u, 1., 0.) - c;
    return {u, glm::dot(normal, p - c), p.y - c.y};
}

// Prove that a wall separates the camera from the entire opening. Each
// portal defines a fan in plan view. A transverse cut missed on the same
// side by both extreme rays is missed by every ray in the fan.
inline bool hiddenPortal(V eye, double u, double portal) {
    if (std::abs(portal - u) < 35.)
        return false;
    const V left = point(portal, -4.25), right = point(portal, 4.25);
    for (double t : {.5, .25, .75, .125, .875}) {
        const double cut = std::lerp(u, portal, t);
        const V c = point(cut), n = point(cut, 1.) - c;
        const V d{n.z, 0., -n.x};
        auto at = [&](V dest) {
            double den = glm::dot(dest - eye, d);
            double f = std::abs(den) < 1.e-6 ? -1. : glm::dot(c - eye, d) / den;
            if (f <= 0. || f >= 1.)
                return 0.;
            return glm::dot(eye + (dest - eye) * f - c, n);
        };
        double l = at(left), r = at(right);
        if (std::min(l, r) > 4.4 || std::max(l, r) < -4.4)
            return true;
    }
    return false;
}
inline bool enclosed(V eye) {
    auto site = locate(eye);
    return site && std::abs(site.lateral) < 3.93 && site.height > .04 && site.height < 4.30 &&
           hiddenPortal(eye, site.u, entrance) && hiddenPortal(eye, site.u, end);
}
} // namespace ik::tuileries
