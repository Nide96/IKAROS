#pragma once
#include "music_room.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace ik {
// J.S. Bach, WTC I, Prelude in C BWV 846/1, bars 1-19. Autograph P 415,
// 1722, and Bach-Gesellschaft XIV (Kroll, 1866). See CREDITS.md.
// A performance on a synthetic, stereo tine piano. Each row gives the
// pitches used by Bach in two identical groups of eight sixteenth notes.
class Prelude {
    static constexpr int keys[][5] = {
        {60, 64, 67, 72, 76}, {60, 62, 69, 74, 77}, {59, 62, 67, 74, 77}, {60, 64, 67, 72, 76},
        {60, 64, 69, 76, 81}, {60, 62, 66, 69, 74}, {59, 62, 67, 74, 79}, {59, 60, 64, 67, 72},
        {57, 60, 64, 67, 72}, {50, 57, 62, 66, 72}, {55, 59, 62, 67, 71}, {55, 58, 64, 67, 73},
        {53, 57, 62, 69, 74}, {53, 56, 62, 65, 71}, {52, 55, 60, 67, 72}, {52, 53, 57, 60, 65},
        {50, 53, 57, 60, 65}, {43, 50, 55, 59, 65}, {48, 52, 55, 60, 64}};
    static constexpr unsigned pattern[] = {0, 1, 2, 3, 4, 2, 3, 4};
    static constexpr float emphasis[] = {1.f, .77f, .76f, .80f, .93f, .64f, .70f, .75f};
    static constexpr int hz = 48000;
    static constexpr unsigned steps = std::size(keys) * 16;
    static constexpr unsigned stepSamples = hz * 15 / 72;
    static constexpr uint32_t lead = 11520;
    // Leave room for the last resonance and for the location sounds.
    static constexpr uint32_t cycle = (steps + 48) * stepSamples;
    uint32_t cursor = 0;
    struct Key {
        uint32_t phase = 0, step = 0, shimmer = 0;
        float gain = 0, decay = 0, pan = 0, attack = 0, tine = 0, bass = 0;
    };
    std::array<Key, 16> fingers{};
    MusicRoom room;
    void strike(unsigned at, float brilliance) {
        unsigned index = pattern[at % 8];
        int key = keys[at / 16][index];
        auto &v = fingers[at % fingers.size()];
        v = {};
        // The oscillator runs one octave below pitch. Its second partial
        // is the fundamental of the key, its first reinforces the left hand.
        v.step = uint32_t(4294967296. * 220. / hz * std::exp2((key - 69) / 12.));
        v.pan = std::clamp(.015f * (key - 61) + (at % 2 == 0 ? -.065f : .065f), -.38f, .38f);
        v.gain = .115f * emphasis[at % 8] * (at % 16 < 8 ? 1.f : .91f);
        v.gain *= 1.f + .083f * std::sin(.067f * at) + .035f * std::cos(.42f * at);
        v.bass = index == 0 ? .69f : index == 1 ? .25f : .045f;
        v.tine = brilliance * (index < 2 ? .53f : .78f);
        v.decay = std::exp(-float(index == 0 ? 2.18 : index == 1 ? 2.75 : 3.85) / hz);
    }

  public:
    void mix(double &left, double &right, float brilliance, bool space = false) {
        if (cursor >= lead && (cursor - lead) % stepSamples == 0) {
            unsigned at = (cursor - lead) / stepSamples;
            if (at < steps)
                strike(at, brilliance);
        }
        // In manual flight leave a full phrase of unscored ambience between
        // performances. Landing or switching to constant restores the keys.
        if (++cursor >= cycle && (!space || cursor >= 2 * cycle))
            cursor = 0;
        const auto &table = sineTable();
        auto sine = [&](uint32_t p) {
            uint32_t i = p >> 20;
            return table[i] + (table[i + 1] - table[i]) * float(p & 0xfffff) * (1.f / 1048576);
        };
        float l = 0, r = 0;
        for (auto &v : fingers) {
            if (v.gain < .000005f)
                continue;
            v.attack += .0068f * (1.f - v.attack);
            v.phase += v.step;
            v.shimmer += 2 * v.step + v.step / 218;
            const auto p = v.phase;
            const float overtone = .25f * sine(4 * p) + .14f * sine(6 * p) + .064f * sine(10 * p);
            // Slightly split the paired tines. The attack is brighter
            // than the sustaining tone and has a wider stereo image.
            const float core = .86f * sine(2 * p) + v.bass * sine(p) + v.tine * overtone;
            const float wave = sine(v.shimmer);
            const float envelope = v.gain * v.attack;
            l += envelope * (core * (1 - v.pan) + .21f * wave);
            r += envelope * (core * (1 + v.pan) + .21f * sine(v.shimmer + 0x20000000u));
            v.gain *= v.decay;
            v.tine *= .99986f;
        }
        room.mix(l, r);
        left += l;
        right += r;
    }
};
} // namespace ik
