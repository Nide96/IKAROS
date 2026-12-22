#pragma once
#include "world.hpp"
#include <epoxy/gl.h>
namespace ik {
constexpr F U{0, 1, 0}, X{1, 0, 0}, Z{0, 0, 1};
constexpr F ink{.052, .075, .103}, slate{.19, .23, .27}, chrome{.53, .61, .65}, ivory{.94, .915, .82},
    amber{1, .39, .066}, cyan{.19, .95, .89}, red{.95, .07, .04};
inline F radial(float r) {
    return X * cosf(r) + Z * sinf(r);
}
struct Vertex {
    F p, n, c;
    float mat;
};
struct Mesh {
    std::vector<Vertex> v;
    std::vector<unsigned> idx;
    unsigned add(F p, F n, F c, float mat = 0) {
        v.push_back({p, n, c, mat});
        return v.size() - 1;
    }
    void face(unsigned a, unsigned b, unsigned c) { idx.insert(idx.end(), {a, b, c}); }
    void tri(F a, F b, F c, F col, float mat = 0) {
        F n = glm::normalize(glm::cross(b - a, c - a));
        unsigned i = add(a, n, col, mat);
        add(b, n, col, mat);
        add(c, n, col, mat);
        face(i, i + 1, i + 2);
    }
    void quad(F a, F b, F c, F d, F col, float mat = 0) {
        F n = glm::normalize(glm::cross(b - a, c - a));
        unsigned i = add(a, n, col, mat);
        add(b, n, col, mat);
        add(c, n, col, mat);
        add(d, n, col, mat);
        face(i, i + 1, i + 2);
        face(i, i + 2, i + 3);
    }
    void box(F p, F size, F col, float mat = 0, glm::mat3 rot = glm::mat3(1)) {
        F a[3] = {rot[0] * size.x * .5f, rot[1] * size.y * .5f, rot[2] * size.z * .5f};
        for (int j = 0; j < 3; j++)
            for (float s : {-1.f, 1.f}) {
                F h = p + a[j] * s, b = a[(j + 1) % 3] * s, c = a[(j + 2) % 3];
                quad(h - b - c, h + b - c, h + b + c, h - b + c, col, mat);
            }
    }
    void tubeBetween(F a, F b, float r, F col, int k = 14, float mat = 0, float r1 = -1) {
        if (r1 < 0)
            r1 = r;
        F h = glm::normalize(b - a), x = glm::normalize(glm::cross(h, abs(h.x) < .85 ? X : Z)),
          y = glm::cross(h, x);
        unsigned base = v.size();
        for (int j = 0; j <= k; j++) {
            float w = j * 2 * pi / k;
            F u = x * cosf(w) + y * sinf(w), n = glm::normalize(u + h * ((r - r1) / glm::length(b - a)));
            add(a + u * r, n, col, mat);
            add(b + u * r1, n, col, mat);
            add(a + u * r, -h, col, mat);
            add(b + u * r1, h, col, mat);
            if (j) {
                unsigned m = base + j * 4;
                face(m - 4, m, m + 1);
                face(m - 4, m + 1, m - 3);
                if (j >= 2) {
                    face(base + 2, m + 2, m - 2);
                    face(base + 3, m - 1, m + 3);
                }
            }
        }
    }
    void disk(F p, float r, float h, F c, int k = 24, float m = 0) {
        tubeBetween(p - U * (h * .5f), p + U * (h * .5f), r, c, k, m);
    }
    void band(F p, F u, F v, float inner, float outer, F c, float mat = 0, int n = 64, float a0 = 0,
              float a1 = 2 * pi) {
        for (int j = 0; j <= n; j++) {
            float a = std::lerp(a0, a1, float(j) / n);
            F s = u * cosf(a) + v * sinf(a), nn = glm::cross(u, v);
            unsigned i = add(p + s * inner, nn, c, mat);
            add(p + s * outer, nn, c, mat);
            if (j) {
                face(i - 2, i - 1, i + 1);
                face(i - 2, i + 1, i);
            }
        }
    }
};
struct Buffer {
    GLuint vao = 0, vbo = 0, ibo = 0;
    GLsizei count = 0;
    void init(const Mesh &m) {
        if (!vao) {
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &vbo);
            glGenBuffers(1, &ibo);
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(Vertex), m.v.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        count = m.idx.size();
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof(unsigned), m.idx.data(), GL_STATIC_DRAW);
        for (unsigned i = 0; i < 4; i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i == 3 ? 1 : 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<void *>(i * sizeof(F)));
        }
    }
    void draw(GLsizei first = 0, GLsizei n = -1) const {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, n < 0 ? count : n, GL_UNSIGNED_INT,
                       reinterpret_cast<void *>(first * sizeof(unsigned)));
    }
    void release() {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ibo);
        glDeleteVertexArrays(1, &vao);
    }
};
inline glm::mat3 turn(float a, F axis = U) {
    return glm::mat3(glm::rotate(M(1), a, axis));
}
// Non-uniform sampling keeps the shoreline dense while stretching the far field.
struct Patch {
    F center, extent;
    GLsizei first, count;
};
struct Frustum {
    std::array<glm::vec4, 6> planes;
    explicit Frustum(const M &vp) {
        auto r = glm::transpose(vp);
        for (int i = 0; i < 3; i++) {
            planes[2 * i] = r[3] + r[i];
            planes[2 * i + 1] = r[3] - r[i];
        }
    }
    bool intersects(const Patch &tile) const {
        for (auto plane : planes) {
            F n(plane);
            if (glm::dot(n, tile.center) + plane.w + glm::dot(glm::abs(n), tile.extent) < -.001f)
                return false;
        }
        return true;
    }
};
inline Mesh mountain(int N, std::vector<Patch> &patches) {
    Mesh m;
    int side = 2 * N + 1;
    m.v.reserve(side * side);
    m.idx.reserve(24 * N * N);
    auto warp = [&](int i) {
        double f = (i - N) / double(N);
        return float(240 * f + 2050 * f * f * f);
    };
    for (int z = 0; z < side; z++)
        for (int x = 0; x < side; x++) {
            float xx = warp(x), zz = warp(z) - 111;
            m.add({xx, float(height(xx, zz)), zz}, U, F(1), 1);
        }
    for (int z = 0; z < side; z++)
        for (int x = 0; x < side; x++) {
            int i = z * side + x;
            F dx = m.v[i + (x < side - 1)].p - m.v[i - (x > 0)].p;
            F dz = m.v[i + side * (z < side - 1)].p - m.v[i - side * (z > 0)].p;
            m.v[i].n = glm::normalize(glm::cross(dz, dx));
            // Horizon local utilisé pour les creux des crêtes et les ombres de versant.
            float horizon = 0, occ = 0;
            auto slope = [&](int a, int b) {
                F delta = m.v[clamp(z + b, 0, side - 1) * side + clamp(x + a, 0, side - 1)].p - m.v[i].p;
                return delta.y / max(.1f, glm::length(delta));
            };
            for (int j : {2, 6, 14, 30}) {
                horizon = max(horizon, slope(-j, -j));
                occ += max(0.f, slope(j, 0) + slope(-j, 0) + slope(0, j) + slope(0, -j));
            }
            m.v[i].c = {max(.58f, 1.07f - .087f * occ), 1.f - float(sm(.23, .71, horizon)), 0.f};
        }
    // Les tuiles partagent leurs sommets. On conserve les bords pour les deux passes.
    patches.clear();
    constexpr int stride = 21;
    for (int z = 0; z < side - 1; z += stride)
        for (int x = 0; x < side - 1; x += stride) {
            F lo = m.v[z * side + x].p, hi = lo;
            auto off = GLsizei(m.idx.size());
            for (int j = z; j <= min(side - 1, z + stride); j++)
                for (int k = x; k <= min(side - 1, x + stride); k++) {
                    int i = j * side + k;
                    lo = glm::min(lo, m.v[i].p);
                    hi = glm::max(hi, m.v[i].p);
                    if (k > x && j > z) {
                        m.face(i - side - 1, i - 1, i);
                        m.face(i - side - 1, i, i - side);
                    }
                }
            patches.push_back({(lo + hi) * .5f, (hi - lo) * .5f + F(.05f), off, GLsizei(m.idx.size()) - off});
        }
    return m;
}
struct Terrain {
    Buffer mesh;
    std::vector<Patch> patches;
    std::vector<GLsizei> counts;
    std::vector<const void *> offsets;
    Mesh init(int detail) {
        auto terrain = mountain(detail, patches);
        mesh.init(terrain);
        counts.reserve(patches.size());
        offsets.reserve(patches.size());
        return terrain;
    }
    int draw(const M &vp) {
        Frustum visible(vp);
        counts.clear();
        offsets.clear();
        int submitted = 0;
        for (auto &tile : patches) {
            if (!visible.intersects(tile))
                continue;
            offsets.push_back(reinterpret_cast<const void *>(sizeof(unsigned) * tile.first));
            counts.push_back(tile.count);
            submitted += tile.count;
        }
        glBindVertexArray(mesh.vao);
        if (!counts.empty())
            glMultiDrawElements(GL_TRIANGLES, counts.data(), GL_UNSIGNED_INT, offsets.data(),
                                GLsizei(counts.size()));
        return submitted / 3;
    }
};
struct Stand {
    F center;
    int first, size;
};
inline Mesh forestMesh(std::vector<Stand> &blocks) {
    Mesh m;
    std::array<std::vector<Fir>, 256> bins;
    for (auto &t : trees()) {
        int x = clamp(int((t.p.x + 560) / 70), 0, 15), z = clamp(int((t.p.z + 640) / 70), 0, 15);
        bins[z * 16 + x].push_back(t);
    }
    for (int j = 0; j < 256; j++) {
        if (bins[j].empty())
            continue;
        int off = m.idx.size();
        F centre{0};
        for (auto &t : bins[j]) {
            centre += t.p;
            F c = glm::mix(F(.093, .184, .11), F(.248, .326, .127),
                           .66f * t.warmth() + .34f * float(unit(int(m.v.size()))));
            for (int a = 0; a < 2; a++) {
                F d = radial(t.yaw + a * float(pi * .5)) * t.r;
                unsigned i = m.add(t.p - d, {-1, 0, t.yaw}, c, 2);
                m.add(t.p + d, {1, 0, t.yaw}, c, 2);
                m.add(t.p + d + U * t.h, {1, 1, t.yaw}, c, 2);
                m.add(t.p - d + U * t.h, {-1, 1, t.yaw}, c, 2);
                m.face(i, i + 1, i + 2);
                m.face(i, i + 2, i + 3);
            }
        }
        blocks.push_back({centre / float(bins[j].size()), off, int(m.idx.size()) - off});
    }
    return m;
}
inline Mesh lake() {
    Mesh m;
    m.quad({-2400, 0, -2400}, {-2400, 0, 2400}, {2400, 0, 2400}, {2400, 0, -2400}, F(1), 6);
    return m;
}
inline Mesh course(bool city = false) {
    Mesh m;
    for (V pp : {start, finish}) {
        if (city && pp.z < 0)
            return m;
        F p(pp);
        F accent = pp.z < 0 ? cyan : amber;
        m.disk(p - U * .24f, pad, .46, slate, 48);
        m.disk(p - U * .012f, pad, .024, ink, 48, 4);
        m.disk(p - U * .52f, pad - .18f, .15, ink, 48);
        for (int k = 0; k < 8; k++) {
            float a = k * pi / 4;
            F d = radial(a), s = radial(a + pi / 2);
            m.tubeBetween(p + 3.38f * d - U * .25f, p + 3.38f * d - U * 3.5f, .14, slate);
            m.tubeBetween(p + 3.38f * d - U * .75f, p + 3.38f * radial(a + pi / 4) - U * 2.7f, .066, chrome,
                          8);
            m.box(p + d * 3.79f - U * .224f, {.16, .22, .71}, accent, 3, turn(-a));
            m.box(p + d * 3.52f + U * .022f, {.15, .04, .62}, accent, 3, turn(-a));
            m.box(p + d * 2.05f + U * .004f, {2.97, .003, .022}, slate, 0, turn(-a));
            for (int n = -2; n <= 2; n++)
                m.disk(p + 3.65f * d + .22f * n * s + U * .008f, .025, .02, chrome, 6);
        }
        m.band(p + U * .008f, X, -Z, 1.58, 1.69, ivory, 14);
        m.band(p + U * .009f, X, -Z, 3.2, 3.24, accent, 3);
        for (int n = 0; n < 64; n++)
            m.band(p + U * .011f, X, -Z, 2.95, 3.13, n % 4 ? ivory : accent, 14, 3, n * pi / 32,
                   (n + .43) * pi / 32);
        for (float d : {-.51f, .51f})
            m.box(p + F(d, .012, 0), {.21, .006, 1.8}, ivory, 14);
        m.box(p + U * .012f, {.93, .006, .2}, ivory, 14);
        m.tri(p + F(0, .014, -2.62), p + F(-.36, .014, -2.03), p + F(.36, .014, -2.03), accent, 3);
    }
    for (int k = 0; k < 3; k++) {
        F p(gate[k]);
        float r = hoop;
        F b(p.x, .07, p.z);
        m.disk(b, .72, .23, ink, 24);
        m.disk(b + U * .17f, .49, .18, amber, 16);
        m.tubeBetween(b, p - r * U, .12, slate, 12);
        for (int j = 0; j < 36; j++) {
            float a = 2 * pi * j / 36, e = 2 * pi * (j + 1) / 36;
            F f = p + r * (X * cosf(a) + U * sinf(a)), g = p + r * (X * cosf(e) + U * sinf(e));
            m.tubeBetween(f - (g - f) * .012f, g + (g - f) * .012f, tube,
                          (j % 9 == 4 || j % 9 == 5) ? ivory
                                                     : (j % 3 == 0 ? F(.31, .169, .086) : F(.128, .151, .16)),
                          12, 13);
            m.tubeBetween(f, f * .93f + g * .07f, .162, ink, 10);
            for (float h : {-.149f, .149f})
                m.band(p + Z * h, X, U, r - .067f, r + .067f, ivory, 10 + k, 5, a + .009f, e - .009f);
            if (j % 9 == 0)
                m.tubeBetween(f, f * .79f + g * .21f, .171, ivory, 10 + k, 10 + k);
        }
    }
    return m;
}
inline Mesh frame() {
    Mesh m;
    const F copper(.84, .33, .109), graphite(.118, .132, .155), rubber(.03, .034, .045);
    // Carbon backbone, damped camera cage, motor bells and windings.
    for (float y : {-.021f, .015f}) {
        m.box({0, y, 0}, {.068, .005, .171}, graphite);
        for (float side : {-1.f, 1.f})
            m.box({side * .034f, y, -.002}, {.0017, .003, .158}, chrome);
    }
    for (float x : {-1.f, 1.f})
        for (float z : {-1.f, 1.f}) {
            F e{x * .084f, 0, z * .084f};
            float a = atan2f(-e.z, e.x);
            F base = e - U * .018f;
            m.box(e * .53f - U * .017f, {.122, .011, .021}, graphite, 0, turn(a));
            m.box(e * .62f - U * .0105f, {.074, .003, .014}, rubber, 0, turn(a));
            m.box(e * .68f - U * .009f, {.012, .003, .019}, amber, 0, turn(a));
            m.disk(base, .017, .011, graphite);
            m.tubeBetween(base - U * .002f, base - U * .049f, .006, graphite, 12, 0, .004);
            m.disk(base - U * .054f, .006, .014, rubber, 12);
            m.disk(e - U * .008f, .013, .008, chrome);
            m.disk(e - U * .002f, .015, .006, ink);
            for (int l = 0; l < 14; l++)
                m.disk(e + radial(l * 2 * pi / 14) * .0108f + U * .0032f, .0026, .009, copper, 8);
            m.disk(e + U * .008f, .014, .003, graphite);
            m.disk(e + U * .011f, .013, .003, amber);
            m.disk(e + U * .015f, .005, .009, chrome, 8);
            m.disk(e + U * .023f, .0048, .005, slate, 6);
            m.disk(e + U * .026f, .002, .001, chrome, 8);
            m.disk(base - U * .008f, .012, .002, z > 0 ? red : cyan, 18, 3);
            F post(x * .028, 0, z * .067);
            m.tubeBetween(post - .02f * U, post + .018f * U, .0036, amber, 12);
            m.disk(post + .019f * U, .0038, .002, chrome, 6);
            for (int l = 0; l < 3; l++) {
                F off = radial(a + pi * .5f) * (.0033f * (l - 1));
                m.tubeBetween(e * .23f + off - U * .004f, e * .96f + off - U * .006f, .0015,
                              l == 1 ? amber : ink, 7);
            }
        }
    for (int l = 0; l < 3; l++) {
        F h(0, l * .01f - .012f, 0);
        m.box(h, {.055, .003, .066}, {.06, .22, .20});
        for (int j = 0; j < 9; j++)
            m.box(h + F(.027, .001, j * .0065 - .026), {.002, .003, .004}, copper);
        m.box(h + F(0, .003, 0), {.019, .005, .019}, ink);
    }
    m.box({0, .036, .009}, {.051, .035, .092}, slate);
    for (int j = 0; j < 6; j++)
        m.box({0, .0215f + j * .0059f, .009f}, {.052, .0053, .0925}, j == 5 ? amber : graphite);
    for (float z : {-.017f, .037f}) {
        m.box({0, .036, z}, {.055, .040, .014}, rubber);
        m.box({.026, .041, z}, {.006, .012, .017}, chrome);
        for (int j = -3; j <= 3; j++)
            m.box({j * .006, .0562, z}, {.003, .0007, .009}, graphite);
    }
    m.box({0, .054, .009}, {.034, .001, .025}, ivory);
    for (int j = 0; j < 5; j++)
        m.box({-.012 + j * .005, .055, .009}, {.002, .001, .017}, ink);
    for (float s : {-1.f, 1.f}) {
        m.box({s * .024, 0, -.074}, {.007, .043, .039}, amber);
        m.tubeBetween({s * .027, .001, -.077}, {s * .031, .001, -.077}, .007, graphite, 12);
        m.tubeBetween({s * .03, .001, -.077}, {s * .032, .001, -.077}, .003, chrome, 6);
        m.box({s * .022, .006, .087}, {.018, .006, .004}, red, 3);
        m.tubeBetween({s * .014, .038, .049}, {s * .013, .042, .076}, .0028, s > 0 ? red : rubber, 10);
        m.tubeBetween({s * .013, .042, .076}, {s * .019, .004, .066}, .0028, s > 0 ? red : rubber, 10);
        m.tubeBetween({s * .01, .002, .079}, {s * .032, .052, .125}, .0017, graphite, 9);
        m.tubeBetween({s * .032, .052, .125}, {s * .037, .065, .137}, .004, amber, 12);
    }
    for (float side : {-1.f, 1.f}) {
        for (int j = 0; j < 4; j++)
            m.box({side * .027, .031, -.006 + j * .006}, {.0018, .012, .0029}, .96f * amber, 0,
                  turn(-.37f, X));
        for (float z : {-.017f, .037f})
            m.box({side * .028, .037, z}, {.002, .008, .009}, graphite);
        for (int j = 0; j < 5; j++)
            m.box({side * (.004 + .004 * j), .0185, -.066 + .003 * j}, {.002, .001, .012}, chrome, 0,
                  turn(-side * .65f));
        m.tubeBetween({side * .024, .003, -.047}, {side * .034, -.012, -.006}, .0023, red, 9);
        m.tubeBetween({side * .025, .006, -.047}, {side * .036, -.007, -.009}, .0018, ink, 9);
    }
    m.box({0, 0, -.073}, {.042, .035, .031}, graphite);
    auto lens = [&](float z, float r, F col) { m.tubeBetween({0, 0, z}, {0, 0, z - .004}, r, col, 36); };
    lens(-.087, .018, slate);
    lens(-.09, .0165, ink);
    lens(-.093, .015, chrome);
    lens(-.094, .014, ink);
    lens(-.096, .0105, {.08, .22, .32});
    lens(-.097, .007, {.012, .046, .09});
    m.tubeBetween({.003, .004, -.101}, {.003, .004, -.102}, .0021, ivory, 12, 3);
    return m;
}
inline GLuint forestLight() {
    constexpr int side = 1536;
    constexpr float px = 1.5f;
    std::vector<unsigned char> map(side * side, 255);
    for (const auto &t : trees()) {
        float cx = (t.p.x + 512) * px, cz = (t.p.z + 592) * px;
        float width = t.r * px + .6f, len = t.h * px * 1.07f;
        for (int j = max(0, int(cz - width)); j < min(side, int(cz + len + width)); j++)
            for (int i = max(0, int(cx - width)); i < min(side, int(cx + len + width)); i++) {
                float s = ((i - cx) * .82f + (j - cz) * .57f) / len,
                      d = ((i - cx) * .57f - (j - cz) * .82f) / width;
                float shade = expf(-1.6f * d * d - 3.f * sq(s - .30f));
                map[j * side + i] = min(map[j * side + i], (unsigned char)(255 - 159 * shade));
            }
    }
    GLuint result;
    glGenTextures(1, &result);
    glBindTexture(GL_TEXTURE_2D, result);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, side, side, 0, GL_RED, GL_UNSIGNED_BYTE, map.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return result;
}
inline Mesh rotor() {
    Mesh m;
    for (int k = 0; k < 3; k++) {
        float a = k * 2 * pi / 3;
        F u = radial(a), v = radial(a + pi * .5f);
        for (int j = 0; j < 10; j++) {
            auto pt = [&](float t, float sign) {
                return (.002f + .061f * t) * u +
                       v * (.013f * t * t + sign * (.004f + .0035f * sinf(t * pi) - .002f * t)) +
                       U * (.0028f * t * t + sign * (.0023f - .001f * t));
            };
            float t = j * .1f;
            F c = j > 8 ? amber : F(.108, .158, .18);
            m.quad(pt(t, -1), pt(t, 1), pt(t + .1f, 1), pt(t + .1f, -1), c);
        }
    }
    m.disk({0, 0, 0}, .006, .003, ink, 16);
    return m;
}
} // namespace ik
