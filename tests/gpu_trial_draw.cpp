// CPU geometry and HUD checks. This test never creates a graphics device.
#include "gpu/trial_draw.hpp"
#include "gpu/hud.hpp"
#include <stdexcept>

using namespace ik;
using namespace ik::gpu;

static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

static void geometry() {
    TrialGeometry set;
    const auto &m = set.mesh;
    check(set.ringCount && set.ringCount < set.pointerEnd && set.pointerEnd < m.idx.size(),
          "Missing chrono mesh range");
    check(set.ringCount % 3 == 0 && set.pointerEnd % 3 == 0 && m.idx.size() % 3 == 0,
          "Truncated chrono mesh");
    float aperture = 2.f, back = 0.f, front = 0.f;
    for (unsigned i = 0; i < m.idx.size(); ++i) {
        const Vertex &v = m.v.at(m.idx[i]);
        check(std::isfinite(glm::length(v.p)) && glm::length(v.n) > .99f, "Invalid chrono mesh");
        if (i < set.pointerEnd) {
            float radius = glm::length(F2(v.p));
            check(radius >= .99999f, "Rim encroaches on the scoring aperture");
            if (i < set.ringCount) {
                check(radius <= TrialGeometry::shell + 1.e-5f, "Oversized rim");
                aperture = std::min(aperture, radius);
                back = std::min(back, v.p.z);
                front = std::max(front, v.p.z);
            } else
                check(radius > TrialGeometry::shell, "Chevron obscures the rim");
        }
    }
    check(std::abs(aperture - 1.f) < 1.e-5f && back < -.02f && front > .02f,
          "The timing circle must be a hollow 3D hoop");
    Scene view{};
    TrialClock clock;
    check(!TrialDraw::visible(view, clock), "Course markers in free flight");
    clock.begin(0);
    for (float map : {0.f, 1.f, 2.f}) {
        view.options = {map, 0.f, 0.f, 0.f};
        check(TrialDraw::visible(view, clock), "Missing marker in direct view");
        view.options.y = 1.f;
        check(TrialDraw::visible(view, clock) == (map != 1.f), "Wrong marker visibility in mirror");
    }
    clock.next = 4;
    view.options = {1.f, 0.f, 0.f, 0.f};
    check(!TrialDraw::visible(view, clock), "Course markers after the finish");
    for (const auto &track : cityTrials) {
        const F eye = F(track.gates.front() - 3. * track.forward);
        for (int gate = 0; gate < track.markCount(); ++gate) {
            const M model = TrialGeometry::hoop(track, gate, eye);
            check(glm::length(V(eye) + V(model[3]) - track.mark(gate)) < 1.e-4 &&
                      glm::length(V(model[0]) - track.markRadius(gate) * glm::cross(track.markNormal(gate), up)) < 1.e-5 &&
                      glm::length(V(model[1]) - track.markRadius(gate) * up) < 1.e-5 &&
                      glm::length(V(model[2]) + track.markRadius(gate) * track.markNormal(gate)) < 1.e-5,
                  "Hoop does not match the physics gate");
        }
        trial::Frame pose{.4, track.gates[2], glm::angleAxis(.4, up)};
        const M drone = TrialGeometry::phantom(pose, .084f, eye);
        check(glm::length(V(eye) + V(drone[3]) - pose.p) < 1.e-4 &&
                  glm::length(V(drone[2]) - pose.q * V(0., 0., .084)) < 1.e-6,
              "Reference drone lost its position or orientation");
    }
    check(TrialGeometry::opacity(.32f) == 0 && TrialGeometry::opacity(.7f) > 0 &&
              TrialGeometry::opacity(.7f) < TrialGeometry::opacity(2.f) && TrialGeometry::opacity(2.f) < 1,
          "Ghost must fade before the camera enters the airframe");
}

