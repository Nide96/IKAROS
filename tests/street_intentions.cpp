// Repeat the same four scenes in dry weather and rain. Only geometry and
// simulated street time are sampled here, never frame rates or graphics.
#include "impact.hpp"
#include <map>
#include <set>
#include <thread>

using namespace ik;
namespace cw = city_walks;
namespace pw = paris_walk;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

struct StreetPose {
    unsigned id;
    F point, forward, head, hand;
    double walk, speed;
    float support;
    int destination;
    bool aboard;
    bool operator==(const StreetPose &) const = default;
};

struct Scene {
    std::vector<StreetPose> poses;
    std::map<unsigned, F> last;
    std::set<unsigned> exits, meetings, detours;
    int seated = 0, vacant = 0;
    unsigned places = 0;
    float maxStep = 0;
    void record(unsigned id, const pw::Place &p, double walk, bool covered, int weather,
                bool aboard = false) {
        auto [it, first] = last.emplace(id, p.point);
        // A passenger carried by the train has a different speed bound.
        if (!first && !aboard) {
            const float dx = glm::distance(it->second, p.point);
            maxStep = max(maxStep, dx);
            check(dx < .22f, "Jump between two pedestrian samples");
        }
        it->second = p.point;
        const float phase = pw::phaseFor(walk, id);
        auto m = p.manner;
        const auto hip = pw::hipAt(phase, m);
        const F slope(glm::dot(p.gradient, glm::cross(p.forward, F(up))), 0, glm::dot(p.gradient, p.forward));
        const auto arm =
            pw::limbs(1, hip, phase, pw::strideFor(id), slope, pw::hasUmbrella(id, weather, covered), m);
        poses.push_back({id, p.point, p.forward, pw::headAt(hip, m), arm.hand, walk, p.speed,
                         m.seatedFraction(), p.destination, aboard});
    }
    bool operator==(const Scene &) const = default;
};

static Scene watch(unsigned index) {
    const unsigned site = index / 2;
    const int weather = int(index % 2);
    Scene s;
    s.poses.reserve(40000);
    bool sat = false;
    for (int tick = 0; tick <= 1200; ++tick) {
        const double t = tick * .1;
        if (!site) {
            for (const auto &g : voyageurs::groups()) {
                if (g.line->site != rail::Site::Est)
                    continue;
                auto motion = g.line->motion(t);
                for (unsigned j : {0, 1}) {
                    auto p = voyageurs::sample(g, j, t, motion);
                    s.record(p.seed, p.body, p.walk, true, weather, p.aboard);
                    if (g.toExit(j) && !p.aboard && !p.body.speed &&
                        glm::dot(g.waiting - V(p.body.point), g.line->direction) > 10.)
                        s.exits.insert(p.seed);
                }
            }
            continue;
        }
        const bool paris = site == 1;
        const unsigned route = paris ? 2 : site == 2 ? 15 : 10;
        const auto &c = cw::courses[route];
        const F2 mid = c.start + c.axis * (.5f * c.length);
        cw::visit(paris, {mid.x, 10.f, mid.y}, t, 1000.f, weather, 1, false, {},
                  [&](const auto &, const cw::Person &p) {
                      s.record(p.seed, p.place, p.walk, p.stowUmbrella(), weather);
                      if (p.role == cw::Role::Guide && !p.place.speed &&
                          abs(glm::dot(F(c.axis.x, 0, c.axis.y), p.place.forward)) < .35f)
                          s.meetings.insert(p.seed);
                      if (p.role == cw::Role::Courier && p.place.passing > .95f)
                          s.detours.insert(p.seed);
                  },
                  {route, route + 1});
        if (site == 2)
            continue;
        const auto row = paris ? cafe::coeur : cafe::quay;
        int occupied = 0, empty = 0, visitor = 0;
        cafe::visit(
            paris, row[1].center, 20.f, t,
            [&](const cafe::Table &, unsigned mask) { empty += int(mask & 1u) + int(mask >> 1u); },
            [&](const pw::Place &p, double walk, unsigned id, bool covered) {
                s.record(id, p, walk, covered, weather);
                occupied += p.manner.hasCup();
                if (p.destination < 0)
                    return;
                ++visitor;
                if (p.manner.hasCup()) {
                    s.places |= 1u << p.destination;
                    s.seated += !sat;
                }
                sat = p.manner.hasCup();
            },
            weather);
        check(visitor == 1 && occupied + empty == 6, "Missing visitor or duplicate seat");
        s.vacant += empty > 0;
    }
    if (!site)
        check(s.exits.size() == 3, "Missing arrival at the concourse");
    else if (site == 2)
        check(!s.detours.empty(), "Courier did not skirt the group");
    else {
        check(!s.meetings.empty(), "No guide waited for a group");
        check(s.seated >= 2 && s.vacant && s.places == (weather ? 1u : 2u), "Wrong choice of chair");
    }
    return s;
}

