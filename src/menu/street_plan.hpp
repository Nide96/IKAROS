#pragma once
#include "launch_settings.hpp"
#include "street_launch.hpp"

namespace ik::menu {
// Only this temporary draft is moved by the map. A flight plan changes on confirmation.
struct StreetPlan {
    int id = -1;
    street_launch::Request point;
    street_launch::Result validation{};
    struct Suggestion {
        int street = -1;
        street_launch::Request point;
        double metres = 0.;
    } nearby;
    struct Ortho {
        int width = 0, height = 0, zoom = -1;
        float x = 0., z = 0.;
        std::vector<uint32_t> image;
    };
    mutable Ortho ortho;
    int zoom = 1;
    double centreX = 0., centreZ = 0.;
    bool open() const { return id >= 0; }
    float scale() const {
        constexpr float steps[]{.75f, .32f, .15f};
        return steps[zoom];
    }
    void center() {
        centreX = point.x;
        centreZ = point.z;
    }
    void zoomBy(int d) {
        zoom = std::clamp(zoom + d, 0, 2);
        center();
    }
    double siteDistance() const {
        const int pad = validation.fallback;
        if (pad < 0 || size_t(pad) >= parisSites.size())
            return std::numeric_limits<double>::infinity();
        const auto &probe = parisSites[pad].probe;
        return std::hypot(point.x - probe.x, point.z - probe.z);
    }
    // A failed default pin is kept exactly where the player asked. Test
    // projections on nearby streets in distance order, respecting the
    // same decimetre grid and collision checks as a real launch.
    void suggest() {
        const double radius = std::min(120., siteDistance());
        std::vector<Suggestion> choices;
        nav::detail::atlas().visit(point.x, point.z, radius, [&](const auto &edge, double) {
            if (edge.id == id || !street_launch::validStreet(edge.id))
                return;
            const double x = edge.a.x, z = edge.a.z;
            const double dx = edge.b.x - x, dz = edge.b.z - z;
            const double length = std::hypot(dx, dz);
            if (length < .1)
                return;
            const double along = std::clamp(((point.x - x) * dx + (point.z - z) * dz) / length, 0., length);
            const int heading = (int(std::lround(glm::degrees(std::atan2(dx, -dz)))) + 360) % 360;
            for (double shift : {0., -5., 5., -15., 15., -30., 30.}) {
                const double k = (along + shift) / length;
                if (k < 0. || k > 1.)
                    continue;
                const double px = std::round((x + k * dx) * 10.) / 10.;
                const double pz = std::round((z + k * dz) * 10.) / 10.;
                const double gap = std::hypot(px - point.x, pz - point.z);
                if (gap >= 1. && gap <= radius)
                    choices.push_back({edge.id, {px, pz, 5., double(heading)}, gap});
            }
        });
        std::stable_sort(choices.begin(), choices.end(), [](const auto &a, const auto &b) {
            return a.metres < b.metres;
        });
        // Bound synchronous collision queries in dense pedestrian areas.
        Flight probe;
        std::ifstream config("flight.cfg");
        if (config && !probe.c.load(config))
            return;
        int tested = 0;
        double lastX = 0., lastZ = 0.;
        for (const auto &candidate : choices) {
            const auto &q = candidate.point;
            if (tested && q.x == lastX && q.z == lastZ)
                continue;
            if (++tested > 144)
                break;
            lastX = q.x;
            lastZ = q.z;
            if (street_launch::available(probe, candidate.street, q)) {
                nearby = candidate;
                break;
            }
        }
    }
    bool previewNearby() {
        if (validation.ok || !street_launch::validStreet(nearby.street))
            return false;
        id = nearby.street;
        point = nearby.point;
        center();
        check();
        return true;
    }
    void check() {
        nearby = {};
        // Check the precise values the Vulkan child process will read back.
        point.x = std::round(point.x * 10.) / 10.;
        point.z = std::round(point.z * 10.) / 10.;
        point.heading = (int(std::lround(point.heading)) % 360 + 360) % 360;
        point.height = std::clamp(std::round(point.height), 2., 30.);
        validation = street_launch::inspect(id, point);
        if (std::abs(point.x - centreX) > scale() * 315 || std::abs(point.z - centreZ) > scale() * 235)
            center();
    }
    void select(int n) {
        id = n;
        point = street_launch::target(n);
        center();
        check();
        // Only improve the initial proposal. Never adjust a click, a saved
        // position or a height change in order to pass a clearance test.
        using Issue = street_launch::Issue;
        if (validation.issue != Issue::Traffic && validation.issue != Issue::Ground &&
            validation.issue != Issue::Obstacle && validation.issue != Issue::Outside)
            return;
        const auto initial = point;
        const auto first = validation;
        const double a = glm::radians(initial.heading);
        const double dx = std::sin(a), dz = -std::cos(a);
        for (double step : {2., 4., 8., 16., 28.}) {
            for (double sign : {1., -1.}) {
                point = street_launch::snap(id, initial.x + dx * sign * step, initial.z + dz * sign * step);
                if (std::hypot(point.x - initial.x, point.z - initial.z) < .5)
                    continue;
                check();
                if (validation.ok && std::hypot(point.x - initial.x, point.z - initial.z) <= 30.)
                    return center();
            }
            if (step <= 4.) {
                for (double sign : {1., -1.}) {
                    point = initial;
                    point.x += sign * dz * step;
                    point.z -= sign * dx * step;
                    check();
                    if (validation.ok)
                        return center();
                }
            }
        }
        // A short passage can have an obstructed axis and open out onto
        // a safe landing at either end. Only try beyond an endpoint when
        // the anchor is itself at that endpoint. check() still enforces
        // the 6 m street envelope, terrain, traffic and launch clearance.
        for (double step : {2., 4.}) {
            for (double sign : {1., -1.}) {
                point = initial;
                point.x += sign * dx * step;
                point.z += sign * dz * step;
                const auto end = street_launch::snap(id, point.x, point.z);
                if (std::hypot(end.x - initial.x, end.z - initial.z) > .1)
                    continue;
                check();
                if (validation.ok)
                    return center();
            }
        }
        point = initial;
        validation = first;
        center();
        suggest();
    }
    static street_launch::Request saved(const LaunchSettings &s) {
        return {s.streetX * .1, s.streetZ * .1, double(s.streetHeight), double(s.streetHeading)};
    }
    void prepare(const LaunchSettings &s) {
        if (s.streetLaunch()) {
            id = s.streetId;
            point = saved(s);
            center();
            check();
            return;
        }
        if (street_launch::validStreet(s.destination))
            return select(s.destination);
        const auto result = nav::search("Rue Montorgueil", 1);
        if (!result.empty())
            select(result.front());
    }
    void commit(LaunchSettings &s) const {
        s.streetId = id;
        s.streetX = int(std::lround(point.x * 10.));
        s.streetZ = int(std::lround(point.z * 10.));
        s.streetHeading = int(point.heading);
        s.streetHeight = int(point.height);
    }
};
} // namespace ik::menu
