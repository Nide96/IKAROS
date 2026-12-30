// CPU checks only. The solar cache check mirrors the compact output
// contract of trees.comp, it does not dispatch a graphics workload.
#include "gpu/trees.hpp"
#include "gpu/lighting.hpp"
#include "terrace_render.hpp"
#include "water_contacts.hpp"
#include "vegetation.hpp"
#include <iostream>

namespace {
using namespace ik;
namespace walk = paris_walk;
namespace forest = gpu::forest;
using Shade = forest::MovingShade;

void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

void conversation(cafe::Table table) {
    unsigned beats[2]{}, replies[2]{};
    float biggest = 0.f;
    for (int tick = 0; tick < 60 * 60; ++tick) {
        double t = tick / 60.;
        walk::Manner pair[2];
        for (int i = 0; i < 2; ++i) {
            auto &m = pair[i];
            m.seated = true;
            m.moving = 0.f;
            walk::inflect(m, table.seed + 51 * i, t);
            cafe::conversation(m, table, i, t);
            auto turn = walk::exchange(table.seed, t, i);
            auto next = walk::exchange(table.seed, t + 1. / 60., i);
            biggest =
                std::max({biggest, std::abs(turn.gesture - next.gesture), std::abs(turn.nod - next.nod)});
            beats[i] += m.gesture > .55f;
            replies[i] += m.nod > .48f;
            check(m.gesture * m.nod == 0.f && m.sip + m.gesture <= 1.00001f, "Simultaneous gestures");
            auto hip = walk::hipAt(.2f, m);
            if (m.sip > .96f)
                check(glm::distance(walk::cupAt(hip, m).rim(), walk::faceAt(m).lips(walk::headAt(hip, m))) <
                          .00002f,
                      "Drink no longer reaches lips");
            if (m.nod > .45f) {
                walk::Place guest{{0, 0, 0}, Z, {}, 0, m};
                auto startled = walk::react(guest, {{0, 1.55f, .8f}, -Z * 10.f, true}, table.seed, true);
                check(!startled.nod && !startled.sip && !startled.gesture, "Conversation ignored a fly-by");
            }
        }
        check(!(pair[0].gesture && pair[1].gesture), "Partners wave in unison");
    }
    check(beats[0] && beats[1] && replies[0] && replies[1] && biggest < .13f, "Broken conversational rhythm");
    std::cout << table.seed << " gestures " << beats[0] << "/" << beats[1] << " replies " << replies[0] << "/"
              << replies[1] << " peak step " << biggest << '\n';
}

void walking() {
    float minLag = 1.f, maxLag = -1.f, minRise = 1.f, maxRise = -1.f;
    for (unsigned seed = 0; seed < 80; ++seed) {
        const auto m = walk::manner(seed, 2., 1.);
        minLag = std::min(minLag, m.armLag);
        maxLag = std::max(maxLag, m.armLag);
        float rise = walk::hipAt(.27f, m).y - walk::hipAt(.52f, m).y;
        minRise = std::min(minRise, rise);
        maxRise = std::max(maxRise, rise);
        float stride = walk::strideFor(seed);
        F start{};
        for (int i = 0; i <= 57; ++i) {
            float phase = i * .01f;
            auto arm = walk::limbs(0, walk::hipAt(phase, m), phase, stride, {}, false, m);
            check(std::isfinite(glm::length(arm.hand)), "Nonfinite arm motion");
            if (!i)
                start = arm.ankle;
            check(glm::distance(start, arm.ankle + phase * stride * Z) < .00001f,
                  "Personal gait changed a planted foot");
        }
    }
    check(maxRise - minRise > .012f && maxLag - minLag > .073f, "Uniform walking styles");
}

void rowing() {
    namespace lake = alpine_life;
    float worst = 0.f;
    unsigned submerged = 0;
    for (const auto &route : lake::routes) {
        for (int i = 0; i < 7200; ++i) {
            const double t = i / 60.;
            const auto boat = lake::position(route, t);
            const auto stroke = lake::stroke(boat, t);
            const auto next = lake::stroke(boat, t + .001);
            check(std::abs(glm::length(stroke.shaft) - 1.f) < 1.e-5f, "Paddle length");
            for (float side : {-1.f, 1.f}) {
                const auto arm = stroke.arm(boat.heading, side);
                worst = std::max({worst, std::abs(glm::distance(arm.shoulder, arm.elbow) - .289f),
                                  std::abs(glm::distance(arm.elbow, arm.hand) - .278f)});
                if (i % 19 == 0) {
                    ActorProbe probe{V(arm.elbow), V(.005)};
                    check(water_contacts::kayak(probe, boat, t), "Kayak elbow detached from collision");
                }
                const auto blade = stroke.center + (1.14f * side) * stroke.shaft;
                if (blade.y < -.06f) {
                    const auto after = next.center + (1.14f * side) * next.shaft;
                    check(glm::dot(after - blade, boat.heading) < 0.f, "Submerged blade pushing forward");
                    ++submerged;
                }
            }
        }
    }
    check(submerged > 1000 && worst < .00005f, "Kayak joint stretched or blade missed water");
    std::cout << submerged << " submerged strokes sampled, peak arm error " << 1000.f * worst << " mm\n";
}

void shadows() {
    static_assert(Shade::reach > gpu::recenterDistance + 4.f);
    static_assert(Shade::reach < gpu::nearRadius);
    static_assert(forest::species == 15 && sizeof(Shade::Split) == 31 * 32);
    check(!Shade::selection(true, false, false).y && !Shade::selection(false, false, true).y &&
              !Shade::selection(false, true, true).y,
          "Animated caster in a regular pass");
    constexpr unsigned count = 5 * Shade::limit;
    Shade::Table original{};
    for (unsigned k = 0; k < original.size(); ++k)
        original[k] = {6u + k * 3u, 0u, k * 300u, 0u};
    // The local selection, including empty cells, must replace all counters
    // on a recenter. The horizon and the precipitation cache stay separate.
    for (float displacement : {0.f, .001f, -.001f, 4.f, -4.f, 120.f}) {
        auto list = Shade::reset(original);
        const auto policy = Shade::selection(true, false, true);
        check(list.back().draw.num_instances == 0, "Previous cell retained");
        for (unsigned i = 0; i < count; ++i) {
            const float distance = Shade::reach + displacement - .004f * (i % 7);
            const unsigned k = i % 3;
            bool mobile = distance * distance <= policy.y && list.back().draw.num_instances++ < policy.z;
            auto &draw = list[(mobile ? forest::species : 0u) + k].draw;
            if (mobile)
                check(k * Shade::limit + draw.num_instances < forest::species * Shade::limit,
                      "Out-of-bounds tree pose");
            ++draw.num_instances;
        }
        unsigned mobile = 0, total = 0;
        for (unsigned k = 0; k < forest::species; ++k) {
            const auto &moving = list[k + forest::species].draw;
            const auto &fixed = list[k].draw;
            check(moving.num_indices == fixed.num_indices && moving.first_index == fixed.first_index &&
                      moving.num_indices == original[k].num_vertices && moving.first_index == original[k].first_vertex &&
                      !(moving.first_instance || moving.vertex_offset || fixed.first_instance || fixed.vertex_offset),
                  "Wrong caster geometry");
            total += moving.num_instances + fixed.num_instances;
            mobile += moving.num_instances;
        }
        check(total == count && mobile == (displacement < 1.f ? Shade::limit : 0u),
              "Duplicate, missing or stale canopy");
    }
}
} // namespace

int main() {
    for (auto table : {ik::cafe::rivoli[0], ik::cafe::coeur[0], ik::cafe::quay[0]})
        conversation(table);
    walking();
    rowing();
    shadows();
}
