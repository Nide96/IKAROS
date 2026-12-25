#pragma once
#include "perth.hpp"
#include "resources.hpp"

// Background only. The physical surface and the near meshes stay independent.
// IKV1 terrain in metres. IKB1 and IKB2 blocks use quarter-metre coordinates
// relative to x=3072 m. All use tile-local indices and decimetre heights.
// IKB2 adds a separate byte pair per vertex after each tile's Point array.
namespace ik::panorama {
struct Point {
    int16_t x, z, decimetres;
    uint8_t rgb[3], lift;
};
static_assert(sizeof(Point) == 10);
constexpr int material = 57, blockMaterial = 58;
struct Tile : Bounds {
    unsigned first = 0, count = 0;
    bool inRange(F eye, float inner) const {
        const F d = glm::abs(eye - .5f * (lo + hi)), half = .5f * (hi - lo);
        const F near = glm::max(F(0), d - half), far = d + half;
        return glm::dot(near, near) < 5750.f * 5750.f && glm::dot(far, far) > inner * inner;
    }
};
struct Mesh {
    std::vector<QuayVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<Tile> tiles;
};
inline void append(Mesh &m, const std::filesystem::path &path, bool blocks) {
    std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(path.c_str(), "rb"), gzclose);
    if (!f && !std::filesystem::exists(path))
        return; // Maps distributed before 0.23.
    const std::runtime_error invalid("Paris • panorama invalide ou incomplet");
    auto read = [&](void *p, unsigned n) {
        if (!f || gzread(f.get(), p, n) != int(n))
            throw invalid;
    };
    char magic[4];
    uint32_t count;
    read(magic, 4);
    read(&count, 4);
    const bool surveyed = blocks && !std::memcmp(magic, "IKB2", 4);
    if ((!surveyed && std::memcmp(magic, blocks ? "IKB1" : "IKV1", 4)) || !count || count > 1400)
        throw invalid;
    const size_t v0 = m.vertices.size(), i0 = m.indices.size();
    m.vertices.reserve(v0 + count * (blocks ? 700 : 180));
    m.indices.reserve(i0 + count * (blocks ? 2850 : 860));
    m.tiles.reserve(m.tiles.size() + count);
    std::vector<Point> points;
    std::vector<std::array<uint8_t, 2>> tones;
    std::vector<uint16_t> ids;
    for (unsigned n = 0; n < count; ++n) {
        uint32_t nv, ni;
        read(&nv, 4);
        read(&ni, 4);
        if (nv < 3 || nv > (blocks ? 4096u : 1089u) || !ni || ni % 3 || ni > (blocks ? 16384u : 6144u) ||
            m.vertices.size() - v0 + nv > (blocks ? 900000u : 500000u) ||
            m.indices.size() - i0 + ni > (blocks ? 3800000u : 2500000u))
            throw invalid;
        points.resize(nv);
        ids.resize(ni);
        read(points.data(), nv * sizeof(Point));
        if (surveyed) {
            tones.resize(nv);
            read(tones.data(), nv * 2);
        }
        read(ids.data(), ni * sizeof(uint16_t));
        Tile tile;
        tile.first = unsigned(m.indices.size());
        tile.count = ni;
        unsigned base = unsigned(m.vertices.size());
        for (unsigned j = 0; j < nv; ++j) {
            const auto &p = points[j];
            const float x = blocks ? 3072.f + p.x * .25f : float(p.x);
            const float z = blocks ? p.z * .25f : float(p.z);
            if (x < -2304 || x > 8448 || std::abs(z) > 4352 || p.decimetres < -300 || p.decimetres > 4200 ||
                p.lift < 1)
                throw invalid;
            QuayVertex v{
                {x, p.decimetres * .1f, z},     {0, 127, 0}, uint8_t(blocks ? blockMaterial : material),
                {p.rgb[0], p.rgb[1], p.rgb[2]}, p.lift,      {0, 0}};
            if (surveyed) {
                // Reuse the half-precision UV channels of the shared vertex.
                // No extra attributes or texture lookups on either renderer.
                const auto [light, warmth] = tones[j];
                // A zero pair is reserved for a surveyed monument. Its
                // source mesh already carries separate stone, roof and glass.
                if ((light || warmth) && (light < 40 || light > 216 || warmth < 32 || warmth > 224))
                    throw invalid;
                v.uv[0] = glm::packHalf1x16(light ? light / 255.f : -1.f);
                v.uv[1] = glm::packHalf1x16(light ? (int(warmth) - 128) / 255.f : 0.f);
            }
            tile.add(v.p);
            tile.add(v.p - F(0, float(p.lift), 0));
            m.vertices.push_back(v);
        }
        for (unsigned i : ids) {
            if (i >= nv)
                throw invalid;
            m.indices.push_back(base + i);
        }
        const float side = blocks ? 512.f : 256.f;
        if (tile.hi.x - tile.lo.x > side || tile.hi.z - tile.lo.z > side)
            throw invalid;
        m.tiles.push_back(tile);
    }
    if (gzgetc(f.get()) != -1 || !gzeof(f.get()) || gzclose(f.release()) != Z_OK)
        throw invalid;
}
inline Mesh load(const std::filesystem::path &path) {
    Mesh m;
    append(m, path, false);
    return m;
}
inline Mesh load() {
    auto m = load(resource("assets/paris/horizon.ikv"));
    if (!m.tiles.empty())
        append(m, resource("assets/paris/ilots.ikv"), true);
    return m;
}
} // namespace ik::panorama
