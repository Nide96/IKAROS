// Functional tests only. No window, renderer or GPU timing.
#include "city_walks_render.hpp"
#include "perth.hpp"
#include "street_contacts.hpp"
#include <iostream>
#include <map>
#include <string_view>
#include <thread>

using namespace ik;
namespace cw = city_walks;
namespace pw = paris_walk;
using cw::Role;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void survey(bool paris) {
    const auto &map = perthMap(paris);
    const auto span = cw::bounds(paris);
    check(span.end - span.first == 9, "Pilot course missing");
    unsigned probes = 0;
    double worst = 0.;
    for (unsigned i = span.first; i < span.end; ++i) {
        const auto &c = cw::courses[i];
        check(c.count >= 2 && c.first + c.count <= std::size(cw::levels), "Invalid terrain profile");
        for (unsigned j = c.first + 1; j < c.first + c.count; ++j)
            check(cw::levels[j].station > cw::levels[j - 1].station, "Unordered profile");
        auto probe = [&](pw::Track tr, float across) {
            tr.along -= tr.dy * across;
            tr.lane += tr.dx * across;
            auto p = cw::ground(c, tr);
            check(cw::near(paris, p.point, 0), "Local route not scheduled");
            V o(p.point);
            auto hit = map.below(o + 2.7 * up, 3.8);
            check(hit.supports() && hit.kind != Site::Roof, "Ground missing or on roof");
            worst = std::max(worst, std::abs(hit.point.y - o.y));
            check(!map.intersects(o + .235 * up, o + 2.35 * up, V(.54, .17, .54)),
                  "Obstacle on pedestrian course");
            check(!furniture::blocked(paris, o, .54), "Furniture on pedestrian course");
            ++probes;
        };
        for (double d = 0; d < 2. * cw::half(c); d += .19) {
            auto p = cw::locate(c, d);
            probe(p.path, 0);
            if (c.kind == cw::Kind::Dogs)
                probe(p.path, .72f);
            if (c.kind == cw::Kind::Visitors && !p.turning)
                for (float a : {-.355f, .355f})
                    probe(p.path, a);
            if (c.passingLane && !p.turning)
                for (int k = 1; k <= 6; ++k)
                    probe(p.path, (c.passingLane - c.radius) * (k / 6.f));
        }
    }
    check(worst < .012, "Vertical error exceeds 12 mm");
    check(!cw::near(paris, F(0, 1250, 0), 2), "Far workers scheduled");
    std::cout << (paris ? "Paris " : "Perth ") << probes << " elevation probes, max mm " << 1000. * worst
              << "\n";
}

static void running() {
    F slope(.078f, 0, -.062f);
    for (unsigned seed = 0; seed < 24; ++seed) {
        float stride = pw::strideFor(seed);
        for (int side : {0, 1}) {
            F initial{};
            bool airborne = false;
            for (int i = 0; i < 100; ++i) {
                float t = .01f * i;
                float phase = t - side * .5f;
                auto m = pw::manner(seed, t, 1.);
                m.running = true;
                auto leg = pw::limbs(side, pw::hipAt(phase, m), phase, stride, slope, false, m);
                if (t <= pw::runStance) {
                    F planted = leg.ankle + (Z + U * slope.z) * (t * stride * pw::runStride);
                    if (i == 0)
                        initial = planted;
                    check(glm::distance(initial, planted) < .00001f, "Sliding runner");
                }
                check(std::abs(glm::length(leg.elbow - leg.hand) - .282f) < .002f,
                      "Runner forearm changed length");
                airborne |= leg.ankle.y > .26f;
            }
            check(airborne, "Runner never lifts feet");
        }
    }
}

using Roster = std::map<unsigned, F>;
static Roster roster(bool paris, int weather, int light, bool variable, ActorRange part = {}) {
    Roster out;
    cw::visit(
        paris, {}, 51.22, 15000.f, weather, light, variable, {},
        [&](const auto &, const cw::Person &p) {
            check(out.emplace(p.seed, p.place.point).second, "Two people have the same seed");
        },
        part);
    return out;
}

