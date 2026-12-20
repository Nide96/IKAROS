#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <random>
#include <limits>
#include <numeric>
#include <iomanip>
#include <cstring>

namespace ik {
using V = glm::dvec3;
using Q = glm::dquat;
using F = glm::vec3;
using F2 = glm::vec2;
using M = glm::mat4;
using std::abs;
using std::clamp;
using std::max;
using std::min;
constexpr double pi = glm::pi<double>(), gravity = 9.80665;
constexpr V up(0, 1, 0), ahead(0, 0, -1), right(1, 0, 0);
constexpr V start(0, 3, 0), finish(2, 2.4, -102);
constexpr std::array<V, 3> gate{{{0, 7, -20}, {-5, 9.5, -47}, {4, 7, -74}}};
constexpr double hoop = 3.35, tube = .145, pad = 3.85, foot = .079, hull = .197;
constexpr double step = 1. / 480.;
inline double sat(double x) {
    return clamp(x, 0., 1.);
}
inline double sm(double a, double b, double x) {
    x = sat((x - a) / (b - a));
    return x * x * (3 - 2 * x);
}
inline double sq(double v) {
    return v * v;
}
inline double horiz(V p) {
    return std::hypot(p.x, p.z);
}
inline double unit(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x / 4294967296.;
}
inline double noise(double x, double z) {
    int ix = int(floor(x)), iz = int(floor(z));
    double a = sm(0, 1, x - ix), b = sm(0, 1, z - iz);
    auto h = [&](int i, int j) {
        return unit(uint32_t(i) * 1597334677u + uint32_t(j) * 3812015801u + 1103u);
    };
    return std::lerp(std::lerp(h(ix, iz), h(ix + 1, iz), a), std::lerp(h(ix, iz + 1), h(ix + 1, iz + 1), a),
                     b);
}
inline double ridge(double x, double z, int oct = 6) {
    double sum = 0, w = .52;
    for (int i = 0; i < oct; i++) {
        double r = 1 - abs(2 * noise(x, z) - 1);
        sum += w * r * r;
        double a = 1.65 * x + 1.29 * z + 19.2;
        z = -1.29 * x + 1.65 * z + 35.5;
        x = a;
        w *= .51;
    }
    return sum;
}
// X est, Y haut, Z sud. Lac à 0 m. Rendu et collisions partagent le même relief.
inline double height(double x, double z) {
    double d = std::hypot(x * .88, (z + 152) * .72);
    double bend = 15 * sin(z * .014) + 19 * sin(z * .0031);
    double shore = abs(x - bend) - 62 + 13 * sin(.038 * z) + 24 * (noise(x * .011, z * .01) - .5);
    double end = max(z - 24., -z - 423.);
    double h = max(shore, end);
    if (h < -22 && d < 300)
        return -9;
    double small = (2.8 + 1.5 * noise(x * .03, z * .05)) * sm(-10, 6, h) + .30 * h +
                   sm(-16, 20, h) * (11 * ridge(x * .032, z * .028, 4) - 3.);
    double r = sm(55, 330, d);
    double mountains =
        sm(90, 710, d) * (65 + 290 * ridge(x * .0027 + 10, z * .0021, 7) + 84 * noise(x * .008, z * .0024));
    double peaks = sm(460, 1040, d) * (70 + 540 * ridge((x + 120) * .00165, (z + 86) * .0017, 8));
    return std::lerp(small, 9 + 0.036 * max(shore, end) + mountains * .47 + peaks * .64, r);
}
constexpr std::array<V, 2> stations{{{27.8, 1.32, -87.5}, {-66.5, 1.42, -126.5}}};
inline double cabinRoof(double x, double z) {
    return abs(x - .24) < 4.4 && abs(z) < 4.1 ? 5.55 - .53 * abs(x - .24) : -1.;
}
inline bool cabinContact(V p) {
    for (auto s : stations) {
        V d = p - s;
        d.x *= s.x > 0 ? 1 : -1;
        double z = abs(d.z);
        bool roof = d.y > -.2 && d.y < cabinRoof(d.x, d.z);
        bool chimney = abs(d.x - 2.) < .56 && abs(d.z + 1.7) < .6 && d.y > 3 && d.y < 6.4;
        bool dock = d.x > -6.9 && d.x < 4.1 && z < 4.13 && d.y < ((z > 3.5) ? 1.48 : .28);
        if (roof || dock || chimney)
            return true;
    }
    return false;
}
// Probe the same union of dock, roof and chimney used by cabinContact.
// Only paid on impact. The last outside point locates the struck wall.
inline V cabinNormal(V prev, V inside) {
    for (int i = 0; i < 12; ++i) {
        V mid = (prev + inside) * .5;
        if (cabinContact(mid))
            inside = mid;
        else
            prev = mid;
    }
    V normal(0);
    for (V axis : {right, up, ahead})
        normal +=
            axis * (double(cabinContact(inside - .01 * axis)) - double(cabinContact(inside + .01 * axis)));
    if (normal.y > 0 && normal.x != 0)
        normal.x *= .53; // pitch of the two roof slopes
    return normal;
}
struct Fir {
    F p;
    float h, r, yaw;
    // Soil and exposure vary across a slope, not independently per tree.
    float warmth() const { return float(noise(.036 * p.x + 3.1, .036 * p.z - .7)); }
};
inline const std::vector<Fir> &trees() {
    static const std::vector<Fir> forest = [] {
        std::vector<Fir> v;
        v.reserve(15000);
        for (unsigned i = 1; i <= 27000; i++) {
            double a = unit(i * 13) * 2 * pi, d = 22 + 510 * pow(unit(i * 17), .79);
            double x = cos(a) * d, z = sin(a) * d - 80, h = height(x, z);
            if (h < .35 || h > 126 + 40 * noise(x * .015, z * .015) || noise(x * .033, z * .033) < .18)
                continue;
            if (horiz(V(x, 0, z) - stations[0]) < 7.6 || horiz(V(x, 0, z) - stations[1]) < 7.6)
                continue;
            if (z > 0 && abs(x) < 14)
                continue;
            double s = (4.6 + unit(i * 21) * 9.4) * (1 - .57 * sm(53, 150, h));
            // Orient each crown independently of the angle to the lake.
            v.push_back({F(x, h - .6, z), float(s), float(s * (.12 + .085 * unit(i * 35))),
                         float(2 * pi * unit(i * 101 + 347))});
        }
        return v;
    }();
    return forest;
}
inline const std::vector<unsigned> &nearby(V p) {
    using Cells = std::array<std::vector<unsigned>, 128 * 128>;
    auto index = [](double v) { return clamp(int(floor(v / 16)) + 64, 0, 127); };
    static const Cells cells = [&] {
        Cells grid;
        unsigned i = 0;
        for (auto &tree : trees()) {
            for (int z = index(tree.p.z - 10); z <= index(tree.p.z + 10); ++z)
                for (int x = index(tree.p.x - 5); x <= index(tree.p.x + 22); ++x)
                    grid[x + 128 * z].push_back(i);
            ++i;
        }
        return grid;
    }();
    return cells[index(p.x) + 128 * index(p.z)];
}
struct World {
    bool breeze = true;
    double windSpeed = 1.25;
    V wind(V p, double t, bool city = false) const {
        if (!breeze)
            return V(0);
        double gust = .5 + .5 * sin(t * .71 + p.z * .035 + sin(t * .19));
        V wake(0);
        // Sillage sous le vent des pontons, anneaux et obstacles forestiers.
        auto lee = [&](V obstacle, double radius) {
            V d = p - obstacle;
            if (d.x < 0 || d.x > radius * 5)
                return;
            double e = (sq(d.z - .27 * d.x) + sq(d.y)) / sq(radius + .14 * d.x);
            if (e > 5)
                return;
            double strength = exp(-e - d.x / (2.8 * radius)) * sm(0, .35, d.x);
            wake += strength *
                    V(-.28 + .17 * sin(10 * t), .41 * sin(8 * t - d.x * 1.6), .33 * cos(5.2 * t + d.z));
        };
        if (city) {
            lee(V(77.53, 2, -85.49), 1.45);
            lee(V(47, 1.20, -46), 1.8);
        } else {
            for (auto p0 : {start, finish})
                lee(p0, 1.8);
            for (auto p0 : gate)
                lee(p0 - up * 3.1, .68);
            if (abs(p.x) > 20 || p.z > 10 || p.z < -380) {
                for (auto i : nearby(p)) {
                    const auto &tr = trees()[i];
                    if (abs(p.y - tr.p.y - tr.h * .5) < tr.h * .52)
                        lee(V(tr.p.x, p.y, tr.p.z), tr.r);
                }
            }
        }
        return windSpeed *
               (wake + V(.57 + .27 * gust + .16 * sin(.26 * t + p.x * .03) + .12 * sin(2.7 * t + p.z * .3),
                         .06 * sin(t * 3.1 + p.z * .23) + gust * .06 * cos(t * 5.2 + p.x * .2),
                         .18 + .42 * sin(t * .57 + p.z * .022) + .14 * sin(2.1 * t + p.x * .4)));
    }
};
} // namespace ik
