// Sweep the packed map, including the street exits and the open-air eastern arm.
#include "halles_course.hpp"
#include "district_course.hpp"
#include <iostream>
#include <fstream>

using namespace ik;
struct BradyRoute {
    static constexpr unsigned site = passage_site::brady;
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "brady", name = "Passage Brady";
    // Cross both thresholds, follow the offset pedestrian crossing,
    // climb over moving traffic and turn outside on Faubourg Saint-Martin.
    static constexpr district::Key outward[]{
        {0, 4694.859, -1603.313, 7.85, 22, "départ"},
        {1.8, 4694.859, -1603.313, 9.99, 22, "départ"},
        {3.6, 4697.74, -1602.17, 10.03, 22, "porche"},
        {7, 4710.76, -1597.00, 10.11, 18, "galerie"},
        {12, 4734.92, -1587.42, 9.89, 37, "Velan"},
        {17, 4758.16, -1578.20, 10.64, 16, "galerie"},
        {22, 4781.39, -1568.98, 10.17, 22, "galerie"},
        {26, 4796.76, -1562.88, 10.12, 26, "Strasbourg"},
        {28, 4800.10, -1561.56, 10.86, 82, "Strasbourg"},
        {31.7, 4795.45, -1550.49, 11.38, 67, "trottoir"},
        {33.6, 4799.09, -1548.57, 13.07, 21, "traversée"},
        {36.6, 4813.94, -1543.78, 13.18, 13, "traversée"},
        {38.6, 4818.50, -1541.87, 11.95, -36, "trottoir"},
        {42.6, 4822.8, -1554.58, 10.67, -12, "rue"},
        {44, 4825.58, -1553.47, 10.13, 22, "rue"},
        {48, 4840.70, -1547.45, 9.63, 22, "rue"},
        {52, 4859.96, -1539.78, 9.95, 29, "ateliers"},
        {56, 4877.69, -1532.72, 10.14, 25, "coude"},
        {60, 4893.45, -1524.13, 10.23, 29, "Saint-Martin"},
        {62, 4899.20, -1520.99, 10.24, 29, "Saint-Martin"},
        {64, 4902.23, -1519.35, 10.41, 40, "demi-tour"},
    };
    static constexpr auto path = [] {
        constexpr auto n = std::size(outward);
        std::array<district::Key, 2 * n - 1> result{};
        for (size_t i = 0; i < n; ++i)
            result[i] = outward[i];
        for (size_t i = 1; i < n; ++i) {
            auto k = outward[n - i];
            k.seconds = 130. - k.seconds;
            k.yaw = (i == 1 ? 182 : k.yaw + 180);
            if (i == n - 1)
                k.seconds = 128.5;
            result[n + i - 1] = k;
        }
        return result;
    }();
};

static void roundTrip(const char *file) {
    std::ofstream trace;
    if (file)
        trace.open(file);
    using Run = district::Controller<BradyRoute>;
    Run run;
    auto f = run.launch();
    double length = 0.;
    V last = f.a.p;
    size_t station = 1;
    for (int i = 1; i <= Run::frames; ++i) {
        auto input = run.advance(f);
        if (file) {
            freestyle::Sample{f, input, run.zone()}.write(trace, i - 1);
            trace << '\n';
        }
        if (!f.paris || f.mode != ACRO || !f.liveTraffic || f.crashed || f.grounded ||
            glm::distance(last, f.a.p) > .16)
            throw std::runtime_error("Interrupted Brady flight");
        length += glm::distance(f.a.p, last);
        last = f.a.p;
        if (station < BradyRoute::path.size() && i == std::lround(60 * BradyRoute::path[station].seconds)) {
            const auto &k = BradyRoute::path[station++];
            double err = horiz(f.a.p - V(k.along, k.height, k.lateral));
            if (!(err < .5))
                throw std::runtime_error(std::string("Missed station: ") + k.zone);
        }
    }
    if (station != BradyRoute::path.size() || (file && !trace.flush()))
        throw std::runtime_error("Incomplete round trip");
    std::cout << length << " m • " << f.flying << " s\n";
}

