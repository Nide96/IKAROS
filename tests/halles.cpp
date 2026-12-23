// Functional checks only. These use the flight BVH and road registry, not a graphics API.
#include "halles_course.hpp"
#include "paris_traffic.hpp"
#include <iostream>

using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static V local(double u, double v, double y, bool church = false) {
    double a = church ? .157 : .3418;
    return {(church ? 4008. : 4146.) + u * cos(a) - v * sin(a), y,
            (church ? -704. : -545.5) + u * sin(a) + v * cos(a)};
}

// Check the lens and the actual trajectory. Removing a walkway would make a
// no-crash test pass, so sample both its top and the lower floor in flight.
static void fly(const Perth &map, std::ostream *trace) {
    halles_course::Course course;
    auto f = course.launch();
    check(f.grounded && f.paris && f.departure == halles_course::site && f.liveTraffic, "Garden start");
    if (trace)
        *trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    int gallery = 0, transverse = 0;
    bool entry = false, exit = false, forecourt = false, north = false, tower = false, returnToGarden = false;
    for (int i = 0; i < halles_course::frames; ++i) {
        const auto *zone = course.zone();
        const auto u = course.advance(f);
        const auto p = course.local(f);
        check(f.mode == ACRO && f.liveTraffic && !f.crashed && !f.grounded && f.a.rpm > 0 &&
                  std::abs(f.flying - (i + 1) / 60.) < 1.e-6,
              "Invalid Acro state");
        if (trace) {
            freestyle::Sample{f, u, zone}.write(*trace, i);
            *trace << '\n';
        }
        if (std::abs(p.z - 5.) < .25 && p.y < 14 && p.x > 5)
            entry |= map.below({f.a.p.x, 40., f.a.p.z}, 40.).point.y > 16.;
        bool first = p.z > 39 && p.z < 45 && p.x > .25 && p.x < 3.35;
        bool second = p.z > 12.5 && p.z < 17 && p.x > -8 && p.x < -4;
        if ((first || second) && p.y < 7) {
            auto bridge = map.below({f.a.p.x, 10., f.a.p.z}, 10.);
            auto floor = map.below(f.a.p, 10.);
            check(bridge.supports() && abs(bridge.point.y - 9.2) < .02 && floor.supports() &&
                      abs(floor.point.y - 1.12) < .02,
                  "Missing bridge or sunken patio");
            (first ? gallery : transverse)++;
        }
        exit |= transverse && p.z < -5. && p.y > 11. && p.y < 14.;
        forecourt |= exit && p.x < -62 && p.y < 15. && p.z < -118.;
        north |= forecourt && p.x < -140. && p.y > 54. && p.z < -108.;
        tower |= north && p.z < -199. && p.y > 45.;
        returnToGarden |= tower && p.x > 3 && p.z > -69. && p.y < 20.;
    }
    check(entry && gallery > 20 && transverse > 30 && returnToGarden, "Incomplete Halles flight");
    std::cout << halles_course::frames << " simulated frames, contacts on, " << gallery << " + " << transverse
              << " frames under the walkways\n";
}

