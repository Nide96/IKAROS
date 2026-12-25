// CPU only. Exercise the exact baked poses used by the mesh and contacts.
#include "terrace_render.hpp"
#include "street_contacts.hpp"
#include <atomic>
#include <thread>

namespace {
using namespace ik;
using namespace ik::paris_walk;

void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}
float nearest(const Mesh &mesh, F point) {
    float gap = 1.f;
    for (const auto &v : mesh.v) {
        check(std::isfinite(glm::length(v.p)) && std::abs(glm::length(v.n) - 1.f) < .001f, "Invalid mesh");
        gap = std::min(gap, glm::distance(v.p, point));
    }
    return gap;
}
void walking() {
    // At full stride compare to the former sine lift. The loaded sole must
    // retain its exact longitudinal anchor including on a cross slope.
    float drift = 0.f, change = 0.f, maxLift = 0.f, step = 0.f;
    const F slope(.072f, 0, -.083f);
    for (unsigned seed = 0; seed < 32; ++seed) {
        float stride = strideFor(seed);
        for (int side : {0, 1}) {
            F anchor{}, previous{};
            for (int frame = 0; frame <= 1000; ++frame) {
                float t = frame / 1000.f;
                float phase = t - .5f * side;
                Manner m = manner(seed, t, 1.);
                auto limb = limbs(side, hipAt(phase, m), phase, stride, slope, false, m);
                F world = limb.ankle + (Z + slope.z * U) * (t * stride);
                if (!frame)
                    anchor = world;
                else
                    step = std::max(step, glm::distance(previous, world));
                previous = world;
                if (frame <= 570)
                    drift = std::max(drift, glm::distance(anchor, world));
                float above = limb.ankle.y - .087f - glm::dot(limb.ankle, slope);
                float old = .118f * float(sq(sin(pi * sat((t - .57) / .43))));
                change = std::max(change, std::abs(above - old));
                maxLift = std::max(maxLift, above);
            }
        }
    }
    check(drift < .00001f && step < .009f, "Sliding anchor or discontinuous landing");
    check(change > .02f && maxLift > .125f && maxLift < .13f, "Missing sampled swing");
    float headStep = 0.f, handStep = 0.f;
    for (unsigned seed = 0; seed < 64; ++seed) {
        F lastHead{}, lastHand{}, feet[2]{};
        // A 0.86 s deceleration, a hold and the same distance clock in reverse.
        for (int tick = 0; tick <= 360; ++tick) {
            double remaining = std::max(0., std::abs(tick / 120. - 1.5) - .64);
            double rate = remaining / .86;
            float phase = phaseFor(-.5 * rate * remaining * 1.35, seed);
            auto m = manner(seed, tick / 120., rate);
            F hip = hipAt(phase, m), head = headAt(hip, m);
            for (int j : {0, 1}) {
                auto limb = limbs(j, hip, phase, strideFor(seed), slope, false, m);
                if (!rate) {
                    if (tick == 104)
                        feet[j] = limb.ankle;
                    check(feet[j] == limb.ankle, "Unplanted foot during stop");
                }
                if (j) {
                    if (tick)
                        handStep = std::max(handStep, glm::distance(lastHand, limb.hand));
                    lastHand = limb.hand;
                }
            }
            if (tick)
                headStep = std::max(headStep, glm::distance(lastHead, head));
            lastHead = head;
        }
    }
    check(headStep < .009f && handStep < .032f, "Abrupt stop");
    auto half = gesture::stop(.5f);
    check(half.x < .37f && half.y > .30f && half.z > .04f, "No anticipation before stopping");
    std::cout << "Stance drift " << 1000 * drift << " mm, peak lift " << 1000 * maxLift
              << " mm, max lift delta " << 1000 * change << " mm, braking head/hand per tick "
              << 1000 * headStep << '/' << 1000 * handStep << " mm\n";
}

