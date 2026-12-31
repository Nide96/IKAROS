#pragma once
#include "actor_probe.hpp"
#include "rail.hpp"
#include "voyageurs.hpp"
#include "halles_social.hpp"
#include "city_walks.hpp"
#include "marais_vie.hpp"
#include "forum.hpp"
#include "canal_walks.hpp"
#include "quais_pietons_motion.inc"
#include "tuileries_mobility.hpp"
#include "quais_rambuteau.hpp"
#include "quais_rambuteau_stores.hpp"
#include "quais_repos.hpp"
#include "quais_margelles.hpp"
#include "cadet_walks.hpp"
#include "montorgueil_walks.hpp"
#include "onze_walks.hpp"
#include "furniture.hpp"
#include "cycle_pose.hpp"
#include "terrace.hpp"
#include "water_motion.hpp"
#include "perth_walk.hpp"
#include <optional>

namespace ik {
// Work in local metres for the animated limbs. The renderer uses the same
// skeleton at all three detail levels. Shadows are deliberately excluded.
inline bool touchesWalker(ActorProbe &body, const paris_walk::Place &place, double walk, unsigned seed,
                          int weather, bool covered) {
    using namespace paris_walk;
    float phase = phaseFor(walk, seed);
    F hip = hipAt(phase, place.manner);
    V head(headAt(hip, place.manner));
    V h(hip);
    if (body.capsule(h, h + V(0, .39, .04), .19) || body.capsule(head - .082 * up, head + .038 * up, .112) ||
        (!place.manner.seated && unit(seed + 6) < .39 && body.box(h + V(0, .29, -.17), V(.14, .20, .09))))
        return true;
    const bool umbrella = hasUmbrella(seed, weather, covered);
    F side = glm::cross(place.forward, F(up));
    F slope(glm::dot(place.gradient, side), 0, glm::dot(place.gradient, place.forward));
    for (int i = 0; i < 2; ++i) {
        const auto limb = limbs(i, hip, phase, strideFor(seed), slope, umbrella, place.manner);
        V ankle(limb.ankle), hand(limb.hand);
        if (body.capsule(V(limb.socket), V(limb.knee), .086) || body.capsule(V(limb.knee), ankle, .067) ||
            body.capsule(ankle - V(0, .02, 0), ankle + V(0, -.03, .15), .061) ||
            body.capsule(V(limb.shoulder), V(limb.elbow), .082) || body.capsule(V(limb.elbow), hand, .064))
            return true;
        if (place.manner.hasCup() && i) {
            const auto cup = cupAt(hip, place.manner);
            V center(cup.center), axis(.012f * cup.up);
            if (body.capsule(center - axis, center + axis, .048))
                return true;
        }
        if (umbrella && i) {
            V peak = hand + V(-.11, .81, -.145);
            if (body.capsule(hand, peak, .009))
                return true;
            // Radial section of the same two sloping rings as Figure::canopy.
            V radial = body.point - peak;
            radial.y = 0;
            radial = glm::length(radial) > .0001 ? glm::normalize(radial) : right;
            V ridge = peak + .34 * radial - .074 * up;
            if (body.capsule(peak, ridge, .005) ||
                body.capsule(ridge, peak + .526 * radial - .232 * up, .005))
                return true;
        }
    }
    return false;
}

inline bool touchesBike(ActorProbe &bike, float slope, double distance, unsigned index, F2 response = {}) {
    using namespace cycles;
    // Reject most 3 m neighbourhood queries before evaluating the skeleton.
    const V extent = bike.radius + V(.33, .9, .92);
    if (glm::any(glm::greaterThan(glm::abs(bike.point - .8 * up), extent)))
        return false;
    auto place = [slope](F p) {
        p.y += gradeOffset(p.y, p.z, slope);
        return V(p);
    };
    auto bar = [&](F a, F b, double radius) { return bike.capsule(place(a), place(b), radius); };
    // Spokes fill the two discs. Undo the road slope before projecting onto
    // each disc and keep the space above the tyres clear.
    for (F hub : {back, front}) {
        V center = place(hub);
        V radial = bike.point - center;
        radial.x = 0;
        radial.y -= slope * radial.z;
        radial *= .315 / max(.315, glm::length(radial));
        radial.y += slope * radial.z;
        if (bike.capsule(center, center + radial, .025))
            return true;
    }
    constexpr F x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    if (bar(crank, seat, .024) || bar(seat - .096f * y, stem, .024) || bar(crank, stem - .13f * y, .028) ||
        bar(stem - .13f * y, handle, .021) || bar(handle - .278f * x, handle + .278f * x, .018) ||
        bar(crank - .13f * x, crank + .13f * x, .036) || bar(seat - .05f * z, seat + .05f * z, .094))
        return true;
    const auto [hip, head, sides] = rider(riderSeed(index), distance, response);
    F shift = head - hip - F(0, .52f, .37f);
    F waist = hip + F(0, .19, .115) + .36f * shift;
    if (bar(hip, waist, .15) || bar(waist, hip + F(0, .34, .22) + .69f * shift, .17) ||
        bar(head - .057f * y, head, .115) ||
        (riderSeed(index) % 3 == 0 &&
         bar(hip + F(0, .11, -.07) + .2f * shift, hip + F(0, .30, .036) + .61f * shift, .125)))
        return true;
    for (const auto &[socket, knee, foot, pedal, shoulder, elbow, hand] : sides) {
        F fork = copysignf(.046f, pedal.x) * x;
        if (bar(shoulder, elbow, .067) || bar(elbow, hand, .055) || bar(socket, knee, .084) ||
            bar(knee, foot, .062) || bar(foot - .038f * z - .022f * y, foot + .094f * z - .022f * y, .055) ||
            bar(crank + copysignf(.106f, pedal.x) * x, pedal, .014) || bar(back + fork, crank, .016) ||
            bar(back + fork, seat - .096f * y, .015) || bar(front + fork, stem - .128f * y, .018))
            return true;
    }
    return false;
}
inline ActorHit streetContact(V point, V radius, double seconds, bool paris, bool network, bool race,
                              int weather, bool waterfront = true, const paris_walk::Aircraft &drone = {},
                              int light = 1, bool variableWeather = false) {
    if (paris) {
        if (auto h = rambuteau::storeContact(point, radius); h.cause) return h;
        if (auto h = quais_margelles::contact(point, radius); h.cause) return h;
        if (auto h = quais_ports::contact(point, radius, seconds); h.cause) return h;
        if (auto h = quais_repos::contact(point, radius, seconds, weather, drone, touchesWalker); h.cause)
            return h;
        auto train = rail::contact(point, radius, seconds);
        if (train.cause)
            return train;
    }
    ActorHit hit;
    auto walker = [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered,
                      std::optional<V> velocity = std::nullopt) {
        if (hit.cause)
            return;
        const double scale = p.manner.seated ? 1. : paris_walk::scaleFor(seed);
        V forward(p.forward);
        glm::dmat3 basis(glm::cross(forward, up), up, forward);
        ActorProbe body{glm::transpose(basis) * (point - V(p.point)) / scale, radius / scale};
        auto posed = p;
        posed.manner = paris_walk::react(p, drone, seed, covered);
        if (touchesWalker(body, posed, walk, seed, weather, covered))
            hit = {"Impact avec un passant", basis * body.normal, velocity.value_or(p.speed * forward)};
    };
    const auto &roads = roadTraffic(paris);
    roads.crossings(F(point), seconds, 3.f, walker);
    if (!hit.cause)
        voyageurs::visit(paris, F(point), seconds, 3.f, walker);
    if (!hit.cause)
        halles_social::visit(paris, F(point), seconds, 3.f, walker);
    auto customer = [&](const city_walks::Person &p) {
        if (!hit.cause)
            hit = city_walks::personContact(point, radius, p, weather, touchesWalker);
    };
    if (!hit.cause)
        forum::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        canal_walks::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        quais_pietons::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        rambuteau::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        cadet_walks::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        montorgueil_walks::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        onze_walks::visit(paris, F(point), seconds, 3.f, drone, customer);
    if (!hit.cause)
        marais_vie::visit(paris, F(point), seconds, 3.f, drone,
                          [&](const marais_vie::Way &, const city_walks::Person &p) { customer(p); });
    if (!hit.cause && (paris || waterfront))
        hit = city_walks::contact(point, radius, seconds, paris, weather, light, variableWeather,
                                  drone, touchesWalker);
    if (!hit.cause)
        hit = furniture::contact(paris, point, radius);
    if (!hit.cause)
        hit = storefront::contact(paris, point, radius);
    if (!hit.cause)
        hit = roads.signalContact(point, radius);
    if (!hit.cause && (paris || waterfront))
        cafe::visit(
            paris, F(point), 4.f, seconds,
            [&](const cafe::Table &table, unsigned vacant) {
                if (!hit.cause)
                    hit = cafe::contact(table, point, radius, vacant);
            },
            walker, weather, light, variableWeather, paris && !network);
    if (hit.cause)
        return hit;
    if (!paris) {
        perth_life::streets(F(point), seconds, 3.f, walker);
        if (waterfront && !hit.cause)
            perth_life::visit(F(point), seconds, 3.f, walker);
        return hit;
    }
    paris_walk::visit(F(point), seconds, 3.f, race, walker);
    if (network && !hit.cause)
        promenade::visit(F(point), seconds, 3.f, walker);
    auto cyclist = [&](F p, F forward, F gradient, double d, unsigned i, float, double speed) {
        V axis(forward);
        glm::dmat3 basis(glm::cross(axis, up), up, axis);
        ActorProbe bike{glm::transpose(basis) * (point - V(p)), radius};
        if (!hit.cause && touchesBike(bike, glm::dot(forward, gradient), d, i,
                                      cycles::response(p, forward, i, seconds, drone, speed))) {
            hit = {"Impact avec un cycliste", basis * bike.normal, speed * axis};
        }
    };
    // The cycle path operates independently of motor traffic, like the low banks.
    if (!race && !hit.cause)
        tuileries_mobility::visit(F(point), seconds, 3.f, drone, cyclist, customer);
    if (network && !hit.cause) {
        cycles::visit(F(point), seconds, 3.f, [&](F p, F forward, F gradient, double d, unsigned i) {
            cyclist(p, forward, gradient, d, i, 0.f, (cycles::distanceAt(i, seconds + step) - d) / step);
        });
        roads.linked().bicycle(F(point), seconds, 3.f, cyclist);
        if (!hit.cause)
            marais_vie::bicycle(F(point), seconds, 3.f, cyclist);
    }
    return hit;
}
} // namespace ik
