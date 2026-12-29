#pragma once
#include "tuileries_space.hpp"

namespace ik {
// Four damped, decorrelated delay lines at the existing internal 48 kHz.
// Only the dry air/rotor bus enters the room, before UI and music mixing.
struct UrbanEcho {
    static constexpr int lengths[]{1289, 1667, 2029, 2609};
    std::array<float, 7594> samples{};
    std::array<int, 4> heads{};
    std::array<float, 4> poles{};
    double room = 0., level = 0., balance = 0., target = 0., nearWall = 0., tunnel = 0.;
    bool active = false;
    void prepare(V p, V cameraRight, bool paris, bool deck) {
        const auto place = paris ? tuileries::locate(p) : tuileries::Interior{};
        tunnel = place.wet();
        target = place ? tunnel : (paris && deck ? .53 : 0.);
        nearWall = 0.;
        if (place) {
            V normal = tuileries::point(place.u, 1.) - tuileries::point(place.u);
            nearWall = .16 * place.lateral * glm::dot(cameraRight, normal);
        }
        active = active || target > 0.;
    }
    void mix(double &left, double &right) {
        if (!active)
            return;
        level += (target - level) * (target > level ? .00065 : .00024);
        if (target == 0. && level < .00001) {
            samples.fill(0.f);
            poles.fill(0.f);
            level = room = balance = 0.;
            active = false;
            return;
        }
        balance += .00048 * (nearWall - balance);
        room += .0005 * (tunnel - room);
        const float input = float(.5 * (left + right) * level);
        float mean = 0.f;
        int offset = 0;
        for (int i = 0; i < 4; i++) {
            float x = samples[offset + heads[i]];
            poles[i] += .47f * (x - poles[i]);
            mean += poles[i] * .5f;
            offset += lengths[i];
        }
        offset = 0;
        // Orthogonal feedback with a shorter decay under an open arch.
        const float gain = float(.54 + .23 * room);
        for (int i = 0; i < 4; i++) {
            samples[offset + heads[i]] = input + gain * (mean - poles[i]);
            if (++heads[i] == lengths[i])
                heads[i] = 0;
            offset += lengths[i];
        }
        double wet = .225 * std::min(1., level * 3.);
        left += wet * (1. - balance) * (poles[0] + poles[2] - .38 * poles[1]);
        right += wet * (1. + balance) * (poles[1] + poles[3] - .38 * poles[2]);
    }
};
} // namespace ik