static void density(bool paris) {
    for (int light : {0, 1, 2}) {
        auto sunny = roster(paris, 0, light, false);
        auto rain = roster(paris, 1, light, false);
        auto snow = roster(paris, 2, light, false);
        check(sunny.size() > rain.size() && rain.size() > snow.size(), "Forecast density unchanged");
        for (const auto &entry : rain)
            check(sunny.at(entry.first) == entry.second, "Rain disturbed existing route");
        for (int weather : {0, 1, 2})
            check(sunny == roster(paris, weather, light, true), "Changing forecast causes a pop");
        auto span = cw::bounds(paris);
        auto part = roster(paris, 0, light, false, {span.first, span.first + 4});
        auto last = roster(paris, 0, light, false, {span.first + 4, span.end});
        part.merge(last);
        check(last.empty() && part == sunny, "Worker partition changed a pedestrian");
        std::cout << "light " << light << " clear/rain/snow " << sunny.size() << "/" << rain.size() << "/"
                  << snow.size() << "\n";
    }
    check(roster(paris, 0, 2, false).size() < roster(paris, 0, 1, false).size(),
          "No blue hour activity change");
}

static void replay(bool paris) {
    auto span = cw::bounds(paris);
    for (unsigned i = span.first; i < span.end; ++i) {
        const auto &c = cw::courses[i];
        ActorRange one{i, i + 1};
        auto origin = cw::ground(c, cw::locate(c, c.length * .45).path).point;
        const pw::Aircraft drone{origin + U * 1.25f, Z * 11.f, true};
        if (c.kind == cw::Kind::Runners) {
            std::vector<F> colours;
            bool jersey = false, jacket = false, shorts = false;
            cw::visit(
                paris, origin, 0., 500.f, 0, 0, false, {},
                [&](const auto &, const cw::Person &p) {
                    if (p.role != Role::Runner)
                        return;
                    auto kit = cw::sportswear(c, p, 0);
                    for (auto colour : colours)
                        check(kit.coat != colour, "Duplicate runner colour");
                    colours.push_back(kit.coat);
                    jersey |= kit.style == pw::Outfit::Jersey;
                    jacket |= kit.style == pw::Outfit::Hood;
                    shorts |= kit.shorts;
                    check(!kit.bag && !cw::sportswear(c, p, 2).shorts, "Inappropriate running gear");
                },
                one);
            check(colours.size() == c.parties && jersey && jacket && shorts, "Missing tracksuit variation");
        }
        Mesh first, other, again;
        auto frame = [&](Mesh &m, double t, int quality) {
            return cw::append(m, paris, origin, F(0), t, 1, quality, 1, true, drone, one);
        };
        auto count = frame(first, 17.625, 2);
        frame(other, 137.9, 0);
        check(count && count == frame(again, 17.625, 2), "Replay roster changed");
        check(first.idx == again.idx && first.v.size() == again.v.size(), "Replay geometry changed");
        for (size_t j = 0; j < first.v.size(); ++j) {
            auto a = first.v[j], b = again.v[j];
            check(a.p == b.p && a.n == b.n && a.c == b.c && a.mat == b.mat, "Replay pose changed");
        }
    }
}

static void continuity(bool paris) {
    Roster last;
    struct Dot {
        F p;
        unsigned seed;
    };
    std::vector<Dot> current, dogs;
    bool photo = false, sniff = false, sip = false, delivery = false;
    float gap = 100.f, dogGap = 100.f;
    for (int frame = 0; frame < 2400; ++frame) {
        double seconds = .1 * frame;
        current.clear();
        dogs.clear();
        cw::visit(paris, {}, seconds, 15000, 0, 1, false, {}, [&](const cw::Course &c, const cw::Person &p) {
            const auto &m = p.place.manner;
            F point = p.place.point;
            if (frame)
                check(glm::distance(last.at(p.seed), point) < .34f, "Walker jumped on a turn or restart");
            last[p.seed] = point;
            for (auto q : current)
                gap = std::min(gap, glm::distance(q.p, point));
            current.push_back({point, p.seed});
            if (p.role == Role::Owner) {
                auto companion = cw::dog(c, p);
                dogs.push_back({companion.place.point, p.seed});
                sniff |= companion.sniff > .9f;
                check(glm::distance(companion.lead[0], companion.lead[3]) < 1.6f, "Leash stretched");
            }
            if (p.role == Role::Camera && m.photo > .98f) {
                auto a = pw::limbs(1, p.hip(), p.phase(), pw::strideFor(p.seed), p.slope(), false, m);
                check(glm::distance(a.hand, p.camera()) < .105f, "Camera detached from hand");
                photo = true;
            }
            delivery |= p.role == Role::Courier && m.phone && m.gesture > .95f;
            sip |= p.role == Role::Rest && m.sip > .95f;
        });
        for (auto d : dogs)
            for (auto q : current)
                if (q.seed != d.seed)
                    dogGap = std::min(dogGap, glm::distance(q.p, d.p));
    }
    check(photo, "No photograph");
    check(sniff, "Dog never investigates ground");
    check(sip, "No seated activity");
    check(delivery, "Courier never checks address");
    check(gap > .96f && dogGap > 1.f, "Overlapping parties");
    std::cout << "Minimum distance (m) humans " << gap << ", dogs to other people " << dogGap << "\n";
}

