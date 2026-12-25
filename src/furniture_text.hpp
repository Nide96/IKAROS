#pragma once
#include "furniture_layout.hpp"
#include "mesh.hpp"

namespace ik::furniture::type {
struct Letter {
    uint16_t first, count, offset, size, advance;
};
struct Knot {
    int16_t x, y;
};
#include "furniture_letters.inc"
static_assert(std::size(letters) == alphabet.size());

// Curved outlines are flattened and triangulated offline. Model lettering
// is packed once, stop-specific text is only submitted in the foreground.
inline void write(Mesh &mesh, std::u32string_view line, F centre, float cap, float width, F colour,
                  const Item *instance = nullptr, int material = 8) {
    if (line.empty())
        return;
    auto glyph = [](char32_t c) -> const Letter & {
        const auto id = alphabet.find(c);
        return letters[id == std::u32string_view::npos ? alphabet.size() - 1 : id];
    };
    float length = 0;
    for (auto c : line)
        length += glyph(c).advance;
    const float h = cap / capHeight, w = std::min(width / length, h);
    F p = centre - F(.5f * w * length, .5f * cap, 0);
    const F x = instance ? instance->right() : X, n = instance ? instance->axis : Z;
    if (instance)
        p = instance->at(p.x, p.y, p.z);
    for (auto ch : line) {
        const Letter &c = glyph(ch);
        const unsigned base = mesh.v.size();
        for (unsigned j = 0; j < c.count; ++j) {
            const auto v = knots[c.first + j];
            mesh.add(p + (v.x * w) * x + (v.y * h) * U, n, colour, material);
        }
        for (unsigned j = 0; j < c.size; ++j)
            mesh.idx.push_back(base + indices[c.offset + j]);
        p += x * (w * c.advance);
    }
}
} // namespace ik::furniture::type
