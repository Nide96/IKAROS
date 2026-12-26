// Both directions through the three passages, with the production Acro PID and contacts.
#include "boulevards_course.hpp"
#include <iostream>

using namespace ik;
using boulevards_course::Course;

namespace {
// Interior axes from OSM, with a split at both landings of the ten steps.
// Do not derive these gates or these ground levels from the controller keys.
enum Leg {
    SaintMarc,
    Porch,
    Panoramas,
    Boulevard,
    Jouffroy,
    Upper,
    Steps,
    Lower,
    North,
    Bateliere,
    Verdeau,
    Elbow,
    Faubourg
};
constexpr V axis[]{{3796.21, 9.87, -1468.56},   {3797.01, 9.88, -1473.41},   {3801.14, 10.05, -1498.36},
                   {3821.50, 10.77, -1601.77},  {3828.79, 10.38, -1635.93},  {3851.94, 9.86, -1721.68},
                   {3848.666, 9.86, -1722.388}, {3845.147, 8.21, -1723.149}, {3841.86, 8.21, -1723.86},
                   {3852.00, 7.41, -1765.64},   {3854.15, 7.07, -1777.05},   {3863.83, 6.24, -1846.86},
                   {3871.52, 5.88, -1852.49},   {3874.35, 5.84, -1854.56}};
constexpr size_t legs = std::size(axis) - 1;
struct Roof {
    const char *name;
    Leg leg;
    double start, end, ridge;
    int minimum;
};
// Exclude porch roofs and the masonry joining the two naves of Jouffroy.
constexpr Roof roofs[]{{"Panoramas", Panoramas, 13.5, 91., 19.73, 870},
                       {"Jouffroy", Jouffroy, 23.5, 87., 21.42, 740},
                       {"Jouffroy nord", North, 3.2, 32.3, 17.64, 320},
                       {"Verdeau", Verdeau, 19.2, 55.8, 18.32, 400}};

// Centres of the fascia boards from paris_boulevards_boutiques.py.
// Check the lens and the line of sight up to the shopfront, not text rendering.
struct Sign {
    const char *name;
    V centre;
};
constexpr Sign signs[]{{"Stern", {3805.17, 13.19, -1526.95}},
                       {"Grévin", {3843.12, 13.03, -1682.04}},
                       {"Pain d’Épices", {3843.11, 12.95, -1695.91}},
                       {"Librairie du Passage", {3844.40, 11.10, -1727.92}},
                       {"Librairie JN Santon", {3860.58, 9.59, -1811.25}},
                       {"Librairie Farfouille", {3860.32, 9.32, -1833.74}}};

struct Position {
    size_t leg;
    V ground;
    double drift, station;
};
Position project(V p) {
    Position best{0, {}, 1.e6, 0.};
    for (size_t j = 0; j < legs; ++j) {
        const auto d = axis[j + 1] - axis[j];
        const double length = horiz(d);
        const auto direction = V(d.x, 0., d.z) / length;
        const double station = clamp(glm::dot(p - axis[j], direction), 0., length);
        const auto q = axis[j] + d * (station / length);
        const double drift = horiz(p - q);
        if (drift < best.drift)
            best = {j, q, drift, station};
    }
    return best;
}
} // namespace

