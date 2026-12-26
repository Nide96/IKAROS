#pragma once
#include "freestyle.hpp"

namespace ik::gares_course {
// Five independent flybys, each starting above the same side of an active
// platform. Cut between stations only, never interpolate through the city.
struct Course {
    static constexpr unsigned site = 0;
    static constexpr auto code = "gares", name = "Cinq gares";
    static constexpr int leg = 18 * 60, frames = 5 * leg;
    static constexpr int lines[]{0, 3, 6, 9, 10};
    static constexpr const char *zones[]{"nord", "est", "saint-lazare", "montparnasse", "austerlitz"};
    static constexpr const char *titles[]{"Gare du Nord", "Gare de l’Est", "Saint-Lazare", "Montparnasse", "Austerlitz"};
    int frame = 0;
    freestyle::Frame m{true};
    int index() const { return frame / leg; }
    const char *zone() const { return zones[index()]; }
    const rail::Service &line() const { return rail::services()[lines[index()]]; }

    Flight launch() {
        const auto &s = line();
        if (int(s.site) != index() || s.parked() || s.platform != -1)
            throw std::runtime_error("Voie de visite indisponible");
        m.forward = -s.direction;
        m.side = glm::cross(m.forward, up);
        m.heading = glm::angleAxis(atan2(-m.forward.x, -m.forward.z), up);
        m.origin = s.point(103.);
        auto f = freestyle::startFlight();
        f.acro.tilt = 8;
        f.acro.fov = 78;
        f.t = f.flying = frame / 60.;
        // Meet the arriving train, then follow its open doors toward the hall.
        f.streetOffset = s.period() - f.flying - s.phase - 6.;
        f.a.p = m.origin + m.world({-2.35, 3.45, 0.});
        f.a.v = m.forward * 5.45;
        f.a.q = m.pose(12., -8.);
        return f;
    }
    Sticks advance(Flight &f) {
        Sticks u;
        for (int j = 0; j < freestyle::ticks; ++j) {
            const double t = (frame % leg) / 60. + j * step;
            const V p = m.local(f.a.p - m.origin);
            const double h = 3.45 - .45 * sm(.5, 6., t);
            const double yaw = 12. + 24. * sm(4., 10., t) - 19. * sm(13., 17., t);
            u = freestyle::track(f, m, {1.8 * (-2.35 - p.x), h, 5.45 + 1.8 * (t * 5.45 - p.z)}, yaw);
            f.tick(u);
            if (f.crashed || f.grounded || f.inWater() || !f.acroAirActive())
                throw std::runtime_error(std::string(zone()) + " • " + std::to_string(t) + " s • " + f.cause);
        }
        ++frame;
        return u;
    }
};
} // namespace ik::gares_course
