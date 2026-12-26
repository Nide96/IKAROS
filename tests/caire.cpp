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

struct CaireRoute {
    static constexpr unsigned site = passage_site::caire;
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "caire", name = "Passage du Caire";
    // Enter at Hathor, take the right fork, slow down at the eastern
    // vestibule and turn on the Saint-Denis pavement, outside the building.
    static constexpr district::Key outward[]{
        {0, 4326.90, -1212.215, 11.6, -22, "place"},         {2, 4326.90, -1212.215, 13.41, -22, "Hathor"},
        {4, 4330.22, -1213.59, 13.47, -22, "porche"},        {8, 4342.24, -1218.56, 13.48, -22, "galerie"},
        {10.5, 4350.20, -1221.83, 13.47, -16, "fourche"},    {12, 4353.38, -1223.14, 13.41, 0, "fourche"},
        {13.5, 4357.13, -1221.75, 13.34, 20, "Saint-Denis"}, {18, 4377.77, -1214.12, 12.43, 20, "tissus"},
        {25, 4413.30, -1200.98, 11.86, 20, "Sainte-Foy"},    {33, 4454.68, -1185.68, 13.88, 20, "verrière"},
        {41, 4494.07, -1171.12, 11.26, 20, "ateliers"},      {47, 4523.64, -1160.18, 10.36, 16, "porche"},
        {49.5, 4531.09, -1158.14, 10.03, 16, "rue"},         {51, 4533.19, -1157.57, 10.02, 39, "demi-tour"},
    };
    static constexpr auto path = thereAndBack(outward);
};