int main(int argc, char **argv) try {
    static_assert(Course::frames == 192 * 60);
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        if (!trace)
            throw std::runtime_error("Cannot open trace");
        trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    }

    Course course;
    auto f = course.launch();
    if (!f.grounded || !f.paris || !f.liveTraffic || glm::distance(f.a.p, V(3796.36, 9.95, -1469.47)) > .10)
        throw std::runtime_error("Wrong launch pad in rue Saint-Marc");
    const auto &map = perthMap(true);
    int roofChecks[std::size(roofs)][2]{};
    int framed[std::size(signs)]{};
    unsigned treads[2]{};
    size_t gate = 0;
    double length = 0., deviation = 0., lowest = 100., highest = 0.;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        const auto previous = f.a.p;
        const auto input = course.advance(f);
        const V p = f.a.p;
        const double delta = glm::distance(previous, p);
        if (!f.paris || !f.liveTraffic || f.mode != ACRO || f.crashed || f.grounded || f.inWater() ||
            !(f.a.rpm > 0 && delta < .15 && abs(f.flying - (i + 1) / 60.) < 1.e-6))
            throw std::runtime_error("Discontinuity in Acro flight");
        length += delta;
        // Approach gates 1..13, then 12..0 on the way back.
        if (gate < 2 * legs && horiz(p - axis[gate < legs ? gate + 1 : 2 * legs - gate - 1]) < .42)
            ++gate;
        const auto [leg, ref, offset, u] = project(p);
        const bool back = i >= Course::frames / 2;
        if (!back) {
            const auto view = freestyle::lens(f);
            for (size_t j = 0; j < std::size(signs); ++j) {
                const V to = signs[j].centre - p;
                const double distance = glm::length(to);
                if (distance > 2. && distance < 6. &&
                    glm::dot(to, view) > cos(glm::radians(23.)) * distance &&
                    !map.intersects(p, signs[j].centre - .25 * to / distance, V(.03)))
                    ++framed[j];
            }
        }
        deviation = std::max(deviation, offset);
        if (deviation > .27)
            throw std::runtime_error("Off axis at " + std::to_string(f.flying));
        if (leg == Boulevard || leg == Bateliere) {
            // Clear moving traffic between the two pavements.
            if (abs(u - horiz(axis[leg + 1] - axis[leg]) * .5) < 2. && p.y < ref.y + 3.5)
                throw std::runtime_error("Low street crossing");
        } else if (leg != SaintMarc && leg != Faubourg) {
            const auto side = glm::normalize(glm::cross(axis[leg + 1] - axis[leg], up));
            V sample = ref;
            // Keep the ground probe off the handrail and away from the risers.
            // Sample each tread on the right in the current direction of flight.
            if (leg == Steps) {
                const int k = std::min(9, int(u / .36));
                sample = glm::mix(axis[Steps], axis[Lower], (k + .5) / 10.) + (back ? -.60 : .60) * side;
                sample.y = axis[Upper].y - .165 * (k + 1);
                treads[back] |= 1u << k;
            }
            const auto floor = map.below(sample + .25 * up, .5);
            lowest = std::min(lowest, p.y - floor.point.y);
            highest = std::max(highest, p.y - floor.point.y);
            if (!floor.supports() || abs(floor.point.y - sample.y) > (leg == Steps ? .025 : .15) ||
                lowest < 1.25 || highest > 3.25 || (leg == Steps && p.y < ref.y + 1.75))
                throw std::runtime_error("Floor or clearance at " + std::to_string(f.flying));
            for (size_t k = 0; k < std::size(roofs); ++k) {
                const auto &r = roofs[k];
                if (leg != r.leg || u < r.start || u > r.end)
                    continue;
                V ridge = ref + (back ? -.55 : .55) * side;
                ridge.y = r.ridge;
                if (!map.intersects(ridge + .65 * up, ridge - 1.10 * up))
                    throw std::runtime_error("Missing glass roof at " + std::to_string(f.flying));
                ++roofChecks[k][back];
            }
        }
        if (trace.is_open()) {
            freestyle::Sample{f, input, zone}.write(trace, i);
            trace << '\n';
        }
    }
    if (trace.is_open() && !trace.flush())
        throw std::runtime_error("Incomplete trace");
    std::cout << Course::frames << " Acro frames, " << length << " m, " << gate << "/" << 2 * legs
              << " gates, max lateral error " << deviation << " m, clearance " << lowest << " to " << highest
              << " m\n";
    for (size_t k = 0; k < std::size(roofs); ++k) {
        const auto &r = roofs[k];
        std::cout << r.name << " roof probes " << roofChecks[k][0] << " northbound, " << roofChecks[k][1]
                  << " southbound\n";
        if (std::min(roofChecks[k][0], roofChecks[k][1]) < r.minimum)
            throw std::runtime_error("Incomplete traverse of one of the four roofs");
    }
    for (size_t j = 0; j < std::size(signs); ++j) {
        std::cout << signs[j].name << " framed at close range for " << framed[j] << " frames\n";
        if (framed[j] < 15)
            throw std::runtime_error(std::string("Missed view of ") + signs[j].name);
    }
    constexpr unsigned tenSteps = (1u << 10) - 1;
    if (gate != 2 * legs || treads[0] != tenSteps || treads[1] != tenSteps || length < 817. || length > 820.)
        throw std::runtime_error("Incomplete passage flight");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
