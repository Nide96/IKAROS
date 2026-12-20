#pragma once
#include "paris_festival.hpp"
#include <fstream>
#include <cstring>
#include <tuple>
#include <zlib.h>

namespace ik::festival {
// The offline survey stores pairs of indices into the sorted IKL1 inventory.
// A self-pair is a single lantern crown. File order never determines a colour.
struct Fixture {
    unsigned a, b;
};
static_assert(sizeof(Fixture) == 8);
constexpr float lift = 1.52f;
inline unsigned fingerprint(const std::vector<F> &lamps) {
    return crc32(0, reinterpret_cast<const Bytef *>(lamps.data()), uInt(lamps.size() * sizeof(F)));
}
inline std::vector<F> ordered(std::vector<F> lamps) {
    std::sort(lamps.begin(), lamps.end(),
              [](F a, F b) { return std::tie(a.x, a.z, a.y) < std::tie(b.x, b.z, b.y); });
    return lamps;
}

// No dependency on the streaming cache or the mutable physics broad phase.
// Position each span once, index its midpoint, then send only a pair of vec4s
// per visible copy to the actor pipeline (including the river reflection).
class Districts {
    struct Placement {
        F a, delta;
        bool single;
    };
    static int cell(float v) { return int(clamp((v + 4096.f) / 128.f, 0.f, 63.f)); }
    std::array<std::vector<Placement>, 4096> tiles;

  public:
    Districts(const std::filesystem::path &path, const std::vector<F> &inventory) {
        auto lamps = ordered(inventory);
        std::ifstream in(path, std::ios::binary);
        char magic[4];
        unsigned count, hash;
        auto invalid = [] {
            throw std::runtime_error("Paris • décor de Noël incompatible avec les lampadaires");
        };
        if (!in.read(magic, 4) || std::memcmp(magic, "IKX1", 4) ||
            !in.read(reinterpret_cast<char *>(&hash), 4) || !in.read(reinterpret_cast<char *>(&count), 4) ||
            hash != fingerprint(lamps) || !count || count > lamps.size())
            invalid();
        std::vector<bool> used(lamps.size());
        for (unsigned i = 0; i < count; ++i) {
            Fixture f;
            if (!in.read(reinterpret_cast<char *>(&f), sizeof(f)) || f.a >= lamps.size() ||
                f.b >= lamps.size() || used[f.a] || used[f.b])
                invalid();
            used[f.a] = used[f.b] = true;
            F a = lamps[f.a] + lift * U, d = lamps[f.b] - lamps[f.a], center = a + .5f * d;
            if (!std::isfinite(glm::length(center)) ||
                (f.a != f.b && (glm::length(d) < 10.f || glm::length(d) > 30.f || abs(d.y) > 1.55f)))
                invalid();
            tiles[cell(center.z) * 64 + cell(center.x - 2048)].push_back({a, d, f.a == f.b});
        }
        if (in.peek() != EOF)
            invalid();
    }

    template <class Callback> void visit(F eye, F view, int quality, Callback submit) const {
        float range = quality == 0 ? 136.f : quality == 1 ? 207.f : 265.f;
        for (int z = cell(eye.z - range); z <= cell(eye.z + range); ++z)
            for (int x = cell(eye.x - 2048 - range); x <= cell(eye.x - 2048 + range); ++x)
                for (const auto &[a, d, single] : tiles[z * 64 + x]) {
                    F to = a + .5f * d - eye;
                    float r2 = glm::dot(to, to);
                    if (r2 >= range * range || glm::dot(to * F(1, 0, 1), view) < -.42f * sqrtf(r2) - 16.f)
                        continue;
                    bool detail = r2 < sq(quality == 0 ? 38.f : quality == 1 ? 65.f : 90.f);
                    unsigned id = 2 * unsigned(single) + unsigned(detail);
                    // Entire blocks share an accent. Keep timing local to each lamppost.
                    float scheme = fmodf(abs(floorf(a.x / 175.f) + 3.f * floorf(a.z / 175.f)), 4.f);
                    submit(id, glm::vec4(a, fmodf(a.x * .47f + a.z * .61f, 6.283185f)), glm::vec4(d, scheme));
                }
    }
};

// The x component of the normal stores the attachment fraction for these
// unlit meshes. All dimensions other than the wire length stay in metres.
inline Mesh fixtureModel(unsigned id) {
    Mesh m;
    bool single = id >= 2, fine = id % 2;
    auto attach = [&](unsigned start, float u) {
        for (; start < m.v.size(); ++start) {
            auto &v = m.v[start];
            v.n = F(u, 0, 0);
            v.mat = v.mat == light ? 10.f : 9.f;
        }
    };
    auto mast = [&](float u) {
        unsigned start = m.v.size();
        m.tubeBetween(-1.23f * U, .035f * U, .046f, fir, 4);
        bulb(m, F(0), .105f, pearl);
        attach(start, u);
    };
    mast(0);
    if (single) {
        // Faceted stars in two planes, with an open, fine metal ring.
        unsigned first = m.v.size();
        for (F axis : {X, Z}) {
            star(m, F(0), axis, .595f, gold);
            if (fine) {
                m.band(F(0), axis, U, .69f, .735f, pearl, light, 24);
                for (float s : {-1.f, 1.f})
                    bulb(m, axis * (s * .71f), .078f, ruby);
            }
        }
        attach(first, 0.f);
        return m;
    }
    mast(1);
    auto curve = [](float u) { return U * (-2.48f * u * (1.f - u)); };
    int steps = fine ? 16 : 8;
    for (int j = 0; j < steps; ++j) {
        float u = float(j) / steps, v = float(j + 1) / steps;
        // A crossed filament is visible even from directly overhead.
        for (F side : {U, Z}) {
            F w = (fine ? .028f : .052f) * side;
            unsigned first = m.add(curve(u) + w, F(u, 0, 0), gold * .64f, 10);
            m.add(curve(u) - w, F(u, 0, 0), gold * .64f, 10);
            m.add(curve(v) - w, F(v, 0, 0), gold * .64f, 10);
            m.add(curve(v) + w, F(v, 0, 0), gold * .64f, 10);
            m.face(first, first + 1, first + 2);
            m.face(first, first + 2, first + 3);
        }
        float t = .5f * (u + v);
        F p = curve(t);
        unsigned first = m.v.size();
        F tone = j % 4 == 0 ? ruby : j % 2 ? gold : pearl;
        float fall = j % 3 == 0 ? .48f : .23f;
        if (fine) {
            m.tubeBetween(p, p - fall * U, .022f, pearl, 3, light);
            bulb(m, p, .069f, pearl);
        }
        bulb(m, p - (fine ? fall : .092f) * U, fine ? .095f : .155f, tone);
        attach(first, t);
    }
    auto first = m.v.size();
    star(m, curve(.5f) - .51f * U, X, .51f, pearl);
    if (fine) {
        for (float s : {-.12f, .12f})
            star(m, curve(.5f) - .51f * U + s * Z, X, .37f, gold);
    }
    attach(first, .5f);
    return m;
}
inline const Mesh &fixture(unsigned id) {
    static const std::array<Mesh, 4> fixtures{fixtureModel(0), fixtureModel(1), fixtureModel(2),
                                              fixtureModel(3)};
    return fixtures.at(id);
}
} // namespace ik::festival
