#pragma once
#include "mesh.hpp"
namespace ik {
// Feuillage à plusieurs échelles. Une carte contient le tronc, les rameaux
// et leur transmission de lumière. Les niveaux de mip réduisent le scintillement.
inline GLuint spruceMap(bool detailed = false) {
    constexpr int width = 384, height = 768, variants = 4;
    std::vector<unsigned char> data(2 * width * height * variants, 0);
    for (int k = 0; k < variants; k++) {
        unsigned seed = 1721 + 817 * k;
        auto random = [&]() { return float(unit(++seed)); };
        auto branch = [&](F2 a, F2 b, float radius, float value) {
            int n = std::max(1, int(glm::length(b - a) * 1.1f));
            for (int j = 0; j <= n; j++) {
                float s = float(j) / n;
                F2 p = glm::mix(a, b, s);
                float r = radius * (1 - .63f * s) + .6f;
                for (int y = int(p.y - r); y <= int(p.y + r); y++) {
                    if (y < 0 || y >= height)
                        continue;
                    for (int x = int(p.x - r); x <= int(p.x + r); x++) {
                        if (x < 0 || x >= width)
                            continue;
                        float weight = std::clamp(r + .5f - glm::length(F2(x, y) - p), 0.f, 1.f);
                        if (weight <= 0)
                            continue;
                        int off = 2 * ((y * variants + k) * width + x);
                        data[off] = std::max(data[off], (unsigned char)(weight * 255));
                        data[off + 1] = std::max(data[off + 1], (unsigned char)(value * weight * 255));
                    }
                }
            }
        };
        F2 root(width * .5f, 0);
        branch(root, root + F2(0, height - 2), 4.6, .25);
        if (detailed) {
            // Verticilles irréguliers. Le canal vert décrit la lumière sur les aiguilles.
            // Le volume est projeté une fois pour les deux plans de chaque arbre.
            int tiers = 29 + 3 * k;
            for (int i = 0; i < tiers; ++i) {
                float h = .15f + .84f * (i + random() * .92f) / tiers;
                float r = powf(1.f - h, .78f) * (1.f - .044f * k);
                float extent = r * (118.f + 67.f * random());
                float yaw = 6.28f * random();
                for (int j = 0; j < 7; j++) {
                    float a = yaw + (.9f * j) + .32f * random();
                    float len = extent * (.61f + .39f * random());
                    float x = cosf(a), z = sinf(a);
                    float droop = .21f + .29f * random() + r * .18f;
                    float glow = .34f + .21f * random() + .19f * z;
                    auto limb = [&](float u) {
                        return F2(width * .5f + x * u * len,
                                  h * height + len * u * (u * .28f - .19f - droop + z * .13f) +
                                      z * (4.f + 5.f * r));
                    };
                    F2 prev = limb(0);
                    for (int t = 1; t <= 16; t++) {
                        float u = t / 16.f;
                        F2 p = limb(u);
                        branch(prev, p, .36f + r * .91f, .23f);
                        prev = p;
                        for (float side : {-1.f, 1.f}) {
                            float span = len * (.12f + .21f * random()) * (1.15f - .69f * u);
                            F2 axis(x * .42f + z * side * .73f, -.21f - .65f * random() + .54f * u);
                            F2 tip = p + axis * span;
                            float lit = clamp(glow + .18f * u + .16f * (random() - .5f), .13f, .87f);
                            branch(p, tip, .69f + .57f * r, lit);
                            for (int m = 0; m < 8; m++) {
                                F2 b = glm::mix(p, tip, random());
                                F2 dir = axis * .29f + F2(random() - .48f, random() - .39f);
                                branch(b, b + dir * (2.5f + r * 17.f * random()), .42f + .47f * r,
                                       clamp(lit + .26f * dir.y, .07f, .99f));
                            }
                        }
                    }
                }
            }
            continue;
        }
        for (int i = 0; i < 145; i++) {
            float h = .088f + .903f * (i + random()) / 145;
            float sign = i % 2 ? 1.f : -1.f;
            float radius = powf(1. - h, .76f) * (1.f - .085f * k);
            F2 origin(width * .5, h * height);
            float L = radius * (90 + 103 * random());
            F2 d = F2(sign * L, -L * (.17 + .54 * random()));
            float sun = .28 + .38 * random();
            branch(origin, origin + d, 1.8 * radius, sun);
            for (int j = 0; j < 40; j++) {
                float s = (j + random()) / 40;
                F2 p = origin + s * d;
                float a = .4 + random() * .97;
                F2 end = p + F2(sign * (.3 + a), a * (random() - .54)) * ((1.f - s * .6f) * L * .26f + 1.f);
                branch(p, end, 1 + radius * 2.7, sun);
                for (int q = 0; q < 7; q++) {
                    F2 start = glm::mix(p, end, random());
                    float l = 1.f + radius * random() * 18.f;
                    float dx = sign * (.22f + random()), dy = random() * 2.2f - 1.15f;
                    branch(start, start + F2(dx, dy) * l, .73f + radius, sun + .3 * random());
                }
            }
        }
    }
    GLuint map;
    glGenTextures(1, &map);
    glBindTexture(GL_TEXTURE_2D, map);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, width * variants, height, 0, GL_RG, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return map;
}
// Petite station lacustre, accessible depuis l’eau. Les volumes de collision
// utilisent les mêmes implantations dans world.hpp.
inline Mesh outposts() {
    Mesh m;
    F cedar(.42, .236, .13), wood(.26, .145, .092), metal(.095, .135, .17), pane(1, .58, .21);
    for (auto dock : stations) {
        F p(dock);
        float side = p.x > 0 ? 1 : -1;
        auto at = [&](float x, float y, float z) { return p + F(x * side, y, z); };
        auto cuboid = [&](float x, float y, float z, F size, F col, float mat = 0) {
            m.box(at(x, y, z), size, col, mat);
        };
        for (int i = 0; i < 38; i++)
            cuboid(-6.48 + i * .272, -.09, 0, {.266, .18, 7.88}, i % 3 ? cedar : wood, 8);
        for (int i = 0; i < 5; i++)
            for (float z : {-3.78f, 0.f, 3.78f}) {
                float x = -6.38 + i * 2.42;
                m.tubeBetween(at(x, -2.5, z), at(x, .1, z), .14, metal, 8);
                if (i < 4)
                    cuboid(x + 1.21, -.30, z, {2.49, .21, .23}, wood, 8);
                cuboid(x, -.52, z, {.37, .11, .37}, metal);
            }
        for (float z : {-3.92f, 3.92f}) {
            cuboid(-1.41, -.22, z, {10.43, .25, .13}, wood, 8);
            for (int i = 0; i < 4; i++) {
                float xx = -6.38 + i * 2.42;
                for (float s : {-1.f, 1.f})
                    m.tubeBetween(at(xx + 1.21, -.33, z * .96), at(xx + 1.21 + 1.10 * s, -1.23, z * .96),
                                  .066, metal, 6);
            }
        }
        cuboid(-6.62, -.21, 0, {.13, .3, 7.88}, wood, 8);
        for (float z : {-2.45f, -1.89f}) {
            m.tubeBetween(at(-6.81, -1.48, z), at(-6.81, .32, z), .038, chrome, 8);
            m.tubeBetween(at(-6.81, .32, z), at(-6.23, .32, z), .038, chrome, 8);
            m.tubeBetween(at(-6.23, 0, z), at(-6.23, .32, z), .038, chrome, 8);
        }
        for (int i = 0; i < 6; i++)
            m.tubeBetween(at(-6.81, .05 - .251 * i, -2.45), at(-6.81, .05 - .251 * i, -1.89), .044, slate, 8);
        for (int i = 0; i < 15; i++) {
            cuboid(.24, .12 + .213 * i, 0, {6.8, .207, 6.51}, i % 4 ? wood : cedar, 8);
        }
        for (float x : {-3.2f, 3.67f})
            for (float z : {-3.25f, 3.25f})
                cuboid(x, 1.74, z, {.22, 3.5, .22}, cedar, 8);
        for (int i = 0; i < 14; i++) {
            float w = 6.6f * (1.f - i / 14.f);
            cuboid(.24, 3.28f + i * .133f, 0, {w, .135, 6.49}, cedar, 8);
        }
        for (float s : {-1.f, 1.f}) {
            m.box(at(.24 + s * 2.01, 4.14, 0), {4.83, .22, 7.82}, metal, 0, turn(-side * s * .494f, Z));
            m.box(at(.24 + s * 2.01, 4.00, 0), {4.87, .27, 7.79}, wood, 8, turn(-side * s * .494f, Z));
            for (int i = 0; i <= 12; i++)
                m.tubeBetween(at(.24, 5.36f, -3.84 + i * .64), at(.24 + 4.18 * s, 3.13, -3.84 + i * .64),
                              .034, slate, 6);
        }
        cuboid(.24, 5.32, 0, {.26, .19, 7.96}, metal);
        cuboid(2, 4.85, -1.7, {.56, 2.4, .63}, slate);
        cuboid(2, 6.1, -1.7, {.75, .11, .82}, metal);
        for (float z : {-3.31f, 3.31f}) {
            cuboid(.24, 3.98, z, {1.14, .76, .14}, metal);
            for (int i = 0; i < 6; i++)
                cuboid(.24, 3.68 + .12 * i, z * 1.029, {1.23, .06, .12}, wood, 8);
            cuboid(.24, 3.18, z, {7.61, .14, .26}, wood, 8);
            for (float b : {-1.f, 1.f})
                m.tubeBetween(at(.24 + b * 1.1, 3.24, z), at(.24 + b * 2.17, 4., z), .087, wood, 6, 8);
        }
        for (float x : {-1.85f, .24f, 2.33f})
            for (float z : {-3.29f, 3.29f}) {
                cuboid(x, 1.78, z, {1.44, 1.45, .12}, metal);
                for (float q : {-.31f, .31f})
                    for (float h : {-.315f, .315f})
                        cuboid(x + q, 1.78 + h, z * 1.022, {.53, .52, .055}, pane, 15);
                cuboid(x, 1.78, z * 1.032, {.065, 1.35, .052}, wood, 8);
                cuboid(x, 1.06, z * 1.025, {1.6, .11, .31}, cedar, 8);
            }
        for (float z : {-1.9f, 1.9f}) {
            cuboid(-3.21, 1.7, z, {.08, 1.46, 1.47}, metal);
            for (float q : {-.31f, .31f})
                for (float h : {-.32f, .32f})
                    cuboid(-3.28, 1.72 + h, z + q, {.1, .54, .51}, pane, 15);
            cuboid(-3.36, 1.72, z, {.058, 1.41, .066}, cedar, 8);
            cuboid(-3.36, 1.72, z, {.058, .061, 1.31}, cedar, 8);
            cuboid(-3.38, .99, z, {.28, .11, 1.58}, cedar, 8);
        }
        cuboid(-3.21, 1.17, 0, {.24, 2.32, 1.06}, metal);
        for (int j = 0; j < 7; j++)
            cuboid(-3.342, 1.13, -.39 + j * .13, {.055, 2.17, .124}, j % 3 ? wood : cedar, 8);
        cuboid(-3.4, 1.75, 0, {.12, .64, .65}, metal);
        for (float dz : {-.13f, .13f})
            for (float y : {1.62f, 1.88f})
                cuboid(-3.47, y, dz, {.046, .23, .22}, pane, 15);
        cuboid(-3.47, 1.01, .31, {.14, .11, .16}, chrome);
        cuboid(-3.47, .05, 0, {.57, .1, 1.22}, slate);
        cuboid(-3.36, 2.57, 0, {.19, .17, .55}, pane, 9);
        cuboid(-3.39, 2.71, 0, {.33, .11, .76}, metal);
        for (int i = 0; i < 8; i++)
            m.band(at(-5.65, .73, 3.87), X, U, .209, .333, i % 2 ? ivory : F(.93, .19, .04), 0, 6, i * pi / 4,
                   (i + 1) * pi / 4);
        for (float z : {-3.78f, 3.78f}) {
            for (int i = 0; i < 7; i++)
                cuboid(-6.4 + 1.6 * i, .54, z, {.09, 1.09, .09}, wood, 8);
            cuboid(-1.6, 1.02, z, {9.81, .1, .12}, cedar, 8);
            cuboid(-1.6, .51, z, {9.81, .06, .085}, wood, 8);
            cuboid(-6.4, 1.16, z, {.19, .24, .19}, pane, 9);
            for (float y : {1.03f, 1.295f})
                cuboid(-6.4, y, z, {.24, .058, .24}, metal);
            for (float dx : {-.093f, .093f})
                for (float dz : {-.093f, .093f})
                    cuboid(-6.4 + dx, 1.16, z + dz, {.021, .24, .021}, metal);
        }
        for (float z : {-3.07f, -1.12f, 1.12f, 3.07f}) {
            F b = at(-6.75, -.37, z);
            m.band(b, -Z, U, .18, .33, ink, 0, 20);
        }
    }
    return m;
}
} // namespace ik