static void guidance() {
    // At 12 m/s the pilot needs to brake before the sharp left becomes
    // visible. The final right is on a hoop, not an intermediate waypoint.
    const auto it = std::find_if(cityTrials.begin(), cityTrials.end(), [](const auto &track) {
        return std::string_view(track.key) == "verrieres-sport-v1";
    });
    check(it != cityTrials.end(), "Missing Sport circuit");
    TrialClock clock;
    clock.begin(int(it - cityTrials.begin()));
    auto cue = [&](int mark, int node, double gap, double speed, bool reverse = false) {
        const auto p = verrieres::point(verrieres::distance[node] - gap);
        const auto forward = glm::normalize(verrieres::flat(verrieres::nodes[node] - p));
        clock.checkpoint = mark;
        return trial::CircuitCue(clock, p, reverse ? -forward : forward, speed);
    };
    for (bool en : {false, true}) {
        english = en;
        check(!cue(3, 9, 22., 3.).bend && cue(3, 9, 22., 12.).bend == -1, "Late left turn cue");
        check(cue(4, 13, 3., 3.).bend == 1 && cue(6, 20, 15., 12.).bend == 1,
              "Wrong turn at stairs or final bend");
        check(!cue(3, 9, 10., 12., true).bend, "Brake cue overrides wrong-way warning");
        check(!cue(2, 5, 3., 8.).bend && !cue(5, 17, 3., 8.).bend, "Turn cue at street crossing");
        check(cue(3, 9, 22., 12.).steering() == std::string_view(tr("Freine, puis gauche", "Brake, then left")),
              "Wrong localized action");
        const trial::Sight opposite(M(1.f), {.35, 0., 0.});
        check(std::string_view(opposite.label(cue(3, 9, 22., 12.))) ==
                  tr("Freine, puis gauche", "Brake, then left"),
              "Anticipated bend mislabelled as the current target");
        clock.next = 4;
        clock.checkpoint = it->markCount();
        check(trial::debrief(clock, {}, true).text ==
                  tr("Parcours terminé hors classement.", "Unranked course complete."),
              "Full unranked lap presented as unfinished");
        clock.next = 0;
    }
    english = false;
    const MedalTimes times{60., 50., 40.};
    check(HudLayout::nextMedal({}, 45.).medal == Medal::None &&
              HudLayout::nextMedal(times, 40.0004).medal == Medal::None,
          "Unexpected target without calibration or after gold");
    const auto gold = HudLayout::nextMedal(times, 40.0006);
    check(gold.medal == Medal::Gold && gold.gain == .001 && gold.target == 40.,
          "Next medal diverges from HUD precision");
    check(HudLayout::nextMedal(times, 53.).medal == Medal::Silver &&
              HudLayout::nextMedal(times, 71.).medal == Medal::Bronze,
          "Next medal should be within reach");
}

static void sightLimits() {
    // At 90° vertical FOV and square aspect, x/z and y/z give the projected fractions.
    const auto vp = glm::perspective(glm::radians(90.f), 1.f, .038f, 5900.f);
    auto sight = [&](double x, double y = 0., double z = -1.) { return trial::Sight(vp, {x, y, z}); };
    check(!sight(.7, 0., 1.).front && !sight(.2, 0., 0.).front && !sight(.1, 0., -.1).front,
          "Projection reflected across camera plane");
    check(!sight(1.2).visible() && sight(1.2).side == 1 && !sight(0., -1.2).visible(),
          "Off-screen projection");
    check(!sight(-.03).side && !sight(.03).side && sight(.06).side == 1 && sight(-.06).side == -1,
          "Unstable FPV centre band");
    HudLayout hud;
    auto marker = [&](trial::Sight point) {
        hud.vertices.clear();
        point.waypoint(hud, {1100.f, 660.f}, HudLayout::mint, HudLayout::ink);
        for (const auto &v : hud.vertices)
            check(v.position.x > 0 && v.position.x < 1100 && v.position.y > 160 && v.position.y < 500 &&
                      glm::length(v.position - F2(550, 330)) > 18.f,
                  "Route marker overlaps a panel or reticle");
        return !hud.vertices.empty();
    };
    check(marker(sight(.35, .15)) && !marker(sight(.02)) && !marker(sight(0., .7)) &&
              !marker(sight(1.25)) && !marker(sight(-.5, 0., 1.)),
          "Front, central, panel, clipped or rear marker");
    TrialClock clock;
    clock.begin(20);
    clock.checkpoint = 5;
    const auto &track = clock.route();
    const auto position = track.mark(4) + 2. * track.markNormal(4);
    trial::CircuitCue cue(clock, position, track.markNormal(4));
    check(cue.waypoint && cue.target == track.circuitGuidance(position, 5) && cue.target != track.mark(5),
          "Blind turn was replaced by the straight line to the gate");
    for (bool en : {false, true}) {
        english = en;
        check(std::string_view(sight(.3).label(cue)) == tr("Repère à droite", "Point right") &&
                  std::string_view(sight(-.3).label(cue)) == tr("Repère à gauche", "Point left") &&
                  std::string_view(sight(0., -2.).label(cue)) == tr("Hors champ", "Out of view"),
              "Wrong localised waypoint label");
        trial::CircuitCue reverse(clock, position, -track.markNormal(4));
        check(std::string_view(sight(-.2).label(reverse)) == tr("Demi-tour", "Turn around"),
              "Projected direction hid wrong-way warning");
    }
    english = false;
}