void cupAndGaze() {
    Place p{{}, Z, {}};
    Manner &m = p.manner;
    m.moving = 0;
    m.seated = true;
    float rimError = 0.f, oldError = 0.f, peak = 0.f;
    F previous{};
    for (int tick = 0; tick <= 640; ++tick) {
        m.sip = 1.f - std::abs(tick - 320) / 320.f;
        m.gaze = .35f * (1 - m.sip);
        m.lookUp = -.13f * m.sip;
        inflect(m, 295, tick / 240.);
        auto hip = hipAt(.2f, m), head = headAt(hip, m);
        auto look = faceAt(m);
        auto cup = cupAt(hip, m);
        auto hand = limbs(1, hip, .2f, 1.35f, {}, false, m).hand;
        if (!tick)
            check(glm::distance(hand, cup.center + cupHandle) > .12f, "Permanently attached cup");
        else
            peak = std::max(peak, glm::distance(previous, cup.center));
        previous = cup.center;
        if (m.sip <= .3125f)
            check(cup.center == saucerCup && cup.up == U, "Cup moves before grasp");
        if (m.sip >= .25f)
            check(glm::distance(hand, cup.center + cupHandle) < .00001f, "Lost handle");
        if (m.sip >= .25f && m.sip < .35f)
            check(look.forward.y < -.35f && look.forward.x > .2f, "No glance at cup");
        if (m.sip >= .96f) {
            const F lips = look.lips(head);
            // At full reach the old cup was upright with this fixed wrist
            // offset. Measure relative to the head, cancelling any translation.
            if (m.sip == 1.f) {
                const F oldRim = head + F(.063f, -.104f, .147f) - cupHandle + .046f * U - .047f * Z;
                oldError = glm::distance(oldRim, lips);
            }
            rimError = std::max(rimError, glm::distance(cup.rim(), lips));
            check(cup.up.z < -.22f, "No wrist tilt");
        }
        // Opposite the handle, outside the hand capsule.
        ActorProbe probe{V(cup.center - .04f * X), V(.002)};
        check(touchesWalker(probe, p, 0., 295, 0, true), "Invisible cup contact");
        if (tick % 20 == 0) {
            Mesh mesh;
            Dress body{mesh, {}, X, U, Z, 1.f};
            body.draw(295, Outfit(295, 0, true), hip, .2f, 1.35f, {}, false, 0, m, 2);
            check(nearest(mesh, cup.rim()) < .00001f, "Rendered rim is detached");
        }
    }
    check(rimError < .00001f && oldError > .01f && peak < .005f, "Cup or hand jump");
    m.sip = 1.f;
    Aircraft drone{{0, 1.35f, 1.5f}, {}, true};
    auto startled = react(p, drone, 295, true);
    check(startled.sip == 0.f && cupAt(hipAt(.2f, startled), startled).center == saucerCup,
          "Sip not interrupted by aircraft");
    std::cout << "Rim to lips at full sip (old/new max) " << 1000 * oldError << '/' << 1000 * rimError
              << " mm, max cup motion " << 1000 * peak << " mm/sample\n";
}

void handover(bool paris, unsigned i) {
    const auto &table = (paris ? cafe::coeur : cafe::quay)[2 * i];
    F forward = i ? -table.axis : table.axis;
    Place p{table.center - cafe::seat * forward, forward, {}};
    p.manner.seated = true;
    p.manner.moving = 0;
    F right = glm::cross(forward, U);
    F center = p.point + right * saucerCup.x + U * saucerCup.y + forward * saucerCup.z;
    check(cafe::contact(table, V(center), V(.001), 1u << i).cause &&
              !cafe::contact(table, V(center), V(.001), 1u << (1 - i)).cause,
          "Vacant cup contacts wrong place");
    size_t triangles[3]{};
    for (int detail : {0, 1, 2}) {
        Mesh vacant, guest;
        F eye = p.point + U * (detail == 0 ? 56.f : detail == 1 ? 32.f : 3.f);
        cafe::vacantCups(vacant, table, paris, eye, 2, 1u << i);
        cafe::guest(guest, paris, eye, p, 0., cafe::visitorSeed(paris), 0, 2, true, {});
        check(!vacant.v.empty(), "No cup left on vacant table");
        triangles[detail] = guest.idx.size() / 3;
        for (auto v : vacant.v)
            check(nearest(guest, v.p) < .00001f, "Cup jumps across handover");
    }
    check(triangles[0] < triangles[1] && triangles[1] * 4 < triangles[2], "No simplification at distance");
}