int main(int argc, char **argv) {
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        check(bool(trace), "Cannot create flight trace");
    }
    const auto &map = perthMap(true);
    // Cold start at site 21. Exercise the synchronous contact path while
    // the remaining local geometry can still be building on another core.
    fly(map, trace.is_open() ? &trace : nullptr);
    int checks = 0;
    auto crossing = [&](V start, V end, bool expected) {
        check(map.intersects(start, end, V(hull, foot, hull)) == expected, "Unexpected FPV contact");
        check(map.intersects(end, start, V(hull, foot, hull)) == expected, "Asymmetric FPV contact");
        checks += 2;
    };
    // Same segments and aircraft extents as the 0.21 audit. Three unobstructed
    // low approaches, with positive controls inside the shell and the tower.
    for (double z : {-6., 0., 6.})
        for (double h : {12., 15., 18., 21., 27.})
            crossing({4139. - .33 * z, h, -548.333333 + z}, {4191. - .33 * z, h, -531. + z},
                     h == 18. || h == 21.);
    for (double h : {10., 12., 16., 18., 21.})
        crossing({4177., h, -535.}, {4203., h, -526.}, h == 21.);
    for (double h : {36., 45., 51.})
        for (double z : {-710.5, -713.5, -715.5})
            crossing({3996., h, z}, {4024., h, z}, true);
    for (double h : {34., 40., 42., 48., 57.})
        crossing({4052., h, -666.}, {4052., h, -728.}, h < 57.);

    // Check an uninterrupted line from the new launch site to Lescot.
    check(parisSites.size() >= 21 &&
              horiz(parisSites[halles_course::site].probe - local(-133.5, 4.6, 0.)) < .02,
          "Les Halles must keep its saved launch index");
    auto pad = map.below(parisSites[halles_course::site].probe, 400.);
    check(pad.supports() && abs(pad.point.y - 9.16645) < .02, "Garden launch pad");
    crossing(pad.point + .50 * up, local(-133.5, 4.6, 15.), false);
    crossing(local(-133.5, 4.6, 12.8), local(119., 5., 12.8), false);
    crossing(local(-133.5, 5., 15.), local(119., 5., 15.), false);

    auto below = [&](V p, double height, bool landing = false) {
        auto hit = map.below(p, 400.);
        check(hit && abs(hit.point.y - height) < .085, "Height out of tolerance");
        if (landing)
            check(hit.supports(), "Invalid landing normal");
    };
    // Three different contacts at the same XZ. A height field alone cannot
    // represent a flight under the roof, the bridge and the lower patio.
    below(local(32., 1.8, 390.), 21.212);
    below(local(32., 1.8, 12.), 9.20, true);
    below(local(32., 1.8, 7.), 1.12, true);
    below(local(27., 9., 10.), 1.12, true);
    for (auto q : {local(-79., -65., 12.), local(-65.5, 60., 12.)}) {
        auto access = map.below(q, 16.);
        check(access && access.point.y > 1. && access.point.y < 7., "Garden access closed or missing");
    }
    for (auto q : {local(-160., -37., 16.), local(-122., -28., 16.)}) {
        auto s = map.below(q, 12.);
        check(s.supports() && s.kind == Site::Terrain, "Missing garden lawn");
    }
    below(local(-120., -74., 17.), 8.22, true);
    below(local(-120., -71., 17.), 8.59, true);
    below(local(-108., -66., 17.), 8.97, true);
    below(local(-119.32, -66.64, 17.), 11.95);
    below(local(7., -11., 390., true), 60.16);
    below(local(7., 12., 390., true), 39.43);
    below(local(48.46, 1.75, 390., true), 69.64);
    below(local(38.3, 13.95, 390., true), 41.35);
    below(local(39., -10.8, 390., true), 41.39);
    // At low altitude the projecting apse piers need a continuous plinth.
    // Probe only the outer metre so that the chapels cannot mask a gap.
    for (auto pier : {local(85.25, -14.69, 0., true), local(91.22, -4.1, 0., true),
                      local(93.13, 9.73, 0., true), local(85.17, 19.74, 0., true)}) {
        V radial = glm::normalize(pier - local(72.6, 2.49, 0., true));
        for (double y : {21.5, 23.5, 25.5, 28.5, 31.5})
            crossing(pier + y * up + 1.6 * radial, pier + y * up + .4 * radial, true);
    }

    // Retain the surrounding roads. The decommissioned service loop must
    // never reappear on the pedestrian promenade, including parked vehicles.
    const auto &net = roadTraffic(true);
    unsigned around = 0;
    for (int t = 0; t < 180; ++t)
        net.visit(F(4119.34f, 9.f, -619.73f), t, 225.f, [&](const ParisTraffic::Pose &, float d2) {
            ++around;
            check(d2 > 6.f * 6.f, "Service vehicle in the pedestrian garden");
        });
    check(around > 0, "Surrounding traffic unexpectedly missing");
    if (trace.is_open())
        check(bool(trace.flush()), "Incomplete flight trace");
    std::cout << checks << " swept FPV segments, 3 patio levels, garden, church, traffic OK\n";
}
