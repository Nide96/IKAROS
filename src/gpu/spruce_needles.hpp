#pragma once
#include "paris_rameaux.hpp"

namespace ik::gpu::spruce {
// Same premultiplied R/A needle luminance/coverage and G/B twig/snow
// channels as the city cutouts. Both masks are generated once at loading.
constexpr int needleLayers = 2;
inline void needles(uint8_t *rgba, int side) {
    using rameaux::Point;
    std::fill_n(rgba, needleLayers * 4 * side * side, 0);
    rameaux::Spray b{rgba, side, 1, 1549851};
    auto rnd = [&] { return .5f + b.jitter(.5f); };
    // A fan of lateral shoots, rooted at (.5,0). Its diamond footprint
    // maps onto the two sloping sides of every folded bough.
    b.draw<true>({.5f, .015f}, {.5f, .982f}, .011f);
    for (float sign : {-1.f, 1.f}) {
        for (int i = 0; i < 26; ++i) {
            float y = .069f + (i + rnd()) * .032f;
            float width = std::min(y * 1.14f, (1.f - y) * .68f) * (.66f + .3f * rnd());
            Point a{.5f, y}, d{sign * width, width * (.19f + .29f * rnd())};
            b.draw<true>(a, a + d, .0049f);
            float light = .29f + .37f * rnd() + .14f * y;
            for (int j = 0; j < 12; ++j) {
                float t = (j + rnd()) / 12.f;
                Point root = a + d * t;
                Point shoot{sign * (.014f + .036f * rnd()), (j % 2 ? 1.f : -1.f) * (.013f + .045f * rnd())};
                b.draw<false>(root, root + shoot, .0081f, light);
                for (int k = 0; k < 9; ++k) {
                    Point base = root + shoot * rnd();
                    Point blade{sign * (.008f + .023f * rnd()), b.jitter(.027f)};
                    b.draw<false>(base, base + blade, .0026f, light + .16f * t + b.jitter(.16f));
                }
            }
        }
    }

    // At long range a complete crown is only a few pixels wide. Use two
    // independently grown projections, without hard edges on the atlas seam.
    b.pixels += side * side * 4;
    for (int view = 0; view < 2; ++view) {
        float x = .25f + .5f * view;
        b.draw<true>({x, .013f}, {x, .991f}, .007f);
        for (int i = 0; i < 27; ++i) {
            float h = .155f + i * .0308f;
            for (int j = 0; j < 6; ++j) {
                float reach = (1.f - h) * (.127f + .104f * rnd());
                Point start{x, h + b.jitter(.017f)};
                Point d{j & 1 ? reach : -reach, reach * (.07f - .41f * rnd())};
                float light = .25f + .17f * h + .35f * rnd();
                b.draw<true>(start, start + d, .0036f);
                for (int k = 0; k < 23; ++k) {
                    float t = (k + rnd()) / 23.f;
                    Point p = start + d * t;
                    Point q =
                        p + Point{d.x * (.033f + .095f * rnd()), (.46f - rnd()) * (.008f + .29f * reach)};
                    b.draw<false>(p, q, .0049f, light + .16f * t);
                    for (int s = 0; s < 4; ++s) {
                        auto a = p + (q - p) * rnd();
                        b.draw<false>(a, a + Point{b.jitter(.01f), b.jitter(.013f)}, .0028f,
                                      light + b.jitter(.2f));
                    }
                }
            }
        }
    }
}
} // namespace ik::gpu::spruce