// Follow the same first party and its courier in both forecasts. Collect
// the second take in reverse order on eight workers. No state can carry
// over between the different eyes, timesteps or route partitions.
static void destinations(unsigned route, int weather) {
    const bool paris = route < cw::parisCount;
    const auto &c = cw::courses[route];
    using Frame = std::vector<cw::Person>;
    auto visit = [&](int tick, bool local) {
        Frame frame;
        const auto eye = local ? cw::ground(c, {.5f * c.length, 0, 1, 0}).point : F{};
        const ActorRange part = local ? ActorRange{route, route + 1} : cw::bounds(paris);
        cw::visit(
            paris, eye, tick * .1, local ? c.length : 15000.f, weather, 1, false, {},
            [&](const auto &course, const cw::Person &p) {
                if (&course == &c && p.role != Role::Rest &&
                    (p.order == 0 || (c.passingLane && p.order == c.parties)))
                    frame.push_back(p);
            },
            part);
        return frame;
    };
    constexpr int frames = 1201;
    std::vector<Frame> parallel(frames);
    {
        std::vector<std::jthread> workers;
        for (int k = 0; k < 8; ++k)
            workers.emplace_back([&, k] {
                for (int i = frames - 1 - k; i >= 0; i -= 8)
                    parallel[i] = visit(i, true);
            });
    }
    bool delayed = false, waiting = false, reunited = false, restarted = false;
    bool behind = false, overtaken = false, stopped = false, returned = false;
    float closest = 1.e6f;
    for (int i = 0; i < frames; ++i) {
        const auto frame = visit(i, false);
        check(frame.size() == parallel[i].size() && frame.size() == (c.passingLane ? 5 : 3),
              "Changing camera, roster or partition lost a visitor");
        for (size_t j = 0; j < frame.size(); ++j) {
            const auto &p = frame[j], &q = parallel[i][j];
            const auto &a = p.place, &b = q.place;
            check(p.seed == q.seed && p.walk == q.walk && p.role == q.role && a.point == b.point &&
                      a.forward == b.forward && a.speed == b.speed && a.passing == b.passing &&
                      a.destination == b.destination && a.manner.gaze == b.manner.gaze,
                  "Parallel seek changed the plan");
            if (i) {
                const auto &previous = parallel[i - 1][j];
                const auto &old = previous.place;
                const V step = V(a.point) - V(old.point);
                check(previous.seed == p.seed && p.walk + .00001 >= previous.walk &&
                          glm::dot(a.forward, old.forward) > .94f &&
                          glm::length(step - .05 * (cw::velocity(old) + cw::velocity(a))) < .006,
                      "Abrupt step, change of identity, heading or velocity");
            }
            for (size_t k = 0; k < j; ++k)
                closest = std::min(closest, glm::distance(a.point, frame[k].place.point));
            if (i % 5 == 0) {
                F point = p.world(p.role == Role::Courier ? p.pack() : p.hip() + .27f * U);
                auto contact =
                    cw::contact(V(point), V(.034), i * .1, paris, weather, 1, false, {}, touchesWalker);
                check(contact.cause && glm::distance(contact.velocity, cw::velocity(a)) < .001,
                      "Missing or stale body/pack contact during an encounter");
            }
        }
        const auto &lead = frame.front(), &other = frame.back();
        const double gap = lead.distance - other.distance;
        const auto &a = lead.place, &b = other.place;
        if (c.passingLane) {
            check(other.role == Role::Courier, "Missing delivery");
            behind |= gap > 7. && b.passing == 0.f;
            overtaken |= behind && gap < -1. && b.passing == 1.f && b.speed > a.speed;
            stopped |= overtaken && !b.speed && b.manner.phone && b.manner.gesture > .95f;
            returned |= stopped && gap > 7. && b.passing == 0.f && b.speed > .9;
        } else {
            delayed |= !b.speed && a.speed > .9;
            waiting |= delayed && !a.speed && b.speed > .8 && gap > 3.;
            reunited |= waiting && !b.speed && !a.speed && gap < 2.5 &&
                        glm::dot(a.forward, b.forward) < .1f && glm::dot(a.forward, b.point - a.point) > .2f;
            restarted |= reunited && b.speed > .9 && a.speed > .9 && gap < 2.5;
        }
    }
    check(c.passingLane ? returned : restarted, "Unfinished delivery or reunion");
    check(closest > 1.f, "Close pass through a group");
    std::cout << "Route " << route << ", weather " << weather << ", 120 s x 1/8 workers, minimum " << closest
              << " m\n";
}

