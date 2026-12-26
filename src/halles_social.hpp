#pragma once
#include "street_motion.hpp"

// Local pedestrian traffic between Les Halles and the Seine. The station
// worker and fixed-step contacts query the same absolute clock. No allocation,
// map queries or state shared between cameras. See docs/v79/halles-social.md.
namespace ik::halles_social {
enum class View { Street, TransverseSpan, SouthShops, NorthBalcony };
struct Way {
    paris_walk::Course route;
    double pace;
    View view = View::Street;
};
// Local metre axes from OSM and the as-built Forum. The centimetre profiles
// use the collision surface, cross-checked outdoors against IGN LiDAR HD.
// clang-format off
inline constexpr Way ways[]{
    // Marguerite-de-Navarre
    {{{4151.100000f, -358.000000f}, {0.28670628f, 0.95801853f}, 14.30f, 1.20f, 4, 0, 8, 0.78f, 1.20f, false}, 1.39},
    // Ferronnerie
    {{{4166.600000f, -356.800000f}, {0.98469798f, 0.17426957f}, 100.13f, 1.35f, 20, 8, 13, 0.81f, 3.20f, false}, 1.24},
    // Sainte-Opportune
    {{{4213.000000f, -335.000000f}, {-0.21206448f, 0.97725568f}, 40.93f, 1.21f, 10, 21, 11, 0.79f, 3.20f, false}, 1.28},
    // Saint-Denis (south)
    {{{4257.600000f, -257.700000f}, {-0.30743048f, 0.95157054f}, 60.11f, 1.20f, 12, 32, 10, 0.78f, 3.20f, false}, 1.34},
    // Châtelet, west
    {{{4199.200000f, -74.700000f}, {-0.37720747f, 0.92612878f}, 35.52f, 1.24f, 10, 42, 13, 0.81f, 3.20f, false}, 1.08},
    // Pierre-Lescot
    {{{4250.000000f, -440.600000f}, {0.31861639f, -0.94788375f}, 50.22f, 1.22f, 12, 55, 6, 0.80f, 3.20f, false}, 1.43},
    // Upper walkway
    {{{4165.181880f, -536.765271f}, {0.94215286f, 0.33518351f}, 36.00f, 0.92f, 9, 61, 2, 0.50f, 3.20f, true}, 1.15},
    // Lower patio
    {{{4157.469020f, -518.068967f}, {0.94215286f, 0.33518351f}, 23.00f, 1.25f, 8, 63, 2, 0.81f, 3.20f, true}, 1.01},
    // Transverse span, u = 14.8, clear of the two stair landings.
    {{{4164.804023f, -554.200501f}, {-0.33518351f, 0.94215286f}, 41.00f, 1.25f, 12, 65, 2, 0.81f, 3.20f, true}, 1.14, View::TransverseSpan},
    // South shop windows at deck level, v = 41.2.
    {{{4136.901204f, -505.007385f}, {0.94215286f, 0.33518351f}, 31.00f, 1.24f, 10, 67, 2, 0.81f, 3.20f, true}, 1.04, View::SouthShops},
    // Recessed north balcony, v = -33.8. Single file between the piers and the glass.
    {{{4164.866426f, -574.663299f}, {0.94215286f, 0.33518351f}, 21.00f, 0.73f, 6, 69, 2, 0.31f, 3.20f, true}, 0.98, View::NorthBalcony},
};
inline constexpr paris_walk::Knot grades[]{
    {-120, 861, 862}, {80, 861, 862}, {300, 860, 857}, {590, 854, 851}, {660, 853, 846},
    {800, 843, 836}, {930, 843, 837}, {1550, 861, 853},
    {-135, 859, 858}, {1996, 869, 867}, {3886, 877, 879}, {4076, 878, 877}, {4236, 877, 876},
    {4546, 877, 876}, {5447, 874, 879}, {5807, 873, 878}, {7107, 884, 886}, {7477, 887, 891},
    {7967, 886, 887}, {9408, 886, 886}, {10148, 883, 883},
    {-121, 877, 875}, {-71, 879, 875}, {29, 884, 879}, {169, 886, 881}, {1647, 896, 889},
    {1937, 891, 891}, {3205, 901, 902}, {3585, 901, 905}, {3964, 902, 905}, {4014, 901, 906},
    {4214, 896, 901},
    {-120, 927, 922}, {220, 924, 920}, {890, 926, 930}, {1300, 932, 932}, {1890, 934, 935},
    {2270, 933, 933}, {2860, 938, 933}, {3581, 935, 937}, {5181, 930, 926}, {6131, 921, 923},
    {-124, 928, 927}, {26, 927, 928}, {706, 918, 920}, {816, 917, 920}, {1596, 921, 925},
    {1926, 923, 923}, {2216, 920, 917}, {2546, 912, 909}, {2656, 909, 910}, {2836, 911, 912},
    {2936, 909, 913}, {3276, 909, 906}, {3676, 911, 908},
    {-122, 814, 808}, {2426, 820, 816}, {3525, 829, 824}, {4195, 836, 833}, {4784, 838, 835},
    {5144, 838, 834},
    {-92, 920, 920}, {3692, 920, 920},
    {-125, 112, 112}, {2425, 112, 112},
    {-125, 920, 920}, {4225, 920, 920},
    {-124, 920, 920}, {3224, 915, 915},
    {-73, 1409, 1409}, {2173, 1409, 1409},
};
// clang-format on
inline constexpr float horizon = 150.f;
inline constexpr unsigned waySeed(unsigned i) {
    return 1912319u + i * 1201u;
}
struct Flight {
    F2 edge, axis; // upper edge, downhill
    float top, bottom, run, radius;
    unsigned steps, above, below, people;
    double pace;
    float tread() const { return run / steps; }
    float start() const { return -.5f * (above * tread() - float(pi) * radius); }
    float length() const { return run - start() + .5f * (below * tread() - float(pi) * radius); }
    bool nearby(F eye, float r) const {
        return glm::distance(F2(eye.x, eye.z), edge + .5f * run * axis) <= r + run + 2.f;
    }
};
// Integer numbers of steps around either landing keep the phase locked
// on both flights, including after a long flight or a backwards seek.
// Edges from paris_canopee.py (v -19 and 31) and paris_navarre.py
// (u -1.25, v -1.6). Keep the eastern two lanes open for the FPV dive.
inline constexpr Flight flights[]{
    {{4168.90327f, -557.51843f}, {.94215286f, .33518351f}, 9.2f, 1.12f, 15.15f, .71f, 41, 20, 53, 8, .653},
    {{4152.14409f, -510.41079f}, {.94215286f, .33518351f}, 9.2f, 1.12f, 15.15f, .71f, 41, 20, 53, 8, .701},
    {{4148.00413f, -362.48895f}, {-.27827721f, -.96050081f}, 8.67f, 3.27f, 10.8f, .95f, 30, 21, 15, 6, .677},
};

inline bool near(bool paris, F eye, float radius) {
    if (!paris || eye.x < 4120.f - radius || eye.x > 4290.f + radius || eye.z < -576.f - radius ||
        eye.z > -22.f + radius || eye.y < 1.f - radius || eye.y > 14.1f + radius)
        return false;
    for (const auto &w : ways)
        if (paris_walk::nearCourse(w.route, eye, radius))
            return true;
    for (const auto &f : flights)
        if (f.nearby(eye, radius))
            return true;
    return false;
}

// From gallery to patio on one side of the centre rail and back on the
// opposite side. There is real walking space at both ends of each flight.
// Keep the original tread geometry and match the walk to it, one foot per
// tread. The forward ankle sits 7 cm behind the centre of its shoe.
inline void stairs(unsigned bank, unsigned j, double seconds, auto callback) {
    const auto &f = flights[bank];
    const unsigned seed = 1937411u + 761u * bank + 47u * j;
    const float tread = f.tread();
    const double lap = (2 * f.steps + f.above + f.below) * double(tread);
    double s = f.pace * seconds + (lap / f.people) * (j + .28 * unit(seed));
    double d = s - lap * std::floor(s / lap);
    auto path = paris_walk::track(f.length(), f.radius, float(d));
    float u = f.start() + path.along;
    F2 side(-f.axis.y, f.axis.x);
    F2 point = f.edge + u * f.axis + path.lane * side;
    F2 forward = f.axis * path.dx + side * path.dy;
    // The treads descend in increasing local u. Heel height follows the
    // continuous line through their centres between the two level landings.
    float station = u + .07f * path.dx - .5f * tread;
    const float slope = (f.bottom - f.top) / f.run;
    float grade = station > 0 && station < f.run ? slope : 0.f;
    float height = std::clamp(f.top + slope * station, f.bottom, f.top);
    if (bank == 2) {
        // Navarre. The metal tread is 12 mm above the floor, the street
        // slopes away from the top and the path narrows at the west jamb.
        height += .012f * float(sm(-.2, 0., u) * (1. - sm(f.run, f.run + .24, u))) -
                  .044f * float(sm(.18, 1.04, -u));
        point += side * (.23f * float(sm(.04, .70, -u)));
    }
    paris_walk::Place p{{point.x, height, point.y},
                        {forward.x, 0, forward.y},
                        {f.axis.x * grade, 0, f.axis.y * grade},
                        f.pace};
    auto &m = p.manner;
    m = paris_walk::manner(seed, seconds, 1.);
    m.phone = false;
    m.stairStride = 2.f * tread / paris_walk::scaleFor(seed);
    m.swing *= .54f;
    m.lookUp -= float(.19 * sm(0., 1., std::min(u, f.run - u))) * (path.dx > 0 ? 1.f : -.48f);
    m.gaze *= .57f;
    double cycles = (s + f.start() + (paris_walk::gesture::stance - .5) * tread + .07) / (2. * tread);
    double walk = (cycles - unit(seed + 18)) * paris_walk::scaleFor(seed) * paris_walk::strideFor(seed);
    callback(p, walk, seed, true);
}

// People keep right on both legs. On the way back from the window they
// face the patio across the railing. The west side of the transverse span
// instead faces the garden. A brief queue is not an invitation to browse.
inline void browse(paris_walk::Place &p, const Way &w, unsigned seed) {
    auto &m = p.manner;
    const bool outward = glm::dot(F2(p.forward.x, p.forward.z), w.route.axis) > 0;
    const bool glass = (w.view == View::SouthShops && outward) || (w.view == View::NorthBalcony && !outward);
    const bool garden = w.view == View::TransverseSpan && outward;
    const float rest = (1.f - m.moving) * (1.f - p.yielding);
    m.phone = false;
    // The head turns first. Pivot the torso only as the feet come to rest.
    const float turn = .57f * rest * rest;
    p.forward = cosf(turn) * p.forward + sinf(turn) * glm::cross(p.forward, F(0, 1, 0));
    m.gaze = std::lerp(m.gaze, .94f + .12f * m.weight, rest);
    const float tilt = glass ? .11f : garden ? .02f : w.view == View::NorthBalcony ? -.36f : -.53f;
    m.lookUp = std::lerp(m.lookUp, tilt + .09f * m.breath, rest);
    // Some shoppers indicate a display to a companion, who can still nod
    // in reply. A person looking down from the railing lowers their arms.
    const float point = glass && (seed & 1u) ? .65f + .27f * m.emphasis : 0.f;
    m.gesture = std::lerp(m.gesture, point, rest);
}

inline void visit(bool paris, F eye, double seconds, float limit, auto callback) {
    if (!near(paris, eye, limit))
        return;
    for (unsigned i = 0; i < std::size(ways); ++i) {
        const auto &w = ways[i];
        const auto &c = w.route;
        if (!paris_walk::nearCourse(c, eye, limit))
            continue;
        const unsigned first = waySeed(i);
        paris_walk::circuit(
            eye, seconds, limit, c.length, c.radius, c.room, c.people, first, 41u, unit(first), w.pace,
            c.covered, [&](paris_walk::Track path) { return paris_walk::position(c, path, grades); },
            [&](paris_walk::Place p, double walk, unsigned seed, bool covered) {
                auto &m = p.manner;
                float rest = 1.f - m.moving;
                const unsigned member = (seed - first) / 41u;
                const bool pair = member % 5 == 0 ? member + 1 < unsigned(c.people) : member % 5 == 1;
                // Waiting friends point towards the exits, while their
                // companions acknowledge the direction. At street level
                // unaccompanied shoppers face the shop windows or read a
                // message. Stay on the same actor clock during every stop.
                if (w.view != View::Street) {
                    browse(p, w, seed);
                } else if (i == 0 || i == 5 || i == 6) {
                    if (pair) {
                        float sign = member % 5 ? -1.f : 1.f;
                        m.lookUp += rest * .23f;
                        m.gaze = std::lerp(m.gaze, sign * .87f, rest * .67f);
                        if (sign > 0) {
                            m.gestureSide = 1;
                            m.gesture = std::max(m.gesture, rest * (.78f + .18f * m.emphasis));
                        }
                    } else if (member % 5 == 2) {
                        m.phone = true;
                        m.gesture = rest;
                        m.lookUp -= rest * .24f;
                    }
                } else if (!pair && !m.phone) {
                    m.gaze = std::lerp(m.gaze, 1.03f, rest);
                    m.lookUp += rest * (i == 4 ? .33f : .11f);
                }
                callback(p, walk, seed, covered);
            },
            c.clearance);
    }
    for (unsigned bank = 0; bank < std::size(flights); ++bank) {
        if (!flights[bank].nearby(eye, limit))
            continue;
        for (unsigned j = 0; j < flights[bank].people; ++j)
            stairs(bank, j, seconds, [&](const auto &p, double walk, unsigned seed, bool covered) {
                F delta = p.point - eye;
                if (glm::dot(delta, delta) <= limit * limit)
                    callback(p, walk, seed, covered);
            });
    }
}
} // namespace ik::halles_social
