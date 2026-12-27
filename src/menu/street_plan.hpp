#pragma once
#include "launch_settings.hpp"
#include "street_launch.hpp"

namespace ik::menu {
// Only this temporary draft is moved by the map. A flight plan changes on confirmation.
struct StreetPlan {
    int id = -1;
    street_launch::Request point;
    street_launch::Result validation{};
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
    void check() {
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
        point = initial;
        validation = first;
        center();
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