static void meshAndContacts(bool paris) {
    const auto &map = perthMap(paris);
    unsigned seats = 0, roles = 0;
    for (double t : {0., 23.71})
        for (int weather : {0, 1, 2}) {
            auto contact = [&](F q, const pw::Place &place, bool dog = false) {
                auto h = cw::contact(V(q), V(.034), t, paris, weather, 1, false, {}, touchesWalker);
                std::string_view expected = dog ? "Impact avec un chien" : "Impact avec un passant";
                check(h.cause && h.cause == expected, "Missing body, accessory or companion contact");
                check(glm::distance(h.velocity, cw::velocity(place)) < .001,
                      "Incorrect moving obstacle velocity");
                check(std::abs(glm::length(h.normal) - 1.) < .001, "Invalid contact normal");
            };
            cw::visit(paris, {}, t, 15000.f, weather, 1, false, {},
                      [&](const cw::Course &c, const cw::Person &p) {
                          roles |= 1u << int(p.role);
                          contact(p.world(p.hip() + .28f * U), p.place);
                          if (p.role == Role::Owner) {
                              auto d = cw::dog(c, p);
                              contact(d.world({0, .39f, 0}), d.place, true);
                              contact(d.world(d.muzzle), d.place, true);
                              contact(d.lead[2], d.place, true);
                          }
                          if (p.role == Role::Camera)
                              contact(p.world(p.camera() + .055f * Z), p.place);
                          if (p.role == Role::Courier)
                              contact(p.world(p.pack() - .124f * Z), p.place);
                          if (p.role == Role::Rest && t == 0. && weather == 0)
                              ++seats;
                          unsigned previous = 0;
                          for (int detail : {0, 1, 2}) {
                              Mesh mesh;
                              cw::draw(mesh, c, p, weather, detail);
                              check(mesh.idx.size() > previous && mesh.idx.size() % 3 == 0,
                                    "Invalid level of detail");
                              previous = mesh.idx.size();
                              float hem = 1.f;
                              for (auto &v : mesh.v) {
                                  check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.c)) &&
                                            std::abs(glm::length(v.n) - 1.f) < .001f,
                                        "Invalid skin or normals");
                                  if (p.role != Role::Rest)
                                      continue;
                                  F local = v.p - p.place.point;
                                  float z = glm::dot(local, p.place.forward) + .036f;
                                  if (local.y > .345f && z > -.235f && z < .259f)
                                      hem = std::min(hem, local.y);
                                  if (local.y > .568f && local.y < .962f)
                                      check(z > -.17f, "Seated body penetrates backrest");
                                  if (local.y < .009f && z > .25f) {
                                      auto h = map.below(V(v.p) + up, 1.3);
                                      check(h.supports() && std::abs(h.point.y - v.p.y) < .012,
                                            "Resting foot off pavement");
                                  }
                              }
                              if (p.role == Role::Rest)
                                  check(std::abs(hem - .46f) < .003f, "Body outside seat surface");
                          }
                      });
        }
    check(seats == (paris ? 4u : 3u), "Missing bench or seated person");
    check(roles == 255u, "Role absent");
}

int main() {
    running();
    for (unsigned route : {2, 10, 15})
        for (int weather : {0, 1})
            destinations(route, weather);
    for (bool paris : {true, false}) {
        survey(paris);
        density(paris);
        replay(paris);
        continuity(paris);
        meshAndContacts(paris);
    }
}
