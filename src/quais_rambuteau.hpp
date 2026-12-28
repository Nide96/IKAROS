#pragma once
#include "montorgueil_walks.hpp"

// The upper walkway of the Forum and René-Cassin have their own population.
// These loops follow the street outside, in the same absolute time frame.
namespace ik::rambuteau {
using cadet_walks::way;
using city_walks::Person;
#include "quais_rambuteau_routes.inc"

constexpr unsigned firstSeed = 5100079u, stride = 1217u, step = montorgueil_walks::step;

inline bool near(F eye, float r) {
    return eye.x >= 3980.f - r && eye.x <= 4670.f + r && std::abs(eye.y - 8.5f) <= 2.f + r &&
           std::abs(eye.z + 579.97f - (eye.x - 4296.80f) * .351f) < 18.f + 1.07f * r;
}
inline void visit(bool paris, F eye, double seconds, float r, const paris_walk::Aircraft &drone,
                  auto callback) {
    if (!paris || !near(eye, r))
        return;
    for (unsigned i = 0; i < std::size(ways); ++i) {
        const auto &w = ways[i];
        const auto &c = w.route;
        if (!cadet_walks::nearStreet(c, eye, r))
            continue;
        const unsigned first = firstSeed + i * stride;
        const float room = std::min(.89f, .52f * c.radius);
        const double pace = (w.windows[0].x ? .96 : 1.08) + .28 * unit(first + 1);
        paris_walk::circuit(
            eye, seconds, r, c.length, c.radius, room, int(c.parties), first, step, unit(first), pace, false,
            [&](paris_walk::Track path) {
                if (std::abs(path.dx) >= .99999f)
                    path.dy *= .075f;
                return city_walks::ground(c, path, grades);
            },
            [&](const paris_walk::Place &place, double walk, unsigned seed, bool) {
                // Choose one window per planned stop. Picking the nearest window
                // every frame can swing the head between opposite storefronts.
                auto focus = w;
                if (place.destination >= 0 && w.windows[0].x != 0.f) {
                    const bool out = glm::dot(place.forward, F(c.axis.x, 0, c.axis.y)) >= 0;
                    const float u = .5f + (out ? .23f : -.23f) * (place.destination - 1);
                    const F2 goal = c.start + c.axis * (u * c.length);
                    float best = 1.e8f;
                    focus.windows = {};
                    for (auto window : w.windows) {
                        if (window.x == 0.f)
                            break;
                        auto delta = window - goal;
                        float weight = glm::dot(delta, delta);
                        if (weight < best) {
                            best = weight;
                            focus.windows[0] = window;
                        }
                    }
                }
                auto person =
                    montorgueil_walks::pedestrian(focus, place, walk, seed, (seed - first) / step, drone);
                if (person.bodyTurn != 0.f) {
                    person.bodyTurn *= .42f;
                    person.place.forward = cosf(person.bodyTurn) * place.forward +
                                           sinf(person.bodyTurn) * glm::cross(place.forward, F(up));
                }
                // Keep the phone low. Shield the face with the free arm.
                if (person.place.manner.phone)
                    person.place.manner.shield = std::abs(person.place.manner.shield);
                callback(person);
            },
            2.45f);
    }
}
} // namespace ik::rambuteau
