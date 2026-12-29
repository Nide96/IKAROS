#pragma once
#include "paris_walk.hpp"
#include "furniture_text.hpp"

// Original enamel frieze for the south towpath. The walls and vault are
// already solid. Follow the actual skew sections in docs/v124/cite/halage.py.
namespace ik::quais_neuf {
inline constexpr F s{.52164982f, 0, -.85315970f}, q{.85315970f, 0, .52164982f};
inline constexpr F origin{3757.006f, 0, 45.626f};
struct Station {
    float along, shift, floor;
};
inline constexpr Station cuts[]{{-20.94f, 9.08f, 1.50f}, {-18.95f, 8.90f, 1.54f}, {-14, 7.56f, 1.64f},
                                {-8, 5.75f, 1.74f},      {-1.15f, 3.67f, 1.88f},  {.85f, 3.49f, 1.92f}};
inline F axis(Station a) {
    return origin + q * a.along + s * a.shift;
}

inline constexpr F bronze{.56f, .342f, .136f}, cream{.969f, .892f, .677f}, dark{.047f, .103f, .154f},
    gold{.965f, .637f, .196f}, jade{.074f, .422f, .447f}, foam{.477f, .797f, .729f},
    rust{.808f, .282f, .142f}, blue{.104f, .249f, .416f};

struct Print {
    Mesh &m;
    F p, x, n;
    F at(float a, float b, float h) const { return p + x * a + U * b + n * h; }
    void rect(float a, float b, float w, float h, float z, F c, int mat = 0) const {
        m.quad(at(a - w, b - h, z), at(a + w, b - h, z), at(a + w, b + h, z), at(a - w, b + h, z), c, mat);
    }
    void tri(F2 a, F2 b, F2 c, float z, F color) const {
        if ((b.x - a.x) * (c.y - a.y) < (b.y - a.y) * (c.x - a.x))
            std::swap(b, c);
        m.tri(at(a.x, a.y, z), at(b.x, b.y, z), at(c.x, c.y, z), color);
    }
    void line(F2 a, F2 b, float half, float z, F color) const {
        F2 v = glm::normalize(F2(a.y - b.y, b.x - a.x)) * half;
        auto point = [&](F2 u) { return at(u.x, u.y, z); };
        m.quad(point(a - v), point(b - v), point(b + v), point(a + v), color);
    }
    void arc(float a, float b, float inner, float outer, float h, F c, bool full = false) const {
        m.band(at(a, b, h), x, U, inner, outer, c, 0, full ? 32 : 16, 0, full ? 2 * pi : pi);
    }
    void title(std::u32string_view text) const {
        furniture::Item panel{p, n, furniture::Kind::Kiosk};
        furniture::type::write(m, text, {0, .687f, .058f}, .121f, 2.95f, cream, &panel, 0);
    }
    // Triptych motifs use the same sunset and waterline in each bay.
    void draw(int figure, bool detail) const {
        m.box(at(0, 0, .013f), {3.71f, 1.83f, .042f}, bronze, 0, glm::mat3(x, U, n));
        rect(0, 0, 1.817f, .872f, .038f, dark);
        rect(0, .554f, 1.72f, .009f, .041f, gold);
        rect(0, -.305f, 1.72f, .011f, .042f, foam);
        if (detail)
            for (int i = 0; i < 3; i++) {
                const float y = -.43f - i * .145f;
                for (int j = 0; j < 7; j++) {
                    const float a = (j - 3) * .466f + .046f * (i % 2);
                    const float w = .126f + .076f * float(unit(i * 23 + j * 7 + figure));
                    line({a - w, y}, {a, y + .064f}, .015f, .047f, j == 3 ? gold : jade);
                    line({a, y + .064f}, {a + w, y}, .015f, .047f, j == 3 ? gold : foam);
                }
            }
        // Three separate enamel panels, ordered from the arrival direction.
        if (figure == 0) {
            if (detail)
                title(U"LE PONT NEUF");
            arc(0, -.193f, .015f, .612f, .043f, rust);
            for (int j = -1; j <= 1; j++) {
                float a = j * 1.08f;
                arc(a, -.267f, .388f, .475f, .051f, cream);
                rect(a, .254f, .549f, .028f, .055f, gold);
                for (float d : {-.51f, .51f})
                    rect(a + d, -.042f, .037f, .246f, .051f, cream);
            }
        } else if (figure == 1) {
            if (detail)
                title(U"LES VOILES DE LA SEINE");
            arc(.86f, .13f, .01f, .26f, .043f, rust, true);
            rect(-.24f, .07f, .015f, .391f, .048f, gold);
            tri({-.29f, .438f}, {-.29f, -.076f}, {-1.11f, -.076f}, .052f, cream);
            tri({-.19f, .346f}, {.43f, -.076f}, {-.19f, -.076f}, .052f, foam);
            tri({-1.24f, -.124f}, {.702f, -.124f}, {.126f, -.268f}, .054f, rust);
            tri({-1.24f, -.124f}, {-.949f, -.268f}, {.126f, -.268f}, .054f, rust);
        } else {
            if (detail)
                title(U"LE VOL DU HÉRON");
            arc(-.88f, .11f, .014f, .289f, .043f, gold, true);
            tri({-.96f, -.12f}, {.28f, -.17f}, {-.15f, .093f}, .048f, cream);
            tri({.15f, -.097f}, {-.45f, .485f}, {-.88f, .42f}, .052f, foam);
            tri({.15f, -.097f}, {-.88f, .42f}, {-.45f, -.088f}, .052f, jade);
            tri({-.18f, .008f}, {.404f, .468f}, {.144f, .441f}, .047f, blue);
            line({.134f, -.112f}, {.673f, .132f}, .038f, .056f, cream);
            line({.641f, .137f}, {.871f, .137f}, .052f, .058f, cream);
            tri({.881f, .181f}, {1.456f, .076f}, {.881f, .101f}, .064f, gold);
            rect(.78f, .15f, .019f, .019f, .061f, dark);
            for (int i = 0; i < 2; ++i)
                line({-.44f, -.143f}, {-1.5f, -.159f - .077f * i}, .009f, .057f, gold);
        }
    }
};

inline Mesh make(bool detail) {
    Mesh m;
    for (int j = 0; j < 5; ++j) {
        auto a = cuts[j], b = cuts[j + 1];
        F A = axis(a), B = axis(b), centre = (A + B) * .5f, tangent = glm::normalize(B - A);
        for (float sign : {-1.f, 1.f}) {
            F x = sign * tangent, n = glm::cross(x, U), offset = 2.04f * sign * s;
            // Keep the plinth parallel to the slope of the towpath.
            auto wall = [&](F p, float h) { return p + offset + U * h + n * .014f; };
            F l = wall(A, a.floor + .072f), r = wall(B, b.floor + .072f);
            if (sign < 0)
                std::swap(l, r);
            m.quad(l, r, r + U * .258f, l + U * .258f, blue * .72f);
            m.quad(l + U * .267f, r + U * .267f, r + U * .292f, l + U * .292f, bronze);
            if (j == 0 || j == 4)
                continue;
            Print panel{m, centre + offset + U * 3.23f, x, n};
            panel.draw(sign > 0 ? j - 1 : 3 - j, detail);
            // Recessed picture light with a small enamel shade.
            const auto rot = glm::mat3(x, U, n);
            m.box(panel.at(0, 1.057f, .031f), {2.21f, .112f, .079f}, dark, 0, rot);
            m.box(panel.at(0, 1.041f, .071f), {2.03f, .043f, .022f}, cream, 8, rot);
        }
        // Gilt ribs follow the 23 straight facets of the existing arch.
        F middle = .5f * (A + B);
        for (int k = 0; k < 23; ++k) {
            auto point = [&](int i, float x) {
                float angle = float(pi) * (i / 23.f - .5f);
                return middle + tangent * x + s * (2.013f * sinf(angle)) + U * (4.54f + 1.763f * cosf(angle));
            };
            m.quad(point(k, -.079f), point(k + 1, -.079f), point(k + 1, .079f), point(k, .079f),
                   k == 11 ? gold : bronze * .82f);
        }
    }
    return m;
}
inline void append(Mesh &m, F eye, int quality) {
    const F d = eye - F(3751.1f, 3.5f, 34.2f);
    if (glm::dot(d, d) > sq(95.f) || eye.y > 13.f)
        return;
    static const Mesh simple = make(false), full = make(true);
    const auto &part = glm::dot(d, d) < sq(quality >= 2 ? 62.f : quality ? 53.f : 43.f) ? full : simple;
    unsigned base = m.v.size();
    m.v.insert(m.v.end(), part.v.begin(), part.v.end());
    for (unsigned i : part.idx)
        m.idx.push_back(base + i);
}
} // namespace ik::quais_neuf
