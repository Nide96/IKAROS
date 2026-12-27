// CPU regression. Exercise the real Paris collision mesh and Sport controller.
#include "sentier_reference.hpp"
#include "trial_log.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <tuple>

using namespace ik;
namespace {
constexpr int course = 18;
const auto &track = cityTrials.at(course);

void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void geometry() {
    require(track.circuit() && std::string_view(track.key) == "sentier-sport-v1", "circuit identity");
    require(track.site == passage_site::grandCerf && trial::atPad(0, track.site, course) == course, "Grand-Cerf start");
    require(track.markCount() == 8 && std::abs(track.length() - 816.0) < .1, "unexpected layout");
    require(sentier::mark(3).y < 10. && sentier::mark(4).y > 12., "Palestro climb absent");
    require(track.medals.award(105.919) == Medal::Bronze && track.medals.award(94.5196) == Medal::Silver &&
                track.medals.award(88.4775) == Medal::Gold, "Sport medal calibration");
    // Match the rounded result shown by the HUD on both sides of each cut-off.
    for (auto [limit, inside, outside] : {std::tuple{88.5, Medal::Gold, Medal::Silver},
                                         {94.6, Medal::Silver, Medal::Bronze},
                                         {106., Medal::Bronze, Medal::None}})
        require(track.medals.award(limit + .0004) == inside && track.medals.award(limit + .0006) == outside,
                "medal boundaries must match the displayed milliseconds");
    const auto &map = perthMap(true);
    for (size_t i = 1; i < sentier::nodes.size(); ++i)
        require(!map.intersects(sentier::nodes[i - 1], sentier::nodes[i], V(.25)),
                "centreline obstructed");
    constexpr std::array timing{0, -1, 1, -1, -1, 2, -1, 3};
    for (int i = 0; i < track.markCount(); ++i) {
        const auto p = track.mark(i), axis = track.markNormal(i);
        const int gate = track.timedGate(i);
        require(gate == timing[i] && std::abs(glm::length(axis) - 1.) < 1.e-8, "bad marker");
        if (gate >= 0)
            require(track.markForGate(gate) == i && track.gates[gate] == p && track.normal(gate) == axis,
                    "timing gate and marker disagree");
        // Sweep full radii, not just the centre. Check clearances under the covered arcades.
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
    // All changes of direction before the next ring must be visible to
    // the navigation code. A bearing straight to Réaumur would hit a wall.
    for (int i = 1; i < track.markCount(); ++i)
        for (int j = sentier::marks[i-1]; j < sentier::marks[i]; ++j)
            require(track.circuitGuidance(sentier::nodes[j], i) == sentier::nodes[j+1], "corner skipped");
    for (int sector = 1; sector < 3; ++sector) {
        require(std::lround(track.length(sector)) == (sector == 1 ? 699 : 210), "wrong remaining distance");
        require(std::string_view(track.hint(sector)) != track.hint(), "missing restart briefing");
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
            V p = sentier::point(-1.6);
            require(clock.advance(p, p, 1., .01), "backtracking accepted");
            for (V outside : {3.7 * track.right(), 3.7 * up})
                require(clock.advance(track.mark(0) + outside, track.mark(0) + outside, 1., .01), "left corridor");
        }
    }
    require(clock.complete() && clock.nextMark() == 8 && clock.cleared() == 3, "missing finish");
    for (int i = 0; i < 3; ++i)
        require(std::abs(clock.split[i] - (i == 1 ? 3. : 2.)) < 1.e-8, "untimed marker altered splits");
    clock.begin(course, 1);
    require(clock.first == 1 && clock.nextMark() == 2 && clock.start < 0 && clock.lastMark < 0,
            "dirty restart");
    require(!cross(2), "failed restart");
    const V cut = glm::mix(track.mark(2), track.mark(4), .5);
    require(clock.advance(cut, cut, 3., .01), "Palestro shortcut accepted");
}
void fly(int sector, double pitch, Medal expected, std::ostream *trace = nullptr) {
    Flight f;
    std::ifstream config("flight.cfg");
    require(config && f.c.load(config), "invalid flight.cfg");
    if (trace)
        *trace << "frame,seconds,x,y,z,qw,qx,qy,qz,marks,split1,split2,split3\n"
               << std::fixed << std::setprecision(9);
    f.launchTrial(course, sector);
    require(!f.crashed && !f.done && f.rush.nextMark() == track.markForGate(sector) &&
                f.a.p == track.startPosition(sector),
            "unsafe start");
    f.continuousTraffic = f.liveTraffic = true;
    f.actorLight = 1;
    f.actorWeather = 0;
    Log log;
    Sticks u{};
    for (int tick = 0; tick < 180 * 480 && !f.done && !f.crashed && !f.drillMiss; ++tick) {
        if (tick % 8 == 0)
            u = referenceSentier(f, pitch);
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
    require(track.medals.award(ghost->seconds()) == expected, "full flight medal");
    log.assisted = true;
    require(!trial::fromLog(log, course, f.rush.split), "assisted ghost accepted");
    auto interrupted = *ghost;
    interrupted.frames.pop_back();
    require(!interrupted.validate(), "unfinished ghost accepted");
    // Interpolate an excursion over the Bourg-l’Abbé hoop. All four timing gates are still valid.
    for (auto &frame : ghost->frames)
        frame.p.y += 2.3 * std::max(0., 1. - glm::distance(frame.p, track.mark(3)) / 3.);
    require(!ghost->validate(), "ghost missing Bourg-l’Abbé marker accepted");
}
} // namespace
int main(int argc, char **argv) try {
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        std::ofstream trace(argv[2]);
        require(bool(trace), "cannot open trace");
        trace.imbue(std::locale::classic());
        fly(0, .74, Medal::None, &trace);
        trace.close();
        require(bool(trace), "incomplete trace");
        return 0;
    }
    geometry();
    timing();
    // Retain the slow and fast prototype runs around the three calibration laps.
    for (auto [pitch, medal] : {std::pair{.40, Medal::None}, {.50, Medal::Bronze}, {.74, Medal::Silver},
                                {.94, Medal::Gold}, {1., Medal::Gold}})
        for (int sector = 0; sector < 3; ++sector)
            fly(sector, pitch, medal);
    std::cout << "Les Secrets du Sentier: " << track.length()
              << " m, 8 markers, 3 Sport starts at each of 5 paces, medals and ghosts checked\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << "Les Secrets du Sentier: " << e.what() << '\n';
    return 1;
}
