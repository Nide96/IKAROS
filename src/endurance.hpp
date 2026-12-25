#pragma once
#include "freestyle.hpp"
#include <span>

// Local metres (right, altitude, forward), unwrapped yaw in degrees. These
// are targets for the controller. Only the initial state sets the pose.
namespace ik::endurance {
enum Site { RivoliStreet, Iena, Parvis, Quay, Chalet };
struct Key {
    double t, x, y, z, yaw;
    V pos() const { return {x, y, z}; }
};
inline constexpr Key rivoli[]{{0, -5, 18, -330, 22},    {10, -4, 14, -140, 13},   {16, -3, 13, -24, 18},
                              {24, -4, 14, 145, 22},    {32, -4, 23, 290, 0},     {38, -33, 45, 366, -70},
                              {46, -72, 54, 270, -165}, {55, -30, 37, 105, -199}, {63, -6, 16, -14, -204},
                              {72, -5, 15, -188, -195}, {81, -9, 34, -335, -170}, {88, -71, 62, -367, -88},
                              {95, -102, 49, -245, -4}, {102, -39, 26, -100, 32}, {108, -4, 13, 5, 20},
                              {116, -3, 15, 168, 12},   {120, -8, 24, 235, 0}};
inline constexpr Key seine[]{
    {0, 17, 5, -125, 0},      {5, 17, 3, -47, 0},       {11, 17, 2.4, 47, 0},     {18, 12, 16, 146, -25},
    {24, -9, 37, 190, -92},   {30, -18, 27, 105, -173}, {36, -18, 4, 43, -180},   {42, -18, 2.7, -44, -180},
    {50, -5, 20, -154, -210}, {57, 19, 56, -170, -264}, {66, 33, 66, -44, -286},  {73, 27, 52, 84, -296},
    {80, -2, 40, 164, -210},  {88, -15, 20, 69, -180},  {96, -18, 18, -55, -168}, {102, 5, 38, -140, -116},
    {107, 19, 21, -98, -29},  {111, 17, 3, -48, 0},     {117, 17, 2.8, 46, 0},    {120, 14, 8, 90, 8}};
inline constexpr Key montmartre[]{
    {0, 0, 100, 1, 16},        {5, -5, 108, 38, -8},      {12, -25, 132, 90, -70},  {20, -95, 155, 30, -126},
    {27, -115, 158, -83, -92}, {36, -27, 191, -158, -20}, {44, 98, 165, -128, 44},  {51, 163, 142, -68, 11},
    {57, 172, 111, -45, 10},   {64, 168, 104, -45, 95},   {70, 171, 111, -42, 173}, {75, 163, 143, -27, 225},
    {84, 75, 156, 47, 247},    {93, -44, 132, 68, 190},   {101, -61, 126, -6, 273}, {108, -9, 120, 4, 335},
    {114, 3, 111, 42, 367},    {120, 8, 135, 105, 391}};
inline constexpr Key perth[]{
    {0, -3, 5, -85, 8},      {5, -2, 4, -35, 0},     {10, -3, 2.2, 0, 0},     {15, -1, 7, 23, -25},
    {21, -7, 31, 26, -90},   {29, -13, 66, 8, -174}, {37, -2, 53, -77, -204}, {46, 33, 30, -158, -142},
    {52, 62, 47, -147, -75}, {61, 46, 73, -85, -28}, {69, 16, 46, -46, -22},  {76, 4, 26, -12, -12},
    {83, -2, 24, 31, 12},    {91, -18, 45, 14, 137}, {98, -4, 18, -31, 176},  {105, -1, 8, -66, 270},
    {111, -3, 4, -34, 360},  {116, -4, 2.2, 0, 360}, {120, -3, 9, 23, 357}};
inline constexpr Key lake[]{{0, -6, 6, -74, 8},       {7, 1, 3, -21, 26},       {13, 11, 5, 28, 18},
                            {20, -7, 17, 69, -20},    {27, -39, 30, 51, -85},   {36, -48, 21, -19, -174},
                            {43, -36, 12, -70, -192}, {51, -18, 32, -85, -273}, {61, 5, 24, -22, -337},
                            {68, 9, 5, 33, -358},     {75, -1, 8, 70, -412},    {80, -22, 27, 52, -478},
                            {90, -37, 32, -14, -544}, {96, -35, 16, -74, -578}, {103, -16, 9, -81, -645},
                            {111, 8, 5, -32, -694},   {116, 11, 5, 0, -673},    {120, 4, 15, 40, -705}};
struct Route {
    Site site;
    const char *name;
    int pad, weather, light;
    V origin, forward;
    std::span<const Key> path;
    double roll, flip;
    bool paris() const { return site <= Parvis; }
};
inline const Route routes[]{
    {RivoliStreet, "rivoli", 16, 2, 2, {2911.326, 0, -841.765}, Rivoli::axis, rivoli, 44., 91.},
    {Iena, "seine", 0, 0, 1, ienaPier, upstream, seine, 60., 77.},
    {Parvis, "montmartre", 41, 0, 1, {3930.28, 0, -3222.11}, -ahead, montmartre, 35., 82.},
    {Quay, "perth", 0, 1, 2, {65, 0, -84}, ahead, perth, 32., 60.},
    {Chalet, "lac", 0, 0, 1, {0, 0, -86}, ahead, lake, 31., 86.}};
inline constexpr int duration = 120, ticks = duration * 480;
static_assert(480. * step == 1.);
struct Controller {
    const Route &route;
    freestyle::Frame m;
    explicit Controller(const Route &r) : route(r), m(false) {
        m.origin = route.origin;
        m.forward = glm::normalize(route.forward);
        m.side = glm::cross(m.forward, up);
        m.heading = glm::angleAxis(atan2(-m.forward.x, -m.forward.z), up);
    }
    V local(const Flight &f) const { return m.local(f.a.p - m.origin); }
    Key sample(double t) const {
        auto path = route.path;
        size_t i = 1;
        while (i + 1 < path.size() && path[i].t < t)
            ++i;
        const auto &a = path[i - 1], &b = path[i], &prev = path[i < 2 ? 0 : i - 2],
                   &next = path[std::min(path.size() - 1, i + 1)];
        const V v0 = (b.pos() - prev.pos()) / (b.t - prev.t), v1 = (next.pos() - a.pos()) / (next.t - a.t);
        const double dt = b.t - a.t, u = (t - a.t) / dt;
        const V p = u > 1 ? b.pos() + v1 * (t - b.t)
                          : glm::mix(a.pos(), b.pos(), u * u * (3. - 2. * u)) +
                                dt * u * (1. - u) * ((1. - u) * v0 - u * v1);
        return {t, p.x, p.y, p.z, std::lerp(a.yaw, b.yaw, u)};
    }
    Flight begin(const Params &params) const {
        Flight f;
        f.c = params;
        if (route.site != Chalet)
            f.launchCity(route.paris(), route.pad);
        f.unlimited = f.started = f.freeFly = f.continuousTraffic = true;
        f.liveTraffic = route.site != Chalet;
        f.liveWaterfront = !route.paris();
        f.actorLight = route.light;
        f.actorWeather = route.weather;
        f.grounded = false;
        f.resting = ik::Site::None;
        f.env.breeze = true;
        f.acro.rate = {780, 780, 490};
        f.acro.tilt = 13;
        f.acro.fov = 83;
        const auto start = sample(0.);
        f.a.p = m.origin + m.world(start.pos());
        f.a.v = m.world((sample(.02).pos() - start.pos()) / .02);
        f.a.q = m.pose(start.yaw, -11.);
        f.rpm.fill(f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN)));
        f.select(ACRO);
        return f;
    }
    Sticks control(const Flight &f, int tick) const {
        const double t = step * tick;
        const Key key = sample(t);
        const bool flip = t >= route.flip;
        const double a = t - (flip ? route.flip : route.roll);
        if (a >= 0. && a < .82) {
            double rotation = 360. * sm(0., .82, a);
            return freestyle::steer(f, m.pose(key.yaw, flip ? rotation : 0., flip ? 0. : rotation),
                                    a < .12   ? 23.
                                    : a < .69 ? 1.5
                                              : 15.);
        }
        auto goal = (sample(t + .46).pos() - sample(t + .44).pos()) / .02 + 1.85 * (key.pos() - local(f));
        goal.y = sample(t + .73).y;
        return freestyle::track(f, m, goal, key.yaw);
    }
    static void check(const Flight &f, int tick) {
        if (f.crashed || f.grounded || f.inWater() || !f.acroAirActive() ||
            !(std::abs(f.flying - tick * step) < 1.e-6) || !std::isfinite(glm::length(f.a.p)))
            throw std::runtime_error("Vol Acro interrompu à " + std::to_string(tick * step) + " s • " +
                                     f.cause);
    }
};
} // namespace ik::endurance
