#pragma once
#include "freestyle.hpp"
#include <algorithm>

namespace ik::district {
// Reproducible inspection from each actual launch pad. These are
// targets for the controller. Only Flight::tick moves the aircraft.
struct Key {
    double seconds, along, lateral, height, yaw;
    const char *zone;
    V pos() const { return {lateral, height, along}; }
};
template <class Route> class Controller {
    static constexpr auto &path = Route::path;
    freestyle::Frame m{true};
    int tick = 0;
    static size_t segment(double t) {
        // The controller queries several times per tick, including future
        // and past samples. Keep both end segments valid for extrapolation.
        auto first = std::begin(path) + 1;
        auto end = std::end(path) - 1;
        return std::upper_bound(first, end, t, [](double s, const Key &k) { return s < k.seconds; }) - first;
    }
    // Hermite interpolation with tangents in m/s. Keep the final tangent
    // through the short look-ahead window at the end of the last leg.
    static V point(double t) {
        const auto i = segment(t);
        const auto &a = path[i], &b = path[i + 1], &prev = path[i ? i - 1 : i],
                   &next = path[std::min(std::size(path) - 1, i + 2)];
        const V v0 = (b.pos() - prev.pos()) / (b.seconds - prev.seconds);
        const V v1 = (next.pos() - a.pos()) / (next.seconds - a.seconds);
        const double h = b.seconds - a.seconds, s = (t - a.seconds) / h;
        if (s > 1.)
            return b.pos() + v1 * (t - b.seconds);
        return a.pos() + (b.pos() - a.pos()) * ((3. - 2. * s) * s * s) +
               h * s * (s - 1.) * ((s - 1.) * v0 + s * v1);
    }

  public:
    static constexpr auto site = Route::site;
    static constexpr int frames = int(path[std::size(path) - 1].seconds * 60);
    static constexpr auto code = Route::code;
    static constexpr auto name = Route::name;
    Controller() {
        m.origin = Route::origin;
        m.forward = {cos(Route::angle), 0., sin(Route::angle)};
        m.side = glm::cross(m.forward, up);
        m.heading = glm::angleAxis(atan2(-m.forward.x, -m.forward.z), up);
    }
    static Flight launch() {
        Flight f;
        if constexpr (requires { Route::launch(f); })
            Route::launch(f);
        else
            f.launchParis(site);
        f.unlimited = f.continuousTraffic = f.liveTraffic = true;
        f.env.breeze = false;
        f.acro.rate = {780, 780, 490};
        f.acro.tilt = 8;
        f.acro.fov = 78;
        f.select(ACRO);
        return f;
    }
    V local(const Flight &f) const { return m.local(f.a.p - m.origin); }
    const char *zone() const { return path[segment(tick * step)].zone; }

    Sticks advance(Flight &f) { return advanceTicks(f, freestyle::ticks); }
    Sticks advanceTicks(Flight &f, int count) {
        Sticks u;
        for (int j = 0; j < count; ++j) {
            double t = tick * step;
            const size_t i = segment(t);
            const auto &a = path[i], &b = path[i + 1];
            double yaw = std::lerp(a.yaw, b.yaw, (t - a.seconds) / (b.seconds - a.seconds));
            // Account for horizontal and altitude controller lag separately.
            auto target =
                (point(t + .45 + step) - point(t + .45 - step)) / (2. * step) + 1.85 * (point(t) - local(f));
            target.y = point(t + .73).y;
            u = t < .29 ? Sticks{.25, 0., 0., 0.} : freestyle::track(f, m, target, yaw);
            f.tick(u);
            ++tick;
            if (f.crashed || f.grounded || f.inWater() || !f.acroAirActive() ||
                !(std::abs(f.flying - tick * step) < 1.e-6) ||
                !(glm::distance(local(f), point(tick * step)) < 1.5))
                throw std::runtime_error(std::string("Vol interrompu • ") + name + " • " + a.zone + " • " +
                                         std::to_string(tick * step) + " s • " + f.cause);
        }
        return u;
    }
};
} // namespace ik::district
