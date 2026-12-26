// Static hull checks complement the Sport runs in trial_times and gpu_trials.
#include "district_course.hpp"
#include "halles_course.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>

using namespace ik;
template <size_t n> constexpr auto thereAndBack(const district::Key (&outward)[n]) {
    std::array<district::Key, 2 * n - 1> result{};
    for (size_t i = 0; i < n; ++i)
        result[i] = outward[i];
    for (size_t i = 1; i < n; ++i) {
        auto k = outward[n - i];
        k.seconds = 2. * outward[n - 1].seconds + 2. - k.seconds;
        // Start the turn while braking, finish it over the same pavement.
        k.yaw += i == 1 ? 131. : 180.;
        result[n + i - 1] = k;
    }
    return result;
}

struct Prado {
    static constexpr unsigned site = passage_site::prado;
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "prado", name = "Passage du Prado";
    static constexpr district::Key outward[]{
        {0, 4683.43, -1378.44, 9.23, -71, "boulevard"},    {2, 4683.43, -1378.44, 11.02, -71, "boulevard"},
        {4, 4685.03, -1383.01, 11.2, -71, "18-20"},        {8, 4690.82, -1399.7, 11.31, -71, "imposte"},
        {14, 4699.3, -1424.11, 11.65, -71, "verrière"},    {15.8, 4701.48, -1430.4, 11.17, -83, "coude"},
        {17, 4702.53, -1434.06, 10.94, -116, "rotonde"},   {18.2, 4699.01, -1435.5, 10.86, -148, "coude"},
        {20, 4693.34, -1437.46, 10.79, -161, "commerces"}, {26, 4664.1, -1447.61, 10.46, -161, "verrière"},
        {30, 4646.65, -1453.67, 10.33, -161, "12"},        {32, 4640.18, -1455.91, 10.22, -138, "faubourg"},
    };
    static constexpr auto path = thereAndBack(outward);
};

template <typename Route> static void roundTrip(const char *file) {
    std::ofstream trace;
    if (file)
        trace.open(file);
    using Run = district::Controller<Route>;
    Run run;
    auto f = run.launch();
    size_t station = 1;
    double length = 0.;
    for (int i = 1; i <= Run::frames; ++i) {
        V prev = f.a.p;
        auto sticks = run.advance(f);
        if (file) {
            trace << std::setprecision(10);
            freestyle::Sample{f, sticks, run.zone()}.write(trace, i - 1);
            trace << '\n';
        }
        length += glm::distance(prev, f.a.p);
        if (!f.paris || f.mode != ACRO || !f.liveTraffic || f.crashed || f.grounded ||
            glm::distance(prev, f.a.p) > .16)
            throw std::runtime_error("Interrupted Prado flight");
        if (station < Route::path.size() && i == std::lround(60 * Route::path[station].seconds)) {
            const auto &k = Route::path[station++];
            if (!(horiz(f.a.p - V(k.along, k.height, k.lateral)) < .5))
                throw std::runtime_error(std::string("Missed station: ") + k.zone);
        }
    }
    if (station != Route::path.size() || (file && !trace.flush()))
        throw std::runtime_error("Incomplete Prado round trip");
    std::cout << length << " m, " << f.flying << " s\n";
}

int main(int argc, char **argv) try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, sides = 0, panes = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    const V a(4684.56, 0, -1381.65), b(4702.79288, 0, -1434.18521), c(4643.02, 0, -1454.93);
    auto check = [&](V origin, V target, auto profile, bool west) {
        V dir = glm::normalize(target - origin), side = glm::cross(dir, up);
        for (size_t j = 1; j < profile.size(); ++j) {
            auto [u0, y0] = profile[j - 1];
            auto [u1, y1] = profile[j];
            V start = origin + dir * u0 + up * y0, finish = origin + dir * u1 + up * y1;
            for (double d : {-.75, 0., .75}) {
                for (double h : {.36, 1.6, 2.52, 3.15}) {
                    V p = start + d * side + h * up, q = finish + d * side + h * up;
                    for (int sense = 0; sense < 2; ++sense) {
                        Surface hit;
                        bool blocked = map.intersects(p, q, V(hull, foot, hull), nullptr, &hit);
                        require(!blocked, "Obstruction", hit.point);
                        std::swap(p, q);
                        ++sweeps;
                    }
                }
                for (double u = u0 + .017; u < u1; u += .18) {
                    V p = glm::mix(start, finish, (u - u0) / (u1 - u0)) + d * side;
                    auto ground = map.below(p + .24 * up, .49);
                    require(ground.supports() && std::abs(ground.point.y - p.y) < .043, "Floor", p);
                    ++floors;
                    if (west ? (u > 4.9 && u < 63.48) : (u > 1.02 && u < 50.72)) {
                        V center = p + 1.66 * up;
                        if (d != 0) {
                            require(map.intersects(center, center + side * std::copysign(2.07, d)),
                                    "Shopfront", center);
                            ++sides;
                        }
                        double y = west ? (u < 53.35 ? 13.84 : p.y + 3.93)
                                        : (u < 10.84   ? p.y + 4.0
                                           : u < 18.83 ? 14.55
                                                       : 16.4);
                        V ridge = p + (y - p.y) * up;
                        require(map.intersects(ridge + .29 * up, ridge - .77 * up), "Roof", ridge);
                        ++panes;
                    }
                }
            }
        }
    };
    using Station = std::array<double, 2>;
    check(a, b,
          std::array{Station{-3.4, 9.13}, Station{.94, 9.30}, Station{34., 9.23}, Station{44., 9.10},
                     Station{50.809, 8.95}, Station{55.609, 8.95}},
          false);
    check(b, c,
          std::array{Station{0., 8.95}, Station{4.8, 8.95}, Station{14., 8.83}, Station{28., 8.66},
                     Station{44., 8.50}, Station{63.56, 8.16}, Station{66.27, 8.10}},
          true);
    for (int k = 0; k < 64; ++k) {
        double t = k * glm::pi<double>() / 32.;
        V dir(cos(t), 0, sin(t));
        for (double r : {.62, 1.91, 3.67, 4.58}) {
            V p = b + r * dir;
            require(map.intersects(p + 16. * up, p + 12.71 * up), "Cupola", p);
            ++panes;
        }
        V p = b + 2.7 * dir;
        require(!map.intersects(p + 9.32 * up, p + 12.1 * up, V(hull, foot, hull)), "Rotunda", p);
        ++sweeps;
    }
    std::cout << sweeps << " sweeps, " << floors << " floor samples, " << sides << " side contacts, " << panes
              << " roof checks\n";
    roundTrip<Prado>(argc > 1 ? argv[1] : nullptr);
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
