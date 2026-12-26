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

struct Vero {
    static constexpr unsigned site = passage_site::vero;
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "vero", name = "Galerie Véro-Dodat";
    static constexpr district::Key outward[]{
        {0, 3655.69, -655.37, 8.29, 29, "Bouloi"},    {2, 3655.69, -655.37, 10.1, 29, "Bouloi"},
        {4, 3660.43, -652.78, 10.1, 29, "portail"},   {8, 3674.47, -645.11, 10.61, 29, "luthier"},
        {13, 3694.65, -634.08, 10.17, 29, "damier"},  {18, 3714.83, -623.05, 10.52, 29, "verrière"},
        {22, 3727.12, -616.34, 10.14, 29, "portail"}, {24, 3731.94, -613.71, 10.13, 52, "Rousseau"},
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
            throw std::runtime_error("Interrupted Vero flight");
        if (station < Route::path.size() && i == std::lround(60 * Route::path[station].seconds)) {
            const auto &k = Route::path[station++];
            if (!(horiz(f.a.p - V(k.along, k.height, k.lateral)) < .5))
                throw std::runtime_error(std::string("Missed station: ") + k.zone);
        }
    }
    if (station != Route::path.size() || (file && !trace.flush()))
        throw std::runtime_error("Incomplete Vero round trip");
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
    const V a(3658.67, 0, -653.74), b(3729.65, 0, -614.96);
    const V axis = glm::normalize(b - a), side = glm::cross(axis, up);
    for (double d : {-.8, 0., .8}) {
        for (double h : {8.93, 9.9, 11.38}) {
            V p = a + d * side + h * up - 3.4 * axis, q = b + d * side + h * up + 2.6 * axis;
            for (int i = 0; i < 2; ++i) {
                Surface hit;
                require(!map.intersects(p, q, V(hull, foot, hull), nullptr, &hit), "Threshold", hit.point);
                std::swap(p, q);
                ++sweeps;
            }
        }
        for (double u = 1.1; u < 79.8; u += .13) {
            V c = a + u * axis + d * side;
            auto floor = map.below(c + 8.7 * up, .83);
            require(floor.supports() && floor.point.y >= 8.17 && floor.point.y <= 8.4, "Pavement", c);
            ++floors;
            if (d) {
                V p = c + 9.9 * up;
                require(map.intersects(p, p + std::copysign(2.1, d) * side), "Shop window", p);
                ++sides;
            }
            bool glass = (u > 7.94 && u < 20.72) || (u > 30.96 && u < 45.55) || (u > 55.72 && u < 69.52);
            require(map.intersects(c + (glass ? 16.7 : 13.33) * up, c + (glass ? 15.06 : 12.38) * up),
                    "Glazing or ceiling", c);
            ++panes;
        }
    }
    for (auto [p, q] : {std::pair{V(3431.54, 10.38, -887.64), V(3451.23, 10.38, -880.75)},
                        std::pair{V(3571.48, 9.43, -981.87), V(3578.38, 9.43, -1001.56)},
                        std::pair{V(3410, 9., -695.93), V(3425., 9., -690.88)},
                        std::pair{V(3385.31, 9., -747.75), V(3371.36, 9., -708.83)}}) {
        Surface hit;
        require(!map.intersects(p, q, V(hull, foot, hull), nullptr, &hit) &&
                    !map.intersects(q, p, V(hull, foot, hull), nullptr, &hit),
                "Palais-Royal", hit.point);
        sweeps += 2;
    }
    std::cout << sweeps << " sweeps, " << floors << " floor samples, " << sides << " side contacts, " << panes
              << " roof checks\n";
    roundTrip<Vero>(argc > 1 ? argv[1] : nullptr);
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
