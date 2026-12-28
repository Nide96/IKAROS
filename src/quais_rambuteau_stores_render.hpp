#pragma once
#include "quais_rambuteau_glass.hpp"
#include "furniture_text.hpp"

namespace ik::rambuteau {
inline Mesh canvas(const Store &s, bool lettering) {
    constexpr F pigments[]{{.51, .063, .078},  {.044, .237, .196}, {.099, .16, .245},
                           {.777, .303, .133}, {.284, .171, .128}, {.132, .255, .341}};
    constexpr F linen{.926, .868, .746}, trim{.789, .589, .325}, iron{.098, .088, .083};
    const F color = pigments[s.palette % std::size(pigments)];
    auto f = s.frame();
    Mesh m;
    frontage(m, s, color, lettering);
    const auto point = [&](float side, bool open) { return s.foot + f * s.corner(side, open); };
    const int bands = s.palette % 2 ? 1 : 2 * int(4.f * s.halfWidth) + 1;
    for (int j = 0; j < bands; ++j) {
        float x = 2.f * j / bands - 1.f, y = 2.f * (j + 1) / bands - 1.f;
        F a = point(x, false), b = point(y, false), c = point(y, true), d = point(x, true);
        F shade = j % 2 ? linen : color;
        // Both actor renderers light both sides of the same cloth.
        m.quad(a, d, c, b, shade);
    }
    const float h = s.lip - s.fringe * .5f;
    m.box(s.at(0, s.hinge, .025), {2 * s.halfWidth + .06f, .18, .284}, iron, 0, f);
    m.box(s.at(0, h, s.reach), {2 * s.halfWidth, s.fringe, .046}, color, 0, f);
    auto stripe = [&](float x0, float x1, float y, float half, F shade) {
        float z = s.reach + .031f;
        m.quad(s.at(x0, y - half, z), s.at(x1, y - half, z), s.at(x1, y + half, z), s.at(x0, y + half, z),
               shade);
    };
    // Omit end caps embedded inside the hinge and the valance. Rails at
    // both levels keep identical silhouettes from below and from above.
    auto arm = [&](F a, F b, float radius) {
        F x = s.across() * radius, y = glm::normalize(glm::cross(b - a, x)) * radius;
        for (float sign : {-1.f, 1.f}) {
            m.quad(a + x - sign * y, b + x - sign * y, b - x - sign * y, a - x - sign * y, iron);
            m.quad(a + sign * x + y, b + sign * x + y, b + sign * x - y, a + sign * x - y, iron);
        }
    };
    for (float side : {-1.f, 1.f}) {
        stripe(-s.halfWidth, s.halfWidth, h + side * .136f, .009f, trim);
        arm(point(side, false), point(side, true), .022f);
        float x = side * (s.halfWidth - .19f);
        arm(s.at(x, s.lip, .012f), s.at(x, s.lip, s.reach), .019f);
    }
    if (lettering) {
        const furniture::Item fascia{s.at(0, h, s.reach + .033f), s.front, furniture::Kind::Kiosk};
        constexpr float cap = .174f;
        furniture::type::write(m, s.title, F(0), cap, s.halfWidth * 1.41f, linen, &fascia, 0);
        // Framing adapts to the actual advance of the store name, including accents.
        float advance = 0.f;
        for (char32_t c : s.title) {
            auto index = furniture::type::alphabet.find(c);
            if (index != std::u32string_view::npos)
                advance += furniture::type::letters[index].advance;
        }
        float titleHalf = std::min(s.halfWidth * .705f, .5f * cap * advance / furniture::type::capHeight);
        for (float side : {-1.f, 1.f}) {
            float x = side * (s.halfWidth - .164f), z = s.reach + .033f;
            float a = side * (titleHalf + .107f), b = x - side * .117f;
            if ((b - a) * side > .04f)
                stripe(a, b, h, .008f, trim);
            m.quad(s.at(x - .094f, h, z), s.at(x, h - .087f, z), s.at(x + .094f, h, z), s.at(x, h + .087f, z),
                   trim, 4);
            m.quad(s.at(x - .044f, h, z + .006f), s.at(x, h - .042f, z + .006f),
                   s.at(x + .044f, h, z + .006f), s.at(x, h + .042f, z + .006f), linen);
        }
    }
    return m;
}
inline void drawStores(Mesh &mesh, F eye) {
    if (!near(eye, 132.f))
        return;
    static const auto bank = [] {
        std::array<std::array<Mesh, 2>, std::size(stores)> out{};
        for (size_t j = 0; j < out.size(); ++j)
            for (int lod = 0; lod < 2; ++lod) {
                auto &mesh = out[j][lod];
                mesh = canvas(stores[j], lod == 1);
                mesh.v.shrink_to_fit();
                mesh.idx.shrink_to_fit();
            }
        return out;
    }();
    for (size_t i = 0; i < bank.size(); ++i) {
        float d = glm::distance(stores[i].foot, eye);
        if (d > 130.f)
            continue;
        const Mesh &m = bank[i][d < 48.f];
        unsigned base = mesh.v.size();
        mesh.v.insert(mesh.v.end(), m.v.begin(), m.v.end());
        for (auto k : m.idx)
            mesh.idx.push_back(base + k);
    }
}
} // namespace ik::rambuteau
