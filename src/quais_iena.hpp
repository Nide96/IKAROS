#pragma once
#include "paris_walk.hpp"

// Stone courses on the five surveyed soffits. The tower landing is skewed by
// 75 cm across the deck. Use both ends of each strip, including its diagonal.
namespace ik::quais_iena {
struct Cut {
    F low, high;
};
#include "quais_iena_coupes.inc"
inline F world(F local) {
    return F(95.98f, 0, -375.43f) + local.x * F(acrossIena) +
           (13.66f + .011f * local.x + local.z) * F(upstream) + local.y * U;
}
inline F at(const Cut &a, const Cut &b, float u, float t) {
    if (t >= u)
        return world((1 - t) * a.low + (t - u) * a.high + u * b.high);
    return world((1 - u) * a.low + t * b.high + (u - t) * b.low);
}
inline constexpr F brass{.468, .307, .136}, joint{.284, .255, .221}, coping{.681, .613, .504},
    iron{.076, .103, .119}, light{1, .729, .398};
inline void barrel(Mesh &m, int arch, bool close) {
    auto &profile = spans[arch];
    for (int j = 0; j < 20; ++j) {
        const auto &a = profile[j], &b = profile[j + 1];
        auto skin = [&](float u, float v, float depth) { return at(a, b, u, v) - depth * U; };
        auto band = [&](float l, float r, float back, float front, float depth, F color, float mat = 0) {
            m.quad(skin(l, back, depth), skin(l, front, depth), skin(r, front, depth), skin(r, back, depth),
                   color, mat);
        };
        // Pairs of archivolts at each portal with a fine bronze fillet.
        for (float t : {.013f, .987f}) {
            float s = t < .5f ? 1.f : -1.f;
            band(0, 1, t - .011f, t + .011f, .039f, coping * (.89f + .034f * ((j + arch) % 4)));
            band(0, 1, t + s * .014f - .0018f, t + s * .014f + .0018f, .027f, brass);
        }
        // Keep the original stone visible through the staggered joints.
        if (close) {
            for (int k = 0; k < 16; k++) {
                float lo = k / 16.f, hi = (k + 1) / 16.f;
                float shift = (j % 2 ? .5f : 0.f) / 16.f;
                float u = std::max(.03f, lo + shift), v = std::min(.97f, hi + shift);
                if (v - u < .003f)
                    continue;
                // Irregular quarry tones avoid a diagonal stripe repeating
                // every seven stones. Material 15 adds a filtered grain.
                const unsigned seed = unsigned(arch * 320 + j * 16 + k);
                float tone = .852f + .10f * float(unit(2173 + seed));
                band(.01f, .99f, u + .0005f, v - .0005f, .014f, coping * tone, 15);
            }
            band(0, .012f, .03f, .97f, .021f, joint);
        }
        for (float t : {.265f, .50f, .735f}) {
            band(0, 1, t - .005f, t + .005f, .036f, coping * .79f);
            if (close)
                band(0, 1, t - .0008f, t + .0008f, .042f, joint);
        }
    }
}
inline void pier(Mesh &m, int arch, int edge, bool close) {
    auto &cut = spans[arch][edge];
    float side = edge == 0 ? 1.f : -1.f;
    F across = side * F(acrossIena);
    auto point = [&](float t, float h, float d) {
        F q = world(glm::mix(cut.low, cut.high, .5f + t / 33.90f));
        return q + (h - q.y) * U + d * across;
    };
    auto strip = [&](float t, float w, float y, float height, float depth, F color, float mat = 0) {
        m.quad(point(t - w, y, depth), point(t + w, y, depth), point(t + w, y + height, depth),
               point(t - w, y + height, depth), color, mat);
    };
    // Let the resident wet masonry reach its own waterline. A second,
    // uniformly tinted plate here covered all stone courses and algae.
    strip(0, 15.45f, .435f, .023f, .021f, joint);
    strip(0, 15.45f, 2.50f, .241f, .026f, coping);
    strip(0, 15.45f, 2.741f, .094f, .03f, iron);
    strip(0, 15.45f, 2.835f, .064f, .028f, brass);
    for (int i = -2; i <= 2; ++i) {
        float t = 6.9f * i;
        // A warm glazed inset between the two brass end stops.
        strip(t, .84f, 2.75f, .071f, .034f, light, 8);
        if (close) {
            for (float q : {-.85f, .85f})
                strip(t + q, .035f, 2.727f, .122f, .037f, brass);
            strip(t, .93f, 2.46f, .036f, .03f, joint);
        }
    }
    if (!close)
        return;
    for (int row = 0; row < 5; row++) {
        float y = .46f + .408f * row;
        strip(0, 15.45f, y, .016f, .021f, joint);
        for (int k = -10; k <= 10; ++k)
            strip((k + .5f * (row % 2)) * 1.46f, .008f, y + .016f, .392f, .019f, joint);
    }
    for (float t : {-12.1f, 12.1f}) {
        // Enamel water-level staffs, with alternating decimetre ticks.
        strip(t, .184f, .13f, 2.26f, .025f, iron);
        strip(t, .155f, .17f, 2.18f, .032f, ivory);
        for (int k = 0; k < 22; k++)
            strip(t + (k % 2 ? -.056f : .056f), .088f, .20f + k * .10f, .047f, .038f,
                  k % 5 ? iron : F(.66, .103, .054));
    }
}
inline Mesh build(int arch, bool close) {
    Mesh m;
    barrel(m, arch, close);
    if (arch > 0)
        pier(m, arch, 0, close);
    if (arch < 4)
        pier(m, arch, 20, close);
    return m;
}
inline void append(Mesh &m, F eye, int quality) {
    if (eye.y > 21.f || glm::distance(eye, F(ienaPier)) > 167.f)
        return;
    for (int i = 0; i < 5; ++i) {
        F center = world(glm::mix(spans[i][10].low, spans[i][10].high, .5f));
        float distance = glm::distance(eye, center);
        if (distance > 93.f)
            continue;
        static const auto parts = [] {
            std::array<std::array<Mesh, 2>, 5> all;
            for (int a = 0; a < 5; ++a)
                for (int b = 0; b < 2; ++b)
                    all[a][b] = build(a, b);
            return all;
        }();
        const auto &piece = parts[i][distance < (quality == 2 ? 44.f : quality ? 34.f : 21.f)];
        unsigned base = m.v.size();
        m.v.insert(m.v.end(), piece.v.begin(), piece.v.end());
        for (unsigned j : piece.idx)
            m.idx.push_back(base + j);
    }
}
} // namespace ik::quais_iena
