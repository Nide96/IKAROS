// CPU regression. Exercise the real Paris collision mesh and Sport controller.
#include "verrieres_reference.hpp"
#include "trial_log.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>

using namespace ik;
namespace {
constexpr int course = 16;
const auto &track = cityTrials.at(course);

void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void geometry() {
    require(track.circuit() && std::string_view(track.key) == "verrieres-sport-v1", "circuit identity");
    require(track.site == passage_site::panoramas && trialAt(0, track.site) == 7, "Panoramas sprint lost");
    require(trial::atPad(0, track.site, course) == course, "selected circuit lost at shared pad");
    require(glm::dot(cityTrials.at(trialAt(0, passage_site::verdeau)).forward, track.normal(2)) < -.95,
            "Verdeau should run against the original sprint");
    require(track.markCount() == 8 && std::abs(track.length() - 400.06) < .5, "unexpected layout");
    require(track.medals.award(42.225) == Medal::Silver, "Sport medal calibration");
    const auto &map = perthMap(true);
    for (size_t i = 1; i < verrieres::nodes.size(); ++i)
        require(!map.intersects(verrieres::nodes[i - 1], verrieres::nodes[i], V(.25)),
                "centreline obstructed");
    constexpr std::array timing{0, -1, 1, -1, -1, 2, -1, 3};
    for (int i = 0; i < track.markCount(); ++i) {
        const auto p = track.mark(i), axis = track.markNormal(i);
        const int gate = track.timedGate(i);
        require(gate == timing[i] && std::abs(glm::length(axis) - 1.) < 1.e-8, "bad marker");
        if (gate >= 0)
            require(track.markForGate(gate) == i && track.gates[gate] == p && track.normal(gate) == axis,
                    "timing gate and marker disagree");
        // Sweep full radii, not just the centre. Check lintels and the Jouffroy handrail.
        for (int ray = 0; ray < 64; ++ray) {
            double a = glm::two_pi<double>() * ray / 64.;
            V edge = p + track.markRadius(i) * (cos(a) * up + sin(a) * glm::cross(axis, up));
            require(!map.intersects(p, edge, V(.25)), "marker obstructed");
        }
    }
    for (int sector = 0; sector < 3; ++sector) {
        V start = track.startPosition(sector), gate = track.gates[sector];
        require(!map.intersects(start, gate, V(.25)) && !track.outside(start) &&
                    std::abs(track.station(gate) - track.station(start) - 3.) < 1.e-6,
                "unsafe restart position");
    }
    for (auto [i, via] : {std::pair{2, 5}, {3, 9}, {4, 13}, {5, 17}})
        require(track.circuitGuidance(track.mark(i - 1), i) == verrieres::nodes[via] &&
                    track.circuitGuidance(verrieres::nodes[via], i) == track.mark(i),
                "blind turn guidance");
}
void navigation() {
    TrialClock clock;
    clock.begin(course);
    for (auto [i, via] : {std::pair{2, 5}, {3, 9}, {4, 13}, {5, 17}}) {
        clock.checkpoint = i;
        V eye = verrieres::point(verrieres::distance[via] - 3.);
        V forward = glm::normalize(verrieres::flat(verrieres::nodes[via] - eye));
        trial::CircuitCue cue(clock, eye, forward);
        const bool street = i == 2 || i == 5;
        require(cue.waypoint && cue.crossing() == street && cue.gap < 3.1, "bad turn or street cue");
        if (street)
            require(std::string_view(cue.steering()) == tr("Survole la rue", "Cross the street"),
                    "do not turn into traffic");
    }
    for (int first = 1; first <= 2; ++first) {
        clock.begin(course, first);
        require(track.markCount() - clock.nextMark() == (first == 1 ? 6 : 3) &&
                    std::lround(track.length(first)) == (first == 1 ? 234 : 80) &&
                    std::string_view(track.hint(first)) != track.hint(),
                "restart briefing still describes the full route");
    }
}
void timing() {
    TrialClock clock;
    clock.begin(course);
    auto cross = [&](int i, V offset = V(0.), double halfStep = .05) {
        const V p = track.mark(i) + offset, d = halfStep * track.markNormal(i);
        return clock.advance(p - d, p + d, i + 1., .01);
    };
    require(!cross(0, V(0.), -.05) && !clock.nextMark(), "reverse entry counted");
    require(cross(0, V(0.), 1.6), "teleport accepted");
    for (int i = 0; i < track.markCount(); ++i) {
        require(clock.nextMark() == i, "unexpected next marker");
        require(cross(i, (track.markRadius(i) + .05) * up), "outside hoop accepted");
        if (i + 1 < track.markCount())
            require(cross(i + 1), "skipping a marker accepted");
        const int previous = clock.next;
        require(!cross(i) && std::abs(clock.lastMark - (i + .995)) < 1.e-8, "marker interpolation");
        require(clock.next == previous + (track.timedGate(i) >= 0), "unexpected timing advance");
        if (!i) {
            V p = verrieres::point(-1.6);
            require(clock.advance(p, p, 1., .01), "backtracking accepted");
            for (V outside : {2.1 * track.right(), 2.5 * up})
                require(clock.advance(p, track.mark(0) + outside, 1., .01), "left corridor");
        }
    }
    require(clock.complete() && clock.nextMark() == 8 && clock.cleared() == 3, "missing finish");
    for (int i = 0; i < 3; ++i)
        require(std::abs(clock.split[i] - (i == 1 ? 3. : 2.)) < 1.e-8, "untimed marker altered splits");
    clock.begin(course, 1);
    require(clock.first == 1 && clock.nextMark() == 2 && clock.start < 0 && clock.lastMark < 0,
            "dirty restart");
    require(!cross(2), "failed restart");
    const V cut = (verrieres::nodes[9] + verrieres::nodes[13]) * .5 - track.markNormal(2) * 4.;
    require(clock.advance(cut, cut, 3., .01), "Jouffroy shortcut accepted");
}
void fly(int sector, std::ostream *trace = nullptr) {
    Flight f;
    if (trace) {
        std::ifstream config("flight.cfg");
        require(config && f.c.load(config), "invalid flight.cfg");
        *trace << "frame,seconds,x,y,z,qw,qx,qy,qz,marks,split1,split2,split3\n"
               << std::fixed << std::setprecision(9);
    } else if (!sector) {
        f.launchTrial(course);
        for (int tick = 0; tick < 480 && !f.crashed; ++tick)
            f.tick({-1., 0., 0., 0.});
        require(f.crashed && !f.done && !f.rush.nextMark(), "hard landing accepted");
    }
    f.launchTrial(course, sector);
    require(!f.crashed && !f.done && f.rush.nextMark() == track.markForGate(sector) &&
                f.a.p == track.startPosition(sector),
            "restart after impact");
    f.continuousTraffic = f.liveTraffic = true;
    f.actorLight = 1;
    f.actorWeather = 0;
    Log log;
    Sticks u{};
    for (int tick = 0; tick < 60 * 480 && !f.done && !f.crashed && !f.drillMiss; ++tick) {
        if (tick % 8 == 0)
            u = referenceVerrieres(f, .74);
        f.tick(u);
        if (!trace)
            log.push(f, u);
        else if (tick % 8 == 7 || f.done) {
            // Same post-step pose as Pilot::advanceTrial(input, 8), including a partial final frame.
            const auto &p = f.a.p;
            const auto &q = f.a.q;
            require(f.mode == SPORT && f.wind == V(0.) && f.rush.active, "invalid Sport conditions");
            *trace << tick / 8 << ',' << f.flying << ',' << p.x << ',' << p.y << ',' << p.z << ','
                   << q.w << ',' << q.x << ',' << q.y << ',' << q.z << ',' << f.rush.nextMark();
            for (double t : f.rush.split)
                *trace << ',' << t;
            *trace << '\n';
        }
    }
    require(f.done && !f.crashed && !f.drillMiss && f.rush.complete() && f.rush.nextMark() == 8 &&
                f.rush.cleared() == 3, "Sport flight failed");
    if (trace) {
        for (double t : f.rush.split)
            require(std::isfinite(t) && t > 0., "invalid sector time");
        require(std::abs(trial::total(f.rush.split) - f.rush.elapsed(f.flying)) < 1.e-8, "timing mismatch");
        return;
    }
    auto ghost = trial::fromLog(log, course, f.rush.split);
    require(bool(ghost) == (sector == 0), "ghost eligibility");
    if (sector)
        return;
    log.assisted = true;
    require(!trial::fromLog(log, course, f.rush.split), "assisted ghost accepted");
    auto interrupted = *ghost;
    interrupted.frames.pop_back();
    require(!interrupted.validate(), "unfinished ghost accepted");
    // Interpolate an excursion over the stair hoop. All four timing gates are still valid.
    for (auto &frame : ghost->frames)
        frame.p.y += 1.3 * std::max(0., 1. - glm::distance(frame.p, track.mark(3)) / 3.);
    require(!ghost->validate(), "ghost missing stair marker accepted");
}
} // namespace
int main(int argc, char **argv) try {
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        std::ofstream trace(argv[2]);
        require(bool(trace), "cannot open trace");
        trace.imbue(std::locale::classic());
        fly(0, &trace);
        trace.close();
        require(bool(trace), "incomplete trace");
        return 0;
    }
    geometry();
    navigation();
    timing();
    for (int sector = 0; sector < 3; ++sector)
        fly(sector);
    std::cout << "Les Trois Verrières: " << track.length()
              << " m, 8 markers, 3 Sport starts, ghosts checked\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << "Les Trois Verrières: " << e.what() << '\n';
    return 1;
}
