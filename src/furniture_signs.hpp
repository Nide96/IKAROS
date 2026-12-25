#pragma once
#include "furniture_models.hpp"

namespace ik::furniture::detail {
// A small extra layer only for the boards that can actually be read.
// The common shelters, seats and presses stay in indexed instance groups.
inline void board(Mesh &m, const Item &i, float distance) {
    const bool paris = i.kind == Kind::Shelter;
    const auto &stop = paris ? parisStops[i.stop - 1] : perthStops[i.stop - 1];
    const float t = 1.f - float(sm(23., 34., distance));
    const F paint = paris ? cast : pine, accent = paris ? lagoon : F(.285, .652, .309);
    type::write(m, stop.name, {0, 2.399, .838}, .137f, 2.757f, glm::mix(paint, pearl, t), &i, 0);
    if (!stop.ref.empty())
        type::write(m, stop.ref, {-1.127, 2.064, -.408}, .076f, .565f, glm::mix(accent, pearl, t), &i, 0);
    // Alternate waterfront, tower and skyline prints. All paths, framing
    // and screen-printed colours are original. No image atlas or external ad.
    const bool waterfront = i.stop % 2 == 0;
    const F blank = paris ? F(.113, .253, .479) : lagoon;
    const F sky = paris ? (waterfront ? F(.269, .486, .591) : F(.876, .384, .235))
                        : (waterfront ? F(.118, .327, .544) : F(.196, .542, .585));
    auto v = [&](float x, float y, float d) {
        return i.at(1.198f + x * .308f, 1.23f + y * .914f, -.421f + d * .0038f);
    };
    auto strip = [&](float a, float b, float lo, float hi, F c, float d) {
        m.quad(v(a, lo, d), v(b, lo, d), v(b, hi, d), v(a, hi, d), glm::mix(blank, c, t));
    };
    auto triangle = [&](F a, F b, F c, F col) { m.tri(a, b, c, glm::mix(blank, col, t)); };
    strip(-1, 1, -1, 1, sky, 0);
    strip(-.77f, .77f, .523f, .534f, pearl, 1);
    const auto title = paris ? (waterfront ? U"SEINE" : U"PARIS") : (waterfront ? U"SWAN" : U"PERTH");
    type::write(m, title, {1.198, 1.909, -.411}, .11f, .501f, glm::mix(blank, pearl, t), &i, 0);
    const F sun = waterfront ? F(1, .671, .257) : F(1, .883, .552);
    const float cx = waterfront ? -.454f : .402f;
    for (int k = 0; k < 16; ++k) {
        auto edge = [&](int j) {
            float a = j * float(pi) / 8;
            return v(cx + .375f * cosf(a), .261f + .127f * sinf(a), 1);
        };
        triangle(v(cx, .261f, 1), edge(k), edge(k + 1), sun);
    }
    if (waterfront) {
        for (int j = 0; j < 7; ++j) {
            const float x = -.994f + j * .281f;
            const float h = .038f * ((j * 5 + i.stop) % 7);
            strip(x, x + .269f, -.354f, -.092f + h, ink, 2);
            if (j % 2)
                strip(x + .06f, x + .177f, -.093f + h, -.051f + h, ink, 2);
        }
        triangle(v(-.358, -.299, 3), v(.234, -.283, 3), v(.234, .401, 3), pearl);
        triangle(v(.271, -.28, 3), v(.743, -.262, 3), v(.271, .176, 3), bronze);
        triangle(v(-.547, -.321, 3), v(.833, -.321, 3), v(.22, -.466, 3), pearl);
    } else if (paris) {
        triangle(v(-.846, -.394, 2), v(.293, -.394, 2), v(-.303, .403, 2), ink);
        triangle(v(-.612, -.394, 3), v(.036, -.394, 3), v(-.303, -.165, 3), sky);
        strip(-.759f, .157f, -.169f, -.127f, ink, 4);
        strip(-.536f, -.052f, .05f, .081f, ink, 4);
        strip(-.318f, -.282f, .319f, .452f, ink, 4);
    } else {
        for (int j = 0; j < 5; ++j) {
            float x = -.969f + j * .395f;
            float h = .099f + ((j * 7 + i.stop) % 5) * .084f;
            strip(x, x + .355f, -.379f, h - .104f, j % 2 ? cast : ink, 2);
            strip(x + .057f, x + .294f, h - .105f, h - .066f, j % 2 ? cast : ink, 2);
            for (int k = 0; k < 3; ++k)
                strip(x + .064f, x + .19f, h - .182f - k * .059f, h - .166f - k * .059f, sun, 3);
        }
    }
    strip(-1, 1, -1, -.38, waterfront ? lagoon : ink, 5);
    for (int j = 0; j < 6; ++j) {
        float u = -.762f + .142f * ((j * 3 + i.stop) % 5);
        strip(u, u + .656f, -.47f - j * .058f, -.451f - j * .058f, j % 2 ? silver : sky, 6);
    }
    strip(-1, 1, -1, -.903f, pearl, 6);
}
} // namespace ik::furniture::detail
