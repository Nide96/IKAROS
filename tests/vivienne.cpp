// Recorded by the same 480 Hz Acro controller used during a live inspection.
#include "vivienne_course.hpp"
#include <iostream>

using namespace ik;
using vivienne_course::Course;
namespace {
void crossSections() {
    const auto &map = perthMap(true);
    int sweeps = 0, floors = 0, sides = 0, panes = 0;
    auto require = [](bool ok, const char *what, V p) {
        if (!ok)
            throw std::runtime_error(std::string(what) + " at " + std::to_string(p.x) + ", " +
                                     std::to_string(p.y) + ", " + std::to_string(p.z));
    };
    auto span = [&](V a, V b, double first, double last, bool junction = false) {
        const double len = horiz(b - a);
        const V side = glm::normalize(glm::cross(b - a, up));
        for (double offset : {-.68, 0., .68})
            for (double h : {.42, 1.65, 2.45, 3.}) {
                V p = a + offset * side + h * up;
                V q = b + offset * side + h * up;
                for (int sense = 0; sense < 2; ++sense) {
                    Surface hit;
                    require(!map.intersects(p, q, V(hull, foot, hull), nullptr, &hit), "Obstruction", p);
                    std::swap(p, q);
                    ++sweeps;
                }
            }
        for (double u = first; u < len - last; u += .24) {
            V p = glm::mix(a, b, u / len);
            for (double d : {-.81, 0., .81}) {
                const auto q = p + d * side;
                auto ground = map.below(q + .27 * up, .50);
                require(ground.supports() && abs(ground.point.y - q.y) < .14, "Floor", q);
                ++floors;
            }
            if (junction && std::abs(u - 51.21) < 2.6)
                continue;
            for (double d : {-3.1, 3.1}) {
                const V q = p + 1.54 * up;
                require(map.intersects(q, q + d * side), "Side wall", q);
                ++sides;
            }
        }
    };
    auto glass = [&](V p, V axis, double a, double b, double top) {
        for (double s = a; s < b; s += .23)
            for (double d : {-.40, .40}) {
                V q = p + s * axis + d * glm::cross(axis, up);
                q.y = top;
                require(map.intersects(q + .76 * up, q - 1. * up), "Roof", q);
                ++panes;
            }
    };
    const V v(3644.31, 9.91, -1011.20), j(3676.31, 8.79, -1102.77), bank(3660.88, 9.91, -1058.60),
        c(3616.07, 9.67, -1019.29), r(3642.11, 9.47, -1089.88);
    auto dir = [](V a, V b) { return glm::normalize(V(b.x - a.x, 0, b.z - a.z)); };
    V n = dir(v, j), west = dir(j, {3625.47, 0, -1120.43}), east = dir(bank, {3690.29, 0, -1047.51}),
      north = dir(c, r), port = dir(r, {3612.80, 0, -1100.62});
    span(v - n, v + 89. * n, 1.14, .2, true);
    span(v + 89. * n, v + 91.52 * n - 1.12 * up, 1.5, 1.5);
    span(v + 91.52 * n - 1.12 * up, j, .1, 2.6);
    span(j, j + 54.85 * west - .06 * up, 2.65, 1.22);
    span(bank, bank + 32.48 * east + .59 * up, 2.63, 1.22);
    span(c - north, r - 2.4 * north, 1.28, 5.18);
    span(r + 2.4 * port, r + 27.28 * port - .62 * up, 5.17, 1.25);
    for (int step = 0; step < 7; ++step) {
        V q = v + (89.18 + .36 * step) * n - (.16 * (step + 1)) * up;
        require(abs(map.below(q + .19 * up, .4).point.y - q.y) < .02, "Step", q);
    }
    glass(v, n, 9., 25., 18.70);
    glass(v, n, 37., 42.8, 17.92);
    glass(v, n, 44., 84.6, 19.24);
    glass(v, n, 95., 99., 15.37);
    glass(j, west, 11., 43., 14.95);
    glass(bank, east, 3., 19., 17.91);
    glass(c, north, 9., 23., 20.78);
    glass(c, north, 43., 67., 20.84);
    glass(r, north, -2., 2., 23.96);
    require(map.intersects(r + 1. * up - 2. * port, r + 1. * up + 2. * port), "Missing plinth", r);
    std::cout << sweeps << " sweeps, " << floors << " floor samples, " << sides << " side contacts, "
              << panes << " roof probes, 7 treads, 1 plinth\n";
}
} // namespace

int main(int argc, char **argv) try {
    static_assert(Course::frames == 166 * 60);
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        if (!trace)
            throw std::runtime_error("Cannot open trace");
        trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    }

    // Independent checkpoints. Cross every threshold out and back, including
    // the two legs of the T junction and both openings of the Colbert drum.
    constexpr V marks[]{
        {3644.31, 0, -1011.20}, {3660.88, 0, -1058.60}, {3690.29, 0, -1047.51},
        {3693.08, 0, -1046.46}, {3690.29, 0, -1047.51}, {3660.88, 0, -1058.60},
        {3676.31, 0, -1102.77}, {3625.47, 0, -1120.43}, {3622.64, 0, -1121.42},
        {3625.47, 0, -1120.43}, {3676.31, 0, -1102.77}, {3644.31, 0, -1011.20},
        {3616.07, 0, -1019.29}, {3639.60, 0, -1083.08}, {3635.30, 0, -1092.38},
        {3617.43, 0, -1098.92}, {3614.61, 0, -1099.95}, {3617.43, 0, -1098.92},
        {3635.30, 0, -1092.38}, {3639.60, 0, -1083.08}, {3616.07, 0, -1019.29},
    };
    crossSections();
    Course course;
    auto f = course.launch();
    size_t gate = 0;
    double length = 0., nearest = 10.;
    V last = f.a.p;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        const auto input = course.advance(f);
        const V p = f.a.p;
        const double delta = glm::distance(last, p);
        if (!f.paris || !f.liveTraffic || f.mode != ACRO || f.crashed || f.grounded || f.inWater() ||
            !(f.a.rpm > 0 && delta < .15 && abs(f.flying - (i + 1) / 60.) < 1.e-6))
            throw std::runtime_error("Discontinuity in Acro flight");
        length += delta;
        last = p;
        nearest = std::min(nearest, horiz(p - V(3642.11, 0, -1089.88)));
        if (gate < std::size(marks) && horiz(p - marks[gate]) < .52)
            ++gate;
        if (trace.is_open()) {
            freestyle::Sample{f, input, zone}.write(trace, i);
            trace << '\n';
        }
    }
    if (trace.is_open() && !trace.flush())
        throw std::runtime_error("Cannot write trace");
    std::cout << Course::frames << " Acro frames, " << length << " m, " << gate << "/" << std::size(marks)
              << " gates, nearest approach to statue axis " << nearest << " m\n";
    return gate != std::size(marks) || nearest < 1.3 || nearest > 3.2;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