// Each sortie starts on the same pad. Slow at right-angle junctions
// to keep the interpolated line clear of both shop corners.
struct Alexandrie : CaireRoute {
    static constexpr district::Key keys[]{
        outward[0],
        outward[1],
        outward[2],
        outward[3],
        {14, 4368.11, -1229.28, 12.98, -22, "galerie"},
        {21, 4397.29, -1241.27, 12.57, -22, "Sainte-Foy"},
        {24, 4405.99, -1244.96, 12.42, -22, "porche"},
        {25.5, 4407.84, -1245.73, 12.42, 0, "Alexandrie"},
    };
    static constexpr auto path = thereAndBack(keys);
};
struct SainteFoy : CaireRoute {
    static constexpr district::Key keys[]{
        outward[0],
        outward[1],
        outward[2],
        outward[3],
        Alexandrie::keys[4],
        {20, 4393.53, -1239.8, 12.72, -22, "galerie"},
        {22, 4397.29, -1241.27, 12.65, 20, "angle"},
        {24, 4398.94, -1237.63, 12.57, 66, "Sainte-Foy"},
        {31, 4412.96, -1206.78, 11.96, 66, "verrière"},
        {33, 4414.2, -1204.05, 11.79, 91, "angle"},
        {35, 4412.76, -1200.32, 11.84, 111, "Saint-Denis"},
        {40, 4405.92, -1182.58, 12., 111, "porche"},
        {41.5, 4405.2, -1180.72, 12., 130, "rue du Caire"},
    };
    static constexpr auto path = thereAndBack(keys);
};
struct Ouest : CaireRoute {
    static constexpr district::Key keys[]{
        outward[0],
        outward[1],
        outward[2],
        outward[3],
        outward[4],
        outward[5],
        outward[6],
        {15.5, 4360.78, -1220.21, 13.28, 64, "angle"},
        {17.5, 4359.36, -1216.47, 13.2, 111, "branche ouest"},
        {22, 4353.94, -1202.18, 12.92, 111, "porche"},
        {23.5, 4353.23, -1200.31, 12.92, 130, "rue du Caire"},
    };
    static constexpr auto path = thereAndBack(keys);
};
struct Est : CaireRoute {
    static constexpr district::Key keys[]{
        outward[0],
        outward[1],
        outward[2],
        outward[3],
        outward[4],
        outward[5],
        outward[6],
        outward[7],
        outward[8],
        outward[9],
        outward[10],
        {45, 4510.14, -1165.14, 10.77, 20, "Saint-Denis"},
        {47, 4513.89, -1163.75, 10.65, 64, "angle"},
        {49, 4512.53, -1159.99, 10.62, 110, "branche est"},
        {54, 4506.92, -1144.46, 10.22, 110, "porche"},
        {55.5, 4506.24, -1142.58, 10.22, 130, "rue du Caire"},
    };
    static constexpr auto path = thereAndBack(keys);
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
            throw std::runtime_error("Interrupted Caire flight");
        if (station < Route::path.size() && i == std::lround(60 * Route::path[station].seconds)) {
            const auto &k = Route::path[station++];
            if (!(horiz(f.a.p - V(k.along, k.height, k.lateral)) < .5))
                throw std::runtime_error(std::string("Missed station: ") + k.zone);
        }
    }
    if (station != Route::path.size() || (file && !trace.flush()))
        throw std::runtime_error("Incomplete Caire round trip");
    std::cout << length << " m, " << f.flying << " s\n";
}
int main(int argc, char **argv) try {
    auto output = [&](int index) { return index < argc ? argv[index] : nullptr; };
    roundTrip<CaireRoute>(output(1));
    roundTrip<Alexandrie>(output(2));
    roundTrip<SainteFoy>(output(3));
    roundTrip<Ouest>(output(4));
    roundTrip<Est>(output(5));
    const auto &map = perthMap(true);
    int sweeps = 0, levels = 0, roofs = 0, sides = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto aisle = [&](V start, V end, std::initializer_list<std::pair<double, double>> levelsAt, double first,
                     double last, double from, double to) {
        V along = glm::normalize(end - start), side = glm::cross(along, up);
        auto at = [&](double u) {
            auto a = levelsAt.begin(), b = a + 1;
            while (b + 1 != levelsAt.end() && b->first < u) {
                ++a;
                ++b;
            }
            double y =
                std::lerp(a->second, b->second, std::clamp((u - a->first) / (b->first - a->first), 0., 1.));
            return start + u * along + y * up;
        };
        for (auto k = levelsAt.begin(); k + 1 != levelsAt.end(); ++k)
            for (double offset : {-.56, 0., .56})
                for (double h : {.47, 1.8, 2.94}) {
                    V p = at(k == levelsAt.begin() ? from : k->first) + offset * side + h * up;
                    V q = at(k + 2 == levelsAt.end() ? to : (k + 1)->first) + offset * side + h * up;
                    for (int dir = 0; dir < 2; ++dir) {
                        Surface hit;
                        bool blocked = map.intersects(p, q, V(hull, foot, hull), nullptr, &hit);
                        require(!blocked, "Obstruction", hit.point);
                        std::swap(p, q);
                        ++sweeps;
                    }
                }
        for (double u = .25; u < horiz(end - start) - .15; u += .25) {
            V p = at(u);
            for (double d : {-.78, 0., .78}) {
                V q = p + d * side;
                auto ground = map.below(q + .30 * up, .58);
                require(ground.supports() && abs(ground.point.y - q.y) < .15, "Floor", q);
                ++levels;
            }
            if (u > first + hull + .04 && u < last - hull - .04)
                for (double d : {-.54, .54}) {
                    V q = p + d * side;
                    require(map.intersects(q + 8.3 * up, q + 7.38 * up), "Glass", q);
                    require(!map.intersects(q + 4.4 * up, q + 6.32 * up), "Headroom", q);
                    ++roofs;
                }
            require(map.intersects(p + 1.5 * up, p + 8.5 * up), "Open roof", p);
            if (u > 2. && u < horiz(end - start) - 2.)
                for (double d : {-1., 1.}) {
                    V q = p + 1.6 * up;
                    // At junctions a side has to be either solid or another supported lane.
                    if (!map.intersects(q, q + d * 1.95 * side)) {
                        V r = p + d * 1.95 * side;
                        require(map.below(r + .35 * up, .70).supports() &&
                                    map.intersects(r + 1.6 * up, r + 9. * up),
                                "Side gap", r);
                    } else
                        ++sides;
                }
        }
    };
    aisle({4330.22, 0, -1213.59}, {4405.99, 0, -1244.96},
          {{0, 11.56}, {25, 11.49}, {53, 11.05}, {73, 10.8}, {82, 10.72}}, 12.2, 76.4, -2., 84.);
    aisle(
        {4353.38, 0, -1223.14}, {4523.64, 0, -1160.18},
        {{0, 11.49}, {8, 11.4}, {30, 10.78}, {64, 9.98}, {86, 9.84}, {144, 9.0}, {171, 8.76}, {181.53, 8.53}},
        3.9, 181.1, 0., 181.53);
    aisle({4397.29, 0, -1241.27}, {4414.2, 0, -1204.05}, {{0, 10.8}, {18, 10.53}, {41, 9.98}}, 1.63, 40.5, 0.,
          40.88);
    aisle({4414.2, 0, -1204.05}, {4405.92, 0, -1182.58}, {{0, 9.98}, {6, 10.03}, {23, 10.19}}, 0., 0., 0.,
          25.);
    aisle({4353.94, 0, -1202.18}, {4360.78, 0, -1220.21}, {{0, 11.14}, {10, 11.33}, {19.28, 11.4}}, 10.4,
          17.55, -2., 19.28);
    aisle({4506.92, 0, -1144.46}, {4513.89, 0, -1163.75}, {{0, 8.42}, {8, 8.68}, {13, 8.76}, {20.51, 8.76}},
          7.85, 18.86, -2., 20.51);
    aisle({4523.64, 0, -1160.18}, {4531.09, 0, -1158.14}, {{0, 8.53}, {7.72, 8.16}}, 0., 0., 0., 10.);
    std::cout << sweeps << " sweeps, " << levels << " supports, " << roofs << " panes, " << sides
              << " sides\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