// Exercise the same contact entry point as the flight, including the side
// step where the velocity vector does not point along the person's gaze.
static void contacts(bool paris, int weather) {
    const auto row = paris ? cafe::coeur : cafe::quay;
    unsigned offsite = 0, standing = 0, sitting = 0, side = 0, drinking = 0;
    for (int tick = 0; tick < 600; ++tick) {
        const double t = .1 * tick;
        auto a = cafe::arrive(paris, t, weather, 1, false, row->axis);
        auto &p = a.body;
        const auto &table = row[2 * a.option];
        cafe::conversation(p.manner, table, a.option, t, a.conversation);
        auto position = [&](F joint) {
            return V(p.point + joint.x * glm::cross(p.forward, F(up)) + joint.y * F(up) +
                     joint.z * p.forward);
        };
        const auto phase = pw::phaseFor(a.walk, a.seed);
        const F hip = pw::hipAt(phase, p.manner);
        const auto head = position(pw::headAt(hip, p.manner));
        auto hit = streetContact(head, V(.009), t, paris, true, false, weather);
        check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant", "Missing visitor head");
        check(glm::distance(hit.velocity, a.velocity) < .001, "Contact velocity disagrees with pose");
        offsite += glm::distance(p.point, table.center) > 4.5f;
        standing += !p.manner.sit;
        sitting += p.manner.sit > 0 && p.manner.sit < 1;
        side += p.speed > .5 && abs(glm::dot(V(p.forward), a.velocity)) < .25;
        if (p.manner.sip > .90f) {
            auto cup = position(pw::cupAt(hip, p.manner).center);
            auto drink = streetContact(cup, V(.005), t, paris, true, false, weather);
            check(drink.cause && std::string_view(drink.cause) == "Impact avec un passant", "Cup in hand");
            ++drinking;
        } else if (!p.manner.hasCup()) {
            double sign = a.option ? 1. : -1.;
            V saucer = V(table.center) + glm::dmat3(table.basis()) * V(sign * .126, .861, sign * .297);
            auto cup = streetContact(saucer, V(.005), t, paris, true, false, weather);
            check(cup.cause && std::string_view(cup.cause) == "Impact avec la terrasse", "Cup on table");
        }
    }
    check((offsite || weather) && standing && sitting && side && drinking, "Missing guest activity");
}

static void changingWeather(bool paris) {
    const F axis = (paris ? cafe::coeur : cafe::quay)->axis;
    F previous{}, previousAxis{};
    unsigned chosen = 0;
    for (int tick = 0; tick <= 7200; ++tick) {
        const double t = tick / 60.;
        const auto a = cafe::arrive(paris, t, tick % 3, 2, true, axis);
        auto b = cafe::arrive(paris, t, 0, 2, true, axis);
        check(a.body.point == b.body.point && a.option == b.option && a.seed == b.seed,
              "Weather changed a journey in progress");
        if (tick) {
            check(glm::distance(previous, a.body.point) < .027f, "Jump at route switch");
            check(glm::dot(previousAxis, a.body.forward) > .98f, "Abrupt turn at route switch");
        }
        if (a.body.manner.hasCup())
            chosen |= 1u << a.option;
        previous = a.body.point;
        previousAxis = a.body.forward;
    }
    check(chosen == 3, "Visitor never used the other free seat");
}

int main() {
    std::array<Scene, 8> serial, parallel;
    for (unsigned i = 0; i < serial.size(); ++i)
        serial[i] = watch(i);
    std::vector<std::jthread> pool;
    for (unsigned i = 0; i < parallel.size(); ++i)
        pool.emplace_back([&, i] { parallel[i] = watch(i); });
    pool.clear();
    check(serial == parallel, "Serial and eight-worker poses differ");
    for (bool paris : {true, false}) {
        changingWeather(paris);
        for (int weather : {0, 1})
            contacts(paris, weather);
    }
    const char *sites[] = {"Gare de l’Est", "Les Halles", "Murray Street", "Elizabeth Quay"};
    std::cout << "site,meteo,personnes,arrivees_sortie,guides_en_attente,livreurs_en_detour,installations,"
                 "instants_siege_libre,pas_max_m_par_100ms,poses_identiques\n";
    for (unsigned i = 0; i < serial.size(); ++i) {
        const auto &s = serial[i];
        std::cout << sites[i / 2] << ',' << (i % 2 ? "pluie" : "sec") << ',' << s.last.size() << ','
                  << s.exits.size() << ',' << s.meetings.size() << ',' << s.detours.size() << ',' << s.seated
                  << ',' << s.vacant << ',' << s.maxStep << ',' << s.poses.size() << '\n';
    }
}
