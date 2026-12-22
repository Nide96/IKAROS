#pragma once
#include "world.hpp"

namespace ik::cycles {
// Local metres, with +Z along the bicycle. Rendering and fixed-step contacts
// sample the same crank angle, including when seeking in a replay.
constexpr F back{0, .34, -.53}, front{0, .34, .53}, crank{0, .305, -.06}, seat{0, .91, -.165},
    stem{0, .86, .411}, handle = stem + F(0, .147, 0);
constexpr unsigned riderSeed(unsigned index) {
    return 3179 + 37 * index;
}

struct Limbs {
    F socket, knee, foot, pedal, shoulder, elbow, hand;
};
struct Rider {
    F hip, head;
    std::array<Limbs, 2> sides;
};
inline F duck(F2 response) {
    return {.124f * response.x, -.14f * response.y, .04f * response.y};
}
inline Rider rider(unsigned seed, double distance, F2 response = {}) {
    constexpr F x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    float phase = float(fmod(distance * (2 * pi / 4.64) + seed, 2 * pi));
    Rider pose;
    pose.hip = seat + .097f * y + .016f * sinf(phase) * x;
    pose.head = pose.hip + F(0, .52f + .009f * cosf(2 * phase), .37f);
    F shift = duck(response);
    pose.head += shift;
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f;
        auto &p = pose.sides[i];
        p.pedal = crank + s * (.137f * x + .165f * (y * cosf(phase) + z * sinf(phase)));
        p.foot = p.pedal + F(0, .067, -.048);
        p.socket = pose.hip + .095f * s * x;
        // Two .43 m leg segments meet at the forward circle intersection.
        F delta = p.foot - p.socket;
        p.knee = p.socket + .5f * delta +
                 glm::normalize(glm::cross(delta, x)) *
                     sqrtf(max(0.f, .43f * .43f - .25f * glm::dot(delta, delta)));
        p.shoulder = pose.hip + F(s * .155, .36, .225) + .77f * shift;
        p.elbow = pose.hip + F(s * .232, .155, .352) + .41f * shift;
        p.hand = handle + .24f * s * x;
    }
    return pose;
}

// Follow the slope at the wheels, tapering to an upright rider.
inline float gradeOffset(float height, float forward, float slope) {
    return clamp(2.f * (1.18f - height), 0.f, 1.f) * slope * forward;
}
} // namespace ik::cycles
