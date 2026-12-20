#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ik {
namespace rameaux {
// Distances in fractions of a two-metre spray. The branch root is at uv(.5,0).
struct Point {
    float x, y;
    Point operator+(Point q) const { return {x + q.x, y + q.y}; }
    Point operator-(Point q) const { return {x - q.x, y - q.y}; }
    Point operator*(float t) const { return {x * t, y * t}; }
};
struct Spray {
    uint8_t *pixels;
    int side, species;
    uint32_t seed;
    float jitter(float amplitude) {
        seed = 1664525u * seed + 1013904223u;
        return amplitude * (float(seed >> 8) * (2.f / 16777216.f) - 1.f);
    }
    static float sat(float x) { return std::clamp(x, 0.f, 1.f); }
    // Scan a rotated blade or twig at texel centres. A one-texel ramp keeps
    // subpixel stalks in the mip chain without alpha fringes.
    template <bool twig> void draw(Point a, Point b, float radius, float light = 0) {
        Point axis = b - a;
        float len = std::sqrt(axis.x * axis.x + axis.y * axis.y);
        if (len < .0001f)
            return;
        axis = axis * (1.f / len);
        const int x0 = std::max(0, int((std::min(a.x, b.x) - radius) * side) - 1);
        const int x1 = std::min(side, int((std::max(a.x, b.x) + radius) * side) + 2);
        const int y0 = std::max(0, int((std::min(a.y, b.y) - radius) * side) - 1);
        const int y1 = std::min(side, int((std::max(a.y, b.y) + radius) * side) + 2);
        float pitch = 1.f / side;
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                Point p = {(x + .5f) * pitch - a.x, (y + .5f) * pitch - a.y};
                float t = (p.x * axis.x + p.y * axis.y) / len;
                float w = p.x * axis.y - p.y * axis.x;
                uint8_t *dest = pixels + 4 * (y * side + x);
                if constexpr (twig) {
                    float u = t - sat(t);
                    float d = u == 0.f ? std::abs(w) : std::sqrt(w * w + u * u * len * len);
                    float r = radius * (1.f - .24f * sat(t));
                    float alpha = sat(.5f + side * (r - d));
                    // Track the upward edge separately, including under the leaves.
                    float snow = sat(.4f - .8f * w * axis.x / r) * (.94f - .52f * std::abs(axis.y));
                    dest[1] = std::max(dest[1], uint8_t(255 * alpha + .5f));
                    dest[2] = std::max(dest[2], uint8_t(255 * alpha * snow + .5f));
                } else {
                    if (t <= 0 || t >= 1)
                        continue;
                    // Half-width along a lobed plane leaf, a single chestnut
                    // leaflet, or a cordate lime leaf. Offset the two margins.
                    constexpr float contour[3][13] = {
                        {0, .53f, .78f, .51f, .64f, 1, .75f, .39f, .42f, .31f, .18f, .12f, 0},
                        {0, .19f, .35f, .48f, .65f, .83f, .93f, 1, .89f, .72f, .55f, .29f, 0},
                        {0, .72f, .91f, 1, .98f, .95f, .89f, .79f, .65f, .54f, .39f, .19f, 0}};
                    float index = t * (w < 0 ? 11.8f : 12.f);
                    int i = int(index);
                    auto profile = contour[species];
                    float width = profile[i] + (profile[i + 1] - profile[i]) * (index - i);
                    float across = std::abs(w);
                    float alpha = sat(.5f + side * (radius * width - across));
                    if (alpha <= 0)
                        continue;
                    float vein = sat(1.f - side * across);
                    float tone = light * (.88f + .17f * t + (w > 0 ? .09f : -.06f)) + .14f * vein;
                    dest[0] = uint8_t(dest[0] * (1 - alpha) + 255 * sat(tone) * alpha + .5f);
                    dest[3] = uint8_t(dest[3] * (1 - alpha) + 255 * alpha + .5f);
                }
            }
    }

    void leaf(Point base, float angle, float light) {
        float size = (species == 1 ? .045f : species == 2 ? .057f : .061f) + jitter(.017f);
        const int pairs = species == 1 ? 2 : 0;
        for (int i = -pairs; i <= pairs; i++) {
            float a = angle + i * .62f + jitter(.08f);
            float length = size * (1.f - .09f * std::abs(i));
            Point tip = base + Point{std::sin(a), std::cos(a)} * length;
            float intensity = light + jitter(.067f);
            float width = length * (species == 1 ? .188f : species == 2 ? .38f : .51f) * (1 + jitter(.27f));
            if (base.x < .024f + width || base.x > .976f - width || tip.x < .024f + width ||
                tip.x > .976f - width || tip.y > .976f - width || base.y > .976f - width ||
                tip.y < .024f + width)
                continue;
            draw<false>(base, tip, width, intensity);
        }
    }

    void grow() {
        // Stagger the forks up a wandering central leader. Endpoints leave
        // small windows to the sky even when neighbouring sprays overlap.
        constexpr Point tips[] = {{.13f, .24f}, {.88f, .30f}, {.16f, .49f}, {.83f, .53f}, {.24f, .68f},
                                  {.77f, .73f}, {.39f, .79f}, {.65f, .82f}, {.49f, .877f}};
        Point junction{.5f, 0.f};
        for (int k = 0; k < 9; k++) {
            Point next{.49f + jitter(.019f), .096f + .074f * k + jitter(.018f)};
            draw<true>(junction, next, .013f - .001f * k);
            junction = next;
            Point end = tips[k] + Point{jitter(.045f), jitter(.04f)};
            Point p = junction;
            for (int j = 0; j < 7; j++) {
                Point q = p + (end - p) * (1.f / (7 - j)) + Point{jitter(.016f), jitter(.024f)};
                draw<true>(p, q, .0068f - .00078f * j);
                p = q;
                float a = std::atan2(end.x - junction.x, end.y - junction.y) +
                          (j % 2 ? 1.f : -1.f) * (.98f + jitter(.43f));
                float step = .027f + jitter(.009f);
                Point f = p;
                float shade = (species == 1 ? .558f : .595f) + .19f * f.y + jitter(.145f);
                for (int s = 0; s < 6; s++) {
                    a += jitter(.29f) - .095f * a;
                    Point g = f + Point{std::sin(a), std::cos(a)} * step;
                    if (g.x < .043f || g.x > .957f || g.y < .094f || g.y > .955f)
                        break;
                    draw<true>(f, g, .0027f - .00032f * s);
                    f = g;
                    float turn = a + (s % 2 ? 1.f : -1.f) * (.93f + jitter(.47f));
                    float length = .009f + .022f * float(seed & 255u) / 255.f;
                    Point stalk = f + Point{std::sin(turn), std::cos(turn)} * length;
                    if (stalk.y > .97f || stalk.x < .025f || stalk.x > .975f)
                        stalk = f;
                    draw<true>(f, stalk, .00125f);
                    leaf(stalk, turn, shade + jitter(.12f));
                }
                leaf(f, a, shade + .071f);
            }
        }
    }
};
} // namespace rameaux

// R and A store premultiplied leaf brightness and coverage. G and B store
// wood coverage and premultiplied snow, independent of the leaf layer.
inline void parisRameaux(uint8_t *rgba, int side) {
    for (unsigned i = 0; i < 3; i++) {
        std::fill_n(rgba, side * side * 4, 0);
        rameaux::Spray{rgba, side, int(i), 83179u + i * 239u}.grow();
        rgba += side * side * 4;
    }
}
} // namespace ik