int main(int argc, char **argv) try {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, sides = 0, panes = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto span = [&](V a, V b, bool inside) {
        const double len = horiz(b - a);
        V side = glm::normalize(glm::cross(b - a, up));
        for (double offset : {-.68, 0., .68})
            for (double h : {.42, 1.65, 2.45, 3.}) {
                V p = a + offset * side + h * up, q = b + offset * side + h * up;
                for (int sense = 0; sense < 2; ++sense) {
                    Surface hit;
                    bool blocked = map.intersects(p, q, V(hull, foot, hull), nullptr, &hit);
                    require(!blocked, "Obstruction", hit.point);
                    std::swap(p, q);
                    ++sweeps;
                }
            }
        for (double u = .06; u < len; u += .24) {
            V pos = glm::mix(a, b, u / len);
            for (double d : {-.79, 0., .79}) {
                V q = pos + d * side;
                auto ground = map.below(q + .27 * up, .5);
                require(ground.supports() && std::abs(ground.point.y - q.y) < .13, "Floor", q);
                ++floors;
            }
            if (inside)
                for (double d : {-3.1, 3.1}) {
                    V q = pos + 1.6 * up;
                    require(map.intersects(q, q + d * side), "Side wall", q);
                    ++sides;
                }
        }
    };
    const V origin(4697.74, 0, -1602.17), dir = glm::normalize(V(99.02, 0, 39.29));
    auto west = [&](double u, double y) { return origin + u * dir + y * up; };
    span(west(-2, 7.72), west(0, 7.73), false);
    span(west(0, 7.73), west(54, 7.94), true);
    span(west(54, 7.94), west(93, 7.79), true);
    span(west(93, 7.79), west(105.4, 8.11), true);
    span(west(105.4, 8.11), west(107, 8.15), false);
    for (double u = 12.52; u < 105.35; u += .23)
        for (double d : {-.5, .5}) {
            V p = west(u, 15.43) + d * glm::cross(dir, up);
            require(map.intersects(p + .56 * up, p - .91 * up), "Glass", p);
            ++panes;
        }
    V e(4822.8, 0, -1554.58), turn(4877.69, 0, -1532.72), end(4899.20, 0, -1520.99);
    auto open = [&](double u, double y) { return e + u * glm::normalize(turn - e) + y * up; };
    auto porch = [&](double u, double y) { return turn + u * glm::normalize(end - turn) + y * up; };
    span(open(0, 8.07), open(3, 8.05), false);
    span(open(3, 8.05), open(15, 7.35), false);
    span(open(15, 7.35), open(24, 7.38), false);
    span(open(24, 7.38), porch(0, 7.8), false);
    span(porch(0, 7.8), porch(12, 8), false);
    span(porch(12, 8), porch(18.5, 8), false);
    span(porch(18.5, 8), porch(24.1, 7.98), true);
    span(porch(24.1, 7.98), porch(25.3, 7.98), false);
    for (double u : {10., 28., 36., 54.})
        require(!map.intersects(open(u, 10), open(u, 36)), "Eastern sky", open(u, 10));
    // The zebra crossing lies south of the gallery axis. Keep one metre
    // north of the obstacle on the east kerb. Traffic remains dynamic.
    const std::array crossing{west(107, 0),
                              V(4800.52, 0, -1561.39),
                              V(4795.28, 0, -1550.16),
                              V(4799.09, 0, -1548.57),
                              V(4813.94, 0, -1543.78),
                              V(4818.50, 0, -1541.87),
                              e};
    for (double y : {9.75, 10.15, 10.55})
        for (size_t i = 1; i < crossing.size(); ++i) {
            V a = crossing[i - 1] + y * up, b = crossing[i] + y * up;
            for (int sense = 0; sense < 2; ++sense) {
                require(!map.intersects(a, b, V(hull, foot, hull)), "Strasbourg crossing", a);
                ++sweeps;
                std::swap(a, b);
            }
        }
    const V uphill = glm::normalize(V(1.94, 0, -8.33)), across = glm::cross(uphill, up);
    for (int branch : {0, -1, 1}) {
        int count = branch ? 21 : 26;
        for (int i = 0; i < count; ++i) {
            double t = (i + .5) / count;
            double u = branch ? 3.95 + 7.05 * t : -8.55 + 8.73 * t;
            double v = branch * (2.61 + 1.23 * std::sin(glm::pi<double>() * t));
            double y = (branch ? 23.48 : 19.46) + (branch ? 4.17 : 4.02) * (i + 1) / count;
            V p = V(5031.54, y, -2285.64) + uphill * u + across * v;
            auto support = map.below(p + .25 * up, .55);
            require(support.supports() && std::abs(support.point.y - p.y) < .022, "Alsace tread", p);
        }
    }
    roundTrip(argc > 1 ? argv[1] : nullptr);
    std::cout << "68 treads, " << sweeps << " sweeps, " << floors << " floor samples, " << sides
              << " side contacts, " << panes << " glass checks\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
