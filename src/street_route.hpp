#pragma once
#include "launch_settings.hpp"
#include "street_launch.hpp"

namespace ik::street_route {
constexpr int frames = 1200;
inline LaunchSettings settings() {
    LaunchSettings s;
    s.engine = LaunchSettings::vulkan;
    s.activity = s.map = s.wind = s.weather = s.christmas = 0;
    s.light = s.camera = s.hud = 1;
    s.vkQuality = LaunchSettings::Extreme110;
    const auto ids = nav::search("Rue Montorgueil", 1);
    if (ids.empty() || nav::places()[ids.front()].name != "Rue Montorgueil")
        throw std::runtime_error("Rue Montorgueil introuvable");
    s.streetId = ids.front();
    const auto target = street_launch::target(s.streetId);
    s.streetX = int(std::lround(10 * target.x));
    s.streetZ = int(std::lround(10 * target.z));
    s.streetHeight = 5;
    s.streetHeading = int(std::lround(target.heading)) % 360;
    return s.forFlight();
}
// 20 s at eight physics steps per frame. Climb, fly along the street, then
// reverse with the camera still facing the same end of the street.
inline Sticks input(int i) {
    double forward = i >= 180 && i < 600 ? .29 : i >= 720 && i < 1140 ? -.29 : 0.;
    return {i < 120 ? .27 : 0., 0., 0., forward};
}
} // namespace ik::street_route
