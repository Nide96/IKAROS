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
    for (const auto &track : cityTrials) {
        const F eye = F(track.gates.front() - 3. * track.forward);
        for (int gate = 0; gate < 4; ++gate) {
            const M model = TrialGeometry::hoop(track, gate, eye);
            check(glm::length(V(eye) + V(model[3]) - track.gates[gate]) < 1.e-4 &&
                      glm::length(V(model[0]) - track.radius * track.right(gate)) < 1.e-5 &&
                      glm::length(V(model[1]) - track.radius * up) < 1.e-5 &&
                      glm::length(V(model[2]) + track.radius * track.normal(gate)) < 1.e-5,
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

static void instruments() {
    HudLayout hud;
    hud.rasterize();
    HudLayout::fromLauncher = true;
    for (int course = 0; course < int(cityTrials.size()); ++course)
        for (bool en : {false, true}) {
            english = en;
            Flight f;
            TrialSession race;
            auto checkLayout = [&](bool paused = false) {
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
                }
            };
            f.launchTrial(course);
            checkLayout();
            checkLayout(true);
            race.ghost = trial::Imported;
            checkLayout();
            race.reference = {3., 3., 3.};
            const auto &track = f.rush.route();
            for (int gate = 0; gate < 4; ++gate) {
                f.a.p = track.gates[gate] + .1 * track.normal(gate);
                f.flying = 1. + 2. * gate;
                check(!f.rush.advance(f.a.p - .2 * track.normal(gate), f.a.p, f.flying, step),
                      "Unexpected miss through visual gate");
                if (gate < 3)
                    checkLayout();
            }
            check(f.rush.complete() && HudLayout::trialDelta(f.rush, race.reference) == -3.,
                  "Delta should use the previous reference");
            f.done = race.record = true;
            race.personal.sectors = race.personal.best.split = f.rush.split;
            race.medal = track.medals.award(f.rush.elapsed(f.flying));
            checkLayout();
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
            checkLayout();
            f.drillMiss = false;
            f.crashed = true;
            f.cause = "Impact avec une rame de métro";
            checkLayout();
        }
}

int main() {
    geometry();
    instruments();
}