void terrace(bool paris, int weather) {
    const auto *tables = paris ? cafe::coeur : cafe::quay;
    unsigned seats = 0, rises = 0, held = 0, drinks = 0;
    float drift = 0.f, maxJoint = 0.f, last = 0.f;
    std::array<F, 8> prev{};
    bool onSide = false;
    bool planted[2]{};
    F anchors[2]{};
    float lateralDrift = 0.f, clearance = 1.f, sleeveGap = 1.f;
    Mesh sleeves;
    const unsigned seed = cafe::visitorSeed(paris);
    Outfit guest(seed, weather, true);
    if (!weather && unit(seed + 43) < (paris ? .33 : .69))
        guest.style = Outfit::Jersey;
    unsigned passes = 0;
    for (int tick = 0; tick <= 120 * 120; ++tick) {
        double seconds = tick / 120.;
        auto a = cafe::arrive(paris, seconds, weather, 1, false, tables[0].axis);
        auto &m = a.body.manner;
        const auto &table = tables[2 * a.option];
        cafe::conversation(m, table, a.option, seconds, a.conversation);
        float phase = phaseFor(a.walk, a.seed);
        F hip = hipAt(phase, m), forward = a.body.forward, right = glm::cross(forward, U);
        auto world = [&](F local) {
            return a.body.point + local.x * right + local.y * U + local.z * forward;
        };
        F chair = table.center - cafe::seat * forward;
        auto arm = limbs(1, hip, phase, strideFor(a.seed), {}, false, m);
        auto left = limbs(0, hip, phase, strideFor(a.seed), {}, false, m);
        std::array<F, 8> joints{world(hip),      world(headAt(hip, m)), world(arm.knee),   world(arm.elbow),
                                world(arm.hand), world(left.knee),      world(left.elbow), world(left.hand)};
        if (m.sit > 0.f || m.sideOffset != 0.f) {
            // Probe actual vertices of the near arm mesh, not just wrists.
            sleeves.v.clear();
            sleeves.idx.clear();
            Dress body{sleeves, a.body.point, right, U, forward, 1.f};
            for (int j : {0, 1}) {
                auto limb = limbs(j, hip, phase, strideFor(a.seed), {}, false, m);
                body.sleeve(guest, limb, m, j, weather);
            }
            for (const auto &v : sleeves.v) {
                F p = v.p - table.center;
                float radial = std::max(0.f, std::hypot(p.x, p.z) - cafe::radius);
                float above = std::max(0.f, std::abs(p.y - cafe::top) - .022f);
                sleeveGap = std::min(sleeveGap, std::hypot(radial, above));
            }
        }
        if (m.sideOffset != 0.f) {
            // Compare horizontal anchors only. The vertical profile follows
            // the measured approach path, which is not perfectly level.
            unsigned grounded = 0;
            for (int j : {0, 1}) {
                auto leg = limbs(j, hip, phase, strideFor(a.seed), {}, false, m);
                const F now = world(leg.ankle);
                const bool touching = leg.ankle.y <= .087001f;
                if (touching) {
                    if (!onSide || !planted[j])
                        anchors[j] = now;
                    float slip = glm::length((now - anchors[j]) * F(1, 0, 1));
                    lateralDrift = std::max(lateralDrift, slip);
                    ++grounded;
                }
                planted[j] = touching;
                F local = now - chair;
                if (std::abs(glm::dot(local, right)) < .28f)
                    clearance = std::min(clearance, glm::dot(local, forward) - .196f - .073f);
            }
            check(grounded, "Neither supporting foot planted during side step");
            passes += !onSide;
        }
        onSide = m.sideOffset != 0.f;
        if (m.sit > 0) {
            seats += m.sit == 1 && last < 1;
            rises += m.sit < 1 && last == 1;
            for (int j : {0, 1}) {
                auto l = limbs(j, hip, phase, strideFor(a.seed), {}, false, m);
                float sign = j ? 1.f : -1.f;
                F target = chair + .118f * sign * right + .087f * U +
                           (gesture::standOffset + gesture::footRest(sign)) * forward;
                drift = std::max(drift, glm::distance(target, world(l.ankle)));
            }
            if (m.sit < 1) {
                check(!m.hasCup() && !m.sip, "Walking with the table's cup");
                ++held;
            }
            if (m.sip >= .96f) {
                auto cup = cupAt(hip, m);
                check(glm::distance(arm.hand, cup.center + cupHandle) < .00001f, "Missing drink at table");
                ++drinks;
            }
        }
        if (tick && (onSide || m.sit > 0 || last > 0))
            for (size_t j = 0; j < prev.size(); ++j)
                maxJoint = std::max(maxJoint, glm::distance(prev[j], joints[j]));
        prev = joints;
        last = m.sit;
    }
    std::cout << (paris ? "Paris " : "Perth ") << (weather ? "rain " : "sun ") << seats << " sit, " << rises
              << " rise, " << held << " transfer samples, " << drinks << " full sip samples, " << 1000 * drift
              << " mm ankle drift, " << 1000 * maxJoint << " mm joint step\n";
    std::cout << passes << " lateral transitions, " << 1000 * lateralDrift << " mm on horizontal plane, "
              << 1000 * clearance << " mm heel clearance, " << 1000 * sleeveGap << " mm sleeve clearance\n";
    check(sleeveGap > .001f, "Arm through the tabletop");
    check(passes && lateralDrift < .0011f && clearance > 0.f, "Side step skates or clips chair");
    check(seats && rises && drinks && held > 300, "Missing terrace motion");
    check(drift < .0011f && maxJoint < .026f, "Chair handover discontinuity");
}

