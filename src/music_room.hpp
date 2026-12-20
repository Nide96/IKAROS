#pragma once
#include <array>
#include <cmath>

namespace ik {
// Four unequal lines and a lossless mixing matrix, damped on each pass.
// Keep storage fixed and never allocate inside the render loop.
struct MusicRoom {
    std::array<float, 2269 + 2879 + 3733 + 4211> buffer{};
    float damp[4]{};
    unsigned next[4]{};
    void mix(float &l, float &r) {
        constexpr unsigned size[] = {2269, 2879, 3733, 4211};
        const float sum = .5f * (damp[0] + damp[1] + damp[2] + damp[3]);
        float input[] = {l, r, -.65f * r, .65f * l};
        unsigned base = 0;
        for (int i = 0; i < 4; i++) {
            float &v = buffer[base + next[i]];
            const float returned = v;
            v = input[i] + .76f * (damp[i] - sum);
            damp[i] += .45f * (returned - damp[i]);
            if (std::abs(damp[i]) < 1.e-16f)
                damp[i] = 0;
            if (++next[i] == size[i])
                next[i] = 0;
            base += size[i];
        }
        l += .23f * (damp[0] - damp[2]);
        r += .23f * (damp[1] + damp[3]);
    }
};
inline const auto &sineTable() {
    static const auto wave = [] {
        std::array<float, 4097> result{};
        for (unsigned i = 0; i < 4096; ++i)
            result[i] = float(std::sin(i * (6.283185307179586 / 4096.)));
        return result;
    }();
    return wave;
}
} // namespace ik
