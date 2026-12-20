#pragma once
#include "sim.hpp"
namespace ik {
// Scripted FPV routes are independent of the window, renderer and input loop.
// Both backends sample the same pose and velocities, including camera cuts.
enum class CityRoute { Paris, Rivoli, Quay, Alpine };
inline constexpr std::array<LaunchSite, 2> alpineSites{
    {{"PONTON SUD", start, gate.front()}, {"PONTON NORD", finish, gate.back()}}};

// Timed Hermite segments pass exactly through the three rings. Position and
// velocity match at the seam, including for the camera's look-ahead sample.
inline V alpineLap(double seconds, int *passed = nullptr) {
    struct Key {
        double t;
        V point, velocity;
    };
    static constexpr Key keys[]{
        {0., {0, 7, 0}, {0, 0, -10}},        {2.2, gate[0], {-1, .6, -10}},
        {4.6, gate[1], {0, 0, -11}},         {7., gate[2], {6, -1.2, -11}},
        {8.5, {16, 5, -91}, {1, -1.5, -12}}, {11., {6, 2, -124}, {-7, 0, -14}},
        {14., {-18, 8, -163}, {-11, 1, -4}}, {16., {-43, 9, -156}, {-9, 0, 10}},
        {18.5, {-53, 8, -126}, {0, 1, 15}},  {20.5, {-44, 17, -91}, {6, 6, 17}},
        {24., {-24, 31, -35}, {3, 0, 16}},   {26.5, {-20, 21, 6}, {4, -5, 11}},
        {28.5, {-5, 12, 14}, {7, -5, -6}},   {30., {0, 7, 0}, {0, 0, -10}},
    };
    double t = std::fmod(seconds, 30.);
    if (t < 0.)
        t += 30.;
    size_t i = 1;
    while (keys[i].t < t)
        ++i;
    // The first three waypoints after takeoff are the ring centres. The
    // benchmark seeks backwards as well as forwards between camera samples.
    if (passed)
        *passed = int(min(gate.size(), t < keys[i].t ? i - 1 : i));
    const auto &a = keys[i - 1], &b = keys[i];
    double dt = b.t - a.t, u = (t - a.t) / dt;
    return glm::mix(a.point, b.point, u * u * (3. - 2. * u)) +
           dt * u * (1. - u) * ((1. - u) * a.velocity - u * b.velocity);
}
inline void cityRoute(Flight &f, CityRoute path, double seconds, bool streetPass = false) {
    f.flying = seconds;
    f.grounded = false;
    f.started = true;
    f.a.rpm = 10800;
    V front;
    if (path == CityRoute::Alpine) {
        f.a.p = alpineLap(seconds, &f.passed);
        f.a.v = (alpineLap(seconds + .001) - alpineLap(seconds - .001)) / .002;
        V look = alpineLap(seconds + .8) - f.a.p;
        look.y *= .65;
        front = glm::normalize(look);
    } else if (path == CityRoute::Paris) {
        if (seconds < 20.) {
            double t = seconds * pi / 10.;
            f.a.p = seineLap(t);
            f.a.v = (seineLap(t + .001) - seineLap(t - .001)) * (pi / .02);
            front = glm::normalize(f.a.v);
            f.beacon = std::min(36, 1 + int(seconds * 1.8));
        } else {
            double t = seconds - 20.;
            f.a.p = V(-248 + 34. * t, 83. + 6. * t, -66. - 49. * t);
            f.a.v = V(34, 6, -49);
            front = glm::normalize(eiffel + up * 85. - f.a.p);
            f.beacon = Flight::totalBeacons;
        }
    } else if (path == CityRoute::Rivoli) {
        constexpr V along(.89396337, 0, .44814004), across(.44814004, 0, -.89396337);
        constexpr V origin(2911.326, 0, -841.765);
        double phase = seconds * pi / 10.;
        f.a.p = origin + (390. - 26. * seconds) * along + (-5.3 + 2.6 * sin(phase)) * across +
                (16. + 4. * cos(phase)) * up;
        f.a.v = -26. * along + (.26 * pi * cos(phase)) * across - (.4 * pi * sin(phase)) * up;
        front = glm::normalize(-along + (.52 + .20 * cos(phase)) * across + .023 * up);
    } else {
        if (seconds < 22.) {
            double angle = 1.5 * pi + seconds * pi / 11.;
            f.a.p = eight(angle);
            f.a.v = (eight(angle + .001) - eight(angle - .001)) * (pi / 11. / .002);
            front = glm::normalize(f.a.v);
            f.beacon = std::min(36, int(seconds / 22. * 36) + 1);
        } else if (streetPass && seconds >= 26.) {
            // Fly over two IKS1 lanes after the river panorama. Only the
            // dynamic Vulkan tour takes this cut, preserving the GL route.
            constexpr V along(-.9332, -.003, -.3594);
            f.a.v = 13. * along;
            f.a.p = V(102., 22., -747.) + (seconds - 26.) * f.a.v;
            front = glm::normalize(along - .32 * up);
            f.beacon = Flight::totalBeacons;
        } else {
            double t = seconds - 22.;
            f.a.p = V(220 - 39 * t, 98 + 7 * t, 130 - 19 * t);
            front = glm::normalize(V(57, 49, -390) - f.a.p);
            f.a.v = V(-39, 7, -19);
            f.beacon = Flight::totalBeacons;
        }
    }
    f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
}
} // namespace ik