static void instruments() {
    HudLayout hud;
    hud.rasterize();
    HudLayout::fromLauncher = true;
    for (int course = 0; course < int(cityTrials.size()); ++course)
        for (bool en : {false, true}) {
            english = en;
            Flight f;
            TrialSession race;
            auto checkLayout = [&](bool paused = false, int target = -2) {
                for (auto size : {glm::ivec2(960, 540), glm::ivec2(1280, 800), glm::ivec2(1024, 768)}) {
                    bool pad = size.x != 960, xbox = size.x == 1280;
                    hud.layout(f, size.x, size.y, 1, 0, false, paused, true, 60.f, f.rush.inGallery(), pad,
                               xbox, true, 2, 14.f, 1, nullptr, &race);
                    check(!hud.vertices.empty() &&
                              hud.vertices.size() * sizeof(HudLayout::Point) <= Hud::capacity,
                          "Trial HUD capacity");
                    for (const auto &v : hud.vertices)
                        check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= hud.extent.x &&
                                  v.position.y <= hud.extent.y,
                              "Trial HUD outside the viewport");
                    if (!paused && !f.done && !f.drillMiss && !f.crashed)
                        check(std::any_of(hud.vertices.begin(), hud.vertices.end(),
                                          [&](const auto &v) {
                                              return glm::length(v.position - F2(hud.extent) * .5f) < 5.f;
                                          }),
                              "FPV reticle hidden in trial");
                    if (target >= -1) {
                        // The recommended column has an amber rule, separate
                        // from the full-width medal stripe and timing HUD.
                        int highlighted = -1;
                        for (size_t j = 0; j + 5 < hud.vertices.size(); j += 6) {
                            const auto &a = hud.vertices[j], &b = hud.vertices[j + 2];
                            const F2 span = b.position - a.position;
                            if (a.tint != HudLayout::orange || a.uv != HudLayout::solid || span.x < 130 ||
                                span.x > 200 || span.y > 4)
                                continue;
                            check(highlighted == -1, "Multiple practice suggestions");
                            float offset = (a.position.x + b.position.x - hud.extent.x) * .5f;
                            highlighted = offset < -80 ? 0 : offset > 80 ? 2 : 1;
                        }
                        check(highlighted == target, "Wrong recommended sector in trial HUD");
                    }
                }
            };
            f.launchTrial(course);
            checkLayout();
            checkLayout(true);
            f.drillMiss = true;
            f.cause = "Porte manquée";
            checkLayout(false, 0);
            f.drillMiss = false;
            f.cause.clear();
            race.ghost = trial::Imported;
            checkLayout();
            race.reference = {3., 3., 3.};
            const auto &track = f.rush.route();
            for (int gate = 0; gate < track.markCount(); ++gate) {
                f.a.p = track.mark(gate) + .1 * track.markNormal(gate);
                f.flying = 1. + 2. * f.rush.next;
                check(!f.rush.advance(f.a.p - .2 * track.markNormal(gate), f.a.p, f.flying, step),
                      "Unexpected miss through visual gate");
                if (!f.rush.complete())
                    checkLayout();
            }
            check(f.rush.complete() && HudLayout::trialDelta(f.rush, race.reference) == -3.,
                  "Delta should use the previous reference");
            f.done = race.record = true;
            race.personal.sectors = race.personal.best.split = f.rush.split;
            race.medal = track.medals.award(f.rush.elapsed(f.flying));
            race.reward = {4, 25, passport::Profile::total, true, true, race.medal};
            checkLayout(false, -1);
            race.reward = {};
            race.personal.best.course = course;
            race.personal.previous = f.rush.split;
            for (int i = 0; i < 3; ++i) {
                race.personal.previous[i] -= .42;
                checkLayout(false, i);
                race.personal.previous[i] += .42;
            }
            checkLayout(false, -1);
            race.assisted = true;
            race.personal.previous[1] -= .42;
            checkLayout(false, -1);
            race.assisted = false;
            race.exportFailed = true;
            checkLayout();
            race.exported = true;
            race.exportFailed = false;
            checkLayout();
            f.launchTrial(course, 1);
            race.assisted = true;
            checkLayout();
            f.rush.next = 3;
            f.rush.start = .5;
            f.flying = 3.;
            f.rush.split[1] = 2.25;
            check(HudLayout::trialDelta(f.rush, race.reference) == -.75,
                  "Practice delta must ignore skipped sectors");
            f.drillMiss = true;
            f.cause = "Porte manquée";
            checkLayout(false, 2);
            f.drillMiss = false;
            f.crashed = true;
            f.cause = "Impact avec une rame de métro";
            checkLayout();
        }
}

int main() {
    geometry();
    guidance();
    sightLimits();
    instruments();
}
