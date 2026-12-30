// CPU only. Exercise the in-flight comparison without opening the player's
// profile, writing a run, or creating a graphics device.
#include "gpu/trial_draw.hpp"
#include "gpu/trial_session.hpp"
#include <iostream>
#include <stdexcept>

using namespace ik;
namespace {
void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

// Build a complete 30 Hz recording with a deliberate wait before launch.
// The normal gate judge and the ghost validator must both accept it.
trial::Ghost flight(int course) {
    TrialClock clock;
    clock.begin(course);
    const auto &track = clock.route();
    trial::Ghost g;
    g.course = course;
    auto sample = [&](V p) {
        constexpr double dt = 1. / 30.;
        const double t = dt * g.frames.size();
        if (!g.frames.empty())
            check(!clock.advance(g.frames.back().p, p, t, dt), track.key);
        g.frames.push_back({t, p, Q(1., 0., 0., 0.)});
    };
    for (int i = 0; i < 31; ++i)
        sample(track.startPosition());
    if (track.circuit()) {
        for (double s = track.markStation(0) - 2.5;
             s <= track.markStation(track.markCount() - 1) + 1. && !clock.complete(); s += .5)
            sample(track.circuitPoint(s));
    } else {
        auto segment = [&](V target) {
            const V start = g.frames.back().p;
            const int count = int(std::ceil(glm::distance(start, target) / .5));
            for (int i = 1; i <= count; ++i)
                sample(glm::mix(start, target, double(i) / count));
        };
        for (int i = 0; i < 4; ++i) {
            if (i == 2 && track.bent())
                segment(track.corner + 11. * up);
            segment(track.gates[i]);
        }
    }
    g.split = clock.split;
    check(clock.complete() && g.validate() && g.gate[0] >= 1., track.key);
    return g;
}

void coursePace(int id) {
    auto ghost = flight(id);
    TrialClock clock;
    clock.begin(id);
    const auto &track = clock.route();
    check(!trial::pace(clock, track.startPosition(), 12., &ghost, false), "Pace before departure");
    clock.next = clock.checkpoint = 1;
    clock.start = clock.last = 12.;
    const double t = ghost.split[0] * .5;
    const auto pos = ghost.at(t)->p;
    const auto level = trial::pace(clock, pos, clock.start + t, &ghost, false);
    check(level && level->kind == trial::Pace::Distance && !level->delta, "Pad wait changed the lead");
    if (track.bent()) {
        // Through a right-angle bend the two legs count, not the diagonal.
        clock.next = 2;
        clock.last = clock.start + ghost.split[0] - 2.;
        const V p = track.gates[2] - track.normal(2);
        const auto corner = trial::pace(clock, p, clock.start + ghost.split[0], &ghost, false);
        check(corner && corner->kind == trial::Pace::Distance &&
                  std::abs(corner->delta + track.station(p) - track.station(track.gates[1])) < .051 &&
                  -corner->delta > glm::distance(p, track.gates[1]) + .5,
              "Shortcut through the wall");
    }
}

void rivalSelection() {
    Flight f;
    f.launchTrial(1);
    auto &clock = f.rush;
    const auto &track = clock.route();
    gpu::TrialSession race;
    clock.next = clock.checkpoint = 1;
    clock.start = clock.last = 7.;
    f.flying = 8.;
    check(!race.pace(f), "A first flight invented a reference");
    race.personal.consider(flight(1), false);
    const auto &best = race.personal.best;
    const auto previous = best.split;
    race.personal.sectors = {.05, .02, .01};
    const auto here = best.at(1.)->p;
    auto expect = [&](trial::Pace::Kind kind, double delta) {
        const auto p = race.pace(f);
        check(p && p->kind == kind && std::abs(p->delta - delta) < 1.e-6, "Wrong pace or units");
    };
    f.a.p = here + 2. * track.right() + .2 * track.forward;
    expect(trial::Pace::Distance, 0.);
    f.a.p = here + 3. * track.forward;
    expect(trial::Pace::Distance, -3.);
    f.a.p = here - 2. * track.forward;
    expect(trial::Pace::Distance, 2.);
    race.ghost = trial::Off;
    check(!race.pace(f), "Ghost disabled");
    race.ghost = trial::Imported;
    check(!race.pace(f), "Missing import fell back to personal best");
    race.imported = flight(0);
    check(!race.pace(f), "Wrong course");
    race.imported = best;
    race.imported.split[0] += .25;
    check(!race.imported.validate() && !race.pace(f), "Rejected recording kept its old gate times");
    // Interpolation tolerance on legacy logs. The actual split wins.
    race.imported.split[0] = best.split[0] + .003;
    check(race.imported.validate(), "Older import rejected");
    clock.next = clock.checkpoint = 2;
    clock.split[0] = best.split[0] - .125;
    f.flying = clock.last = clock.start + clock.split[0];
    expect(trial::Pace::Split, -.128);
    race.ghost = trial::Own;
    expect(trial::Pace::Split, -.125);
    f.flying += 1.7;
    f.a.p = race.pose(f)->p;
    expect(trial::Pace::Distance, 0.);
    clock.next = clock.checkpoint = 3;
    clock.split[1] = best.split[1] + .25;
    f.flying = clock.last = clock.start + clock.split[0] + clock.split[1];
    expect(trial::Pace::Split, .125);
    clock.split[1] = best.split[1] + .1249;
    expect(trial::Pace::Split, 0.);
    f.flying = clock.start + best.seconds() + 1.25;
    expect(trial::Pace::Finished, 1.25);
    check(!race.pose(f), "Ghost continued past the finish");
    f.crashed = true;
    check(!race.pace(f), "Pace after crash");
    f.crashed = false;
    f.drillMiss = true;
    check(!race.pace(f), "Pace after missed gate");
    f.drillMiss = false;
    f.done = true;
    check(!race.pace(f), "Pace after finish");
    f.done = false;
    race.log.assisted = true;
    check(!race.pace(f), "Assisted flight");
    race.log.assisted = false;
    race.assisted = true;
    check(!race.pace(f), "First-sector practice");
    race.assisted = false;
    f.launchTrial(1, 1);
    clock.start = clock.last = 1.;
    clock.next = clock.checkpoint = 2;
    f.flying = 1.1;
    check(!race.pace(f) && race.pose(f), "Practice lost its visual guide or displayed a ranked gap");
    check(best.split == previous && race.personal.sectors[0] == .05, "HUD changed the records");
}

void localisation() {
    for (bool en : {false, true}) {
        english = en;
        char value[64];
        trial::Pace{trial::Pace::Distance, -2.}.describe(value);
        check(std::string_view(value) == tr("Avance   2.0 m", "Ahead   2.0 m"), "Distance label");
        trial::Pace{trial::Pace::Split, .125}.describe(value);
        check(std::string_view(value) == tr("Retard   0.125 s", "Behind   0.125 s"), "Split label");
        trial::Pace{trial::Pace::Distance, 0.}.describe(value);
        check(std::string_view(value) == tr("À hauteur", "Level"), "Level label");
        check(std::string_view(trial::ghostSaved({})) != trial::ghostSaved({1., 2., 3.}),
              "First ghost indistinguishable from a new best");
    }
}
} // namespace

int main() {
    for (int id = 0; id < int(cityTrials.size()); ++id)
        coursePace(id);
    rivalSelection();
    localisation();
    using gpu::TrialGeometry;
    check(TrialGeometry::opacity(.3f) == 0.f && TrialGeometry::opacity(12.f) > TrialGeometry::opacity(2.f) &&
              TrialGeometry::opacity(50.f) < 1.f, "Rival visibility or transparency");
    std::cout << "Personal and imported ghost pace, official splits and practice OK (CPU)\n";
}