void replay() {
    // At three distances, compare the complete guest mesh with a backwards
    // seek spread over eight workers. Limit each reference batch to 128 meshes.
    size_t vertices = 0, triangles = 0, scenes = 0;
    for (bool paris : {true, false})
        for (int weather : {0, 1})
            for (float height : {3.f, 32.f, 56.f}) {
                auto frame = [&](int tick) {
                    const double t = tick / 10.;
                    const auto *tables = paris ? cafe::coeur : cafe::quay;
                    auto a = cafe::arrive(paris, t, weather, 1, false, tables[0].axis);
                    auto &m = a.body.manner;
                    const auto &table = tables[2 * a.option];
                    cafe::conversation(m, table, a.option, t, a.conversation);
                    Mesh mesh;
                    F eye = a.body.point + height * U;
                    cafe::guest(mesh, paris, eye, a.body, a.walk, a.seed, weather, 2, a.covered, {});
                    if (!m.hasCup())
                        cafe::vacantCups(mesh, table, paris, eye, 2, 1u << a.option);
                    return mesh;
                };
                for (int first = 0; first <= 1200; first += 128) {
                    int n = std::min(128, 1201 - first);
                    std::vector<Mesh> reference;
                    reference.reserve(n);
                    for (int i = 0; i < n; ++i) {
                        auto &m = reference.emplace_back(frame(first + i));
                        vertices += m.v.size();
                        triangles += m.idx.size() / 3;
                        ++scenes;
                    }
                    std::atomic<bool> equal{true};
                    std::vector<std::jthread> workers;
                    for (int j = 0; j < 8; ++j)
                        workers.emplace_back([&, j] {
                            for (int i = n - 1 - j; i >= 0; i -= 8) {
                                auto r = frame(first + i);
                                const auto &s = reference[i];
                                auto same = [](const Vertex &a, const Vertex &b) {
                                    return a.p == b.p && a.c == b.c && a.n == b.n && a.mat == b.mat;
                                };
                                if (r.idx != s.idx || s.v.size() != r.v.size() ||
                                    !std::equal(s.v.begin(), s.v.end(), r.v.begin(), same))
                                    equal = false;
                            }
                        });
                    workers.clear();
                    check(equal, "Different mesh on parallel seek");
                }
            }
    std::cout << "1 vs 8 threads, identical geometry: " << scenes << " meshes, " << vertices << " vertices, "
              << triangles << " triangles\n";
}
} // namespace
int main() {
    std::cout << std::unitbuf;
    walking();
    cupAndGaze();
    for (bool paris : {true, false}) {
        for (unsigned option : {0u, 1u})
            handover(paris, option);
        for (int weather : {0, 1})
            terrace(paris, weather);
    }
    replay();
}
