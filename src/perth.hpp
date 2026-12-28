#pragma once
#include "resources.hpp"
#include "world.hpp"
#include "actor_probe.hpp"
#include "map_startup.hpp"
#include <zlib.h>
#include <bit>
#include <memory>
#include <mutex>
#include <span>
#include <stdexcept>

namespace ik {
constexpr V quay(76, 0, -75), pontoon(47, 1.20, -46);
constexpr double perthRadius = 6000, perthCeiling = 1500;
struct LaunchSite {
    const char *name;
    V probe;
    V target = quay;
};
constexpr std::array<LaunchSite, 6> perthSites{{{"ELIZABETH QUAY", pontoon},
                                                {"PARC OUEST", {-2005, 380, 31}},
                                                {"TERRASSE EST", {1976, 380, -523}},
                                                {"RIVE SUD", {120, 380, 3326}},
                                                {"TOIT NORD", {-1280, 380, -4693}},
                                                {"HORIZON EST", {5310, 380, -326}}}};
inline V eight(double t) {
    return quay + V(29 * sin(t), 2, 15 * sin(2 * t));
}
// 24 bytes per vertex. Full float positions for centimetre-scale FPV contacts.
struct QuayVertex {
    F p;
    int8_t n[3];
    uint8_t id, rgb[3], params;
    uint16_t uv[2];
};
static_assert(sizeof(QuayVertex) == 24);
// Only upward faces can support the skids. A gutter, a canopy or the underside of
// an overhang still blocks the hull. The river surface is handled separately.
enum class Site { None, Pad, Roof, Terrain, Deck, Obstacle, Pool };
inline const char *siteName(Site s) {
    switch (s) {
    case Site::Pad:
        return "PONTON";
    case Site::Roof:
        return "TOIT";
    case Site::Terrain:
        return "SOL";
    case Site::Deck:
        return "DALLE";
    case Site::Obstacle:
        return "OBSTACLE";
    case Site::Pool:
        return "BASSIN";
    default:
        return "";
    }
}
struct Surface {
    Site kind = Site::None;
    V point{0}, normal{up};
    static constexpr double minUp = .984807753012208; // cos(10 degrees)
    explicit operator bool() const { return kind != Site::None; }
    bool supports() const {
        return *this && kind != Site::Obstacle && kind != Site::Pool && normal.y >= minUp;
    }
    double gap(V p) const { return glm::dot(normal, p - point); }
    // Rotate the aircraft's local up onto the supporting plane, retaining its heading.
    Q tilt() const { return glm::normalize(Q(1. + normal.y, normal.z, 0., -normal.x)); }
};
struct Bounds {
    F lo{1e8f}, hi{-1e8f};
    void add(F p) {
        lo = glm::min(lo, p);
        hi = glm::max(hi, p);
    }
    bool overlaps(const Bounds &b) const {
        return glm::all(glm::lessThanEqual(lo, b.hi)) && glm::all(glm::greaterThanEqual(hi, b.lo));
    }
};
struct Sector : Bounds {
    std::array<unsigned, 4> levels;
    unsigned first = 0, proxy = 0;
    bool surface = false;
};
class CollisionMesh {
    struct Node : Bounds {
        unsigned begin = 0, count = 0, right = 0;
    };
    std::vector<Node> nodes;
    std::vector<unsigned> indices;
    static constexpr unsigned leaf = 12;
    // At the last full depth there are k equally split ranges, of size
    // floor(n/k) or ceil(n/k). Each range longer than a leaf splits once more.
    // The full binary tree has two nodes per leaf minus one.
    static unsigned nodeCount(unsigned n) {
        if (n <= leaf)
            return 1;
        const unsigned k = std::bit_floor(n / leaf);
        return 2 * (k + std::min(k, n - k * leaf)) - 1;
    }
    // Median BVH. Its triangle set is independent of every visual LOD.
    void split(unsigned i, unsigned start, unsigned end, unsigned lanes) {
        auto &node = nodes[i];
        for (unsigned j = start; j < end; ++j) {
            const auto *v = &vertices[indices[j]];
            for (int k = 0; k < 3; ++k)
                node.add(v[k].p);
        }
        if (end - start <= leaf) {
            node.begin = start;
            node.count = end - start;
        } else {
            auto d = node.hi - node.lo;
            int k = d.x > d.y ? 0 : 1;
            if (d.z > d[k])
                k = 2;
            auto sum = [&](unsigned j) {
                return vertices[j].p[k] + vertices[j + 1].p[k] + vertices[j + 2].p[k];
            };
            unsigned mid = (start + end) / 2;
            std::nth_element(indices.begin() + start, indices.begin() + mid, indices.begin() + end,
                             [&](unsigned a, unsigned b) { return sum(a) < sum(b); });
            // Both index and node ranges are disjoint. Preserve the exact
            // depth-first visit order, including ties on coplanar surfaces.
            node.right = i + 1 + nodeCount(mid - start);
            if (lanes > 1 && end - start >= 65'536) {
                map_startup::Task left(true, [=, this] { split(i + 1, start, mid, lanes / 2); });
                split(node.right, mid, end, lanes - lanes / 2);
                left.wait();
            } else {
                split(i + 1, start, mid, 1);
                split(node.right, mid, end, 1);
            }
        }
    }
    static Site site(const QuayVertex *v) {
        if (v->id == 29)
            return Site::Pool;
        // The geographic and landmark layers have opposite winding conventions.
        // Authored normals determine which side is up. Slopes come from positions.
        if (v[0].n[1] <= 0)
            return Site::Obstacle;
        switch (v[0].id) {
        case 4:
        case 10:
        case 22:
        case 34: // Canopée. The real incline still determines landability.
            return Site::Roof;
        case 5:
        case 31:
        case 41: // Beaubourg paving belongs to the terrain grid.
            return Site::Terrain;
        case 0:
        case 8:
        case 9:
        case 21:
        case 23:
        case 36: // Stone paving and public walkways in Les Halles.
            return Site::Deck;
        default:
            return Site::Obstacle;
        }
    }

  public:
    // The four rotor rays, skids and hull often stay in the same tiny part
    // of a district for many physics ticks. Cache only the overlapping BVH
    // leaves in traversal order. Every query repeats the exact leaf tests.
    struct Neighborhood {
        Bounds area;
        std::vector<unsigned> leaves;
    };

  private:
    void gather(unsigned i, Neighborhood &near) const {
        const auto &n = nodes[i];
        if (!n.overlaps(near.area))
            return;
        if (n.right) {
            gather(i + 1, near);
            gather(n.right, near);
        } else
            near.leaves.push_back(i);
    }
    const auto &candidates(const Bounds &box, Neighborhood &near) const {
        if (!glm::all(glm::greaterThanEqual(box.lo, near.area.lo)) ||
            !glm::all(glm::lessThanEqual(box.hi, near.area.hi))) {
            near.area = {box.lo - F(.8f), box.hi + F(.8f)};
            near.leaves.clear();
            gather(0, near);
        }
        return near.leaves;
    }
    void traceDown(unsigned i, V origin, double &bottom, Surface &out) const {
        const auto &n = nodes[i];
        if (origin.x < n.lo.x || origin.x > n.hi.x || origin.z < n.lo.z || origin.z > n.hi.z ||
            origin.y < n.lo.y || bottom > n.hi.y)
            return;
        if (n.right) {
            traceDown(i + 1, origin, bottom, out);
            traceDown(n.right, origin, bottom, out);
            return;
        }
        for (unsigned j = n.begin; j < n.begin + n.count; ++j) {
            auto *v = &vertices[indices[j]];
            V a(v[0].p), b = V(v[1].p) - a, c = V(v[2].p) - a, r = origin - a;
            V face = glm::cross(b, c);
            if (abs(face.y) < 1.e-11)
                continue;
            double u = (r.z * c.x - r.x * c.z) / face.y;
            double w = (b.z * r.x - b.x * r.z) / face.y;
            if (u < -1.e-8 || w < -1.e-8 || u + w > 1.00000001)
                continue;
            double y = a.y + u * b.y + w * c.y;
            if (y < bottom || y > origin.y || (out.supports() && y == bottom))
                continue;
            bottom = y;
            out = {site(v), V(origin.x, y, origin.z), glm::normalize(face.y < 0 ? -face : face)};
        }
    }
    // The inflated collision ellipsoid can touch a gentle slope before the actual skids.
    // Exempt only the local plane on a top-down approach, never a wall or parapet.
    static bool sameFloor(const QuayVertex *v, const Surface &floor) {
        if (site(v) == Site::Obstacle || site(v) == Site::Pool)
            return false;
        V a(v[0].p), face = glm::cross(V(v[1].p) - a, V(v[2].p) - a);
        double length = glm::length(face);
        return length > 1.e-11 && abs(face.y) >= Surface::minUp * length &&
               abs(glm::dot(face, floor.point - a)) < .008 * length &&
               abs(glm::dot(face, floor.normal)) > .995 * length;
    }
    // Squared distance from the origin to a segment, also handles zero area faces.
    static double edge(V a, V b) {
        V h = ActorProbe::closestEdge(a, b);
        return glm::dot(h, h);
    }
    static bool touches(V a, V b, V c) {
        V n = glm::cross(b - a, c - a);
        double nn = glm::dot(n, n);
        if (sq(glm::dot(n, a)) > nn)
            return false;
        if (nn > 1e-18 && ActorProbe::inside(a, b, c, n))
            return true;
        return min({edge(a, b), edge(b, c), edge(c, a)}) <= 1.;
    }
    // Resolve only the winning triangle. The distance test uses a unit sphere
    // in scaled coordinates, so the normal transforms by inverse transpose.
    static Surface contactSurface(const QuayVertex *v, V p, V inv) {
        V a = (V(v[0].p) - p) * inv, b = (V(v[1].p) - p) * inv, c = (V(v[2].p) - p) * inv;
        V n = glm::cross(b - a, c - a);
        V q = ActorProbe::closestFace(a, b, c, n);
        V outward = (glm::dot(q, q) > 1.e-18 ? -q : n) * inv;
        return {site(v), p + q / inv, outward / max(1.e-12, glm::length(outward))};
    }
    const QuayVertex *find(unsigned i, const Bounds &box, V p, V inv, const Surface *floor) const {
        const auto &n = nodes[i];
        if (!n.overlaps(box))
            return nullptr;
        if (n.right) {
            auto left = find(i + 1, box, p, inv, floor);
            return left ? left : find(n.right, box, p, inv, floor);
        }
        for (unsigned j = n.begin; j < n.begin + n.count; ++j) {
            auto v = &vertices[indices[j]];
            if (touches((V(v[0].p) - p) * inv, (V(v[1].p) - p) * inv, (V(v[2].p) - p) * inv) &&
                !(floor && sameFloor(v, *floor)))
                return v;
        }
        return nullptr;
    }

  public:
    std::vector<QuayVertex> vertices;
    void buildIndex(std::span<const Sector> sectors = {}, unsigned lanes = 1) {
        // A jet of spray should neither block the camera nor act as a solid
        // arch. Its animated surface is visual only, the pool itself is not.
        indices.clear();
        indices.reserve(vertices.size() / 3);
        auto include = [&](unsigned first, unsigned end) {
            for (unsigned i = first; i + 2 < end; i += 3)
                if (vertices[i].id != 30)
                    indices.push_back(i);
        };
        if (sectors.empty())
            include(0, vertices.size());
        else
            for (const auto &s : sectors)
                include(s.first, s.first + s.levels.back());
        nodes.clear();
        nodes.resize(nodeCount(indices.size()));
        split(0, 0, indices.size(), map_startup::lanes(lanes));
    }
    void lower(V p, double &bottom, Surface &out, Neighborhood *near = nullptr) const {
        // Long launch and landing probes should not displace the local cache.
        if (!near || p.y - bottom > 1.)
            return traceDown(0, p, bottom, out);
        for (auto i : candidates({F(p.x, bottom, p.z), F(p)}, *near))
            traceDown(i, p, bottom, out);
    }
    bool hit(const Bounds &box, V p, V inv, const Surface *floor, Surface *impact = nullptr,
             Neighborhood *near = nullptr) const {
        const QuayVertex *triangle = nullptr;
        if (near) {
            for (auto i : candidates(box, *near))
                if ((triangle = find(i, box, p, inv, floor)))
                    break;
        } else
            triangle = find(0, box, p, inv, floor);
        if (triangle && impact)
            *impact = contactSurface(triangle, p, inv);
        return triangle != nullptr;
    }
};
} // namespace ik
#include "perth_bridge.hpp"
#include "metro.hpp"
#include "paris.hpp"
#include "paris_pont_alexandre.hpp"
#include "paris_pont_iena.hpp"
namespace ik {
class ResidentCity : public CollisionMesh {
    struct Run {
        unsigned first, end;
    };
    // These runs refer to exact faces in the immutable IKP2. Replacements
    // own both the visible surface and contacts. Preserve all sector starts,
    // the collision-free distant proxy and any differently packed revisions.
    bool replaceResident(unsigned cell, unsigned faces, uLong crc, std::span<const Run> removed) {
        if (cells.size() <= cell || cells[cell].levels.back() != 3 * faces)
            return false;
        auto &s = cells[cell];
        auto *start = vertices.data() + s.first;
        if (crc32(0, reinterpret_cast<const Bytef *>(start), 3 * faces * sizeof(QuayVertex)) != crc)
            return false;
        unsigned kept = 0, cursor = 0;
        auto keepTo = [&](unsigned end) {
            if (kept != cursor)
                std::memmove(start + 3 * kept, start + 3 * cursor, 3 * (end - cursor) * sizeof(QuayVertex));
            kept += end - cursor;
        };
        for (auto r : removed) {
            keepTo(r.first);
            cursor = r.end;
        }
        keepTo(faces);
        s.levels[1] = s.levels[2] = s.levels[3] = 3 * kept;
        return true;
    }

    // The Montparnasse maintenance roof is below the public deck.
    // Keep the ground and the first office sill fixed. Register the top
    // of the original shell with the roof_band median (class 6).
    static void alignMaine(std::span<QuayVertex> tower) {
        constexpr float base = 32.16f, scale = (231.19f - base) / (233.483368f - base);
        for (auto &vertex : tower)
            if (vertex.p.y > base)
                vertex.p.y = base + (vertex.p.y - base) * scale;
    }

    // The pinned Elizabeth Quay mesh includes 18 rigid people on the east
    // bank. Their 66 faces each are split across sectors and LODs, sometimes
    // even sharing a footprint with a tree. Use the exact packed vertex runs
    // from tools/perth_pack.py, never a spatial cut through the promenade.
    void clearEastBank() {
        struct Run {
            unsigned first, count;
        };
        static constexpr Run people[]{
            {1894500, 144}, {1894680, 54},  {1895880, 144}, {1901538, 54},  {1953360, 144},
            {1953570, 54},  {1953816, 54},  {1953906, 6},   {1961073, 144}, {1961301, 288},
            {1962450, 54},  {1962540, 108}, {1971003, 432}, {1973172, 162}, {1997187, 576},
            {1997799, 216}, {2064321, 141}, {2067648, 54},  {2084976, 525}, {2089416, 210}};
        uLong fingerprint = 0;
        for (auto r : people) {
            if (r.first + r.count > vertices.size())
                return;
            fingerprint = crc32(fingerprint, reinterpret_cast<const Bytef *>(&vertices[r.first]),
                                r.count * sizeof(QuayVertex));
        }
        if (fingerprint != 0x64ef581f)
            return;
        // Keep absolute sector starts (the separate grove archive uses them).
        // Only the nested drawing prefixes and the collision index shrink.
        auto run = std::begin(people);
        for (auto &s : cells) {
            if (run == std::end(people))
                break;
            if (s.first + s.levels.back() <= run->first)
                continue;
            unsigned src = s.first, dst = src;
            for (auto &level : s.levels) {
                unsigned end = s.first + level;
                for (; src < end; src += 3) {
                    if (run != std::end(people) && src >= run->first) {
                        if (src + 3 == run->first + run->count)
                            ++run;
                    } else {
                        if (src != dst)
                            std::copy_n(&vertices[src], 3, &vertices[dst]);
                        dst += 3;
                    }
                }
                level = dst - s.first;
            }
        }
    }

  public:
    std::vector<Sector> cells;
    std::vector<unsigned char> atlas, sky;

  protected:
    bool parisFormat = false, ienaFitted = false;
    unsigned residentCount = 0;
    // The west wing of the Institut and two sections of the Pont Neuf
    // parapets live in IKP2. Read the corrected, size-preserving sectors
    // before contact indexing, then the matching low-poly sectors after it.
    void applyCrossings(gzFile stream, bool far) {
        for (unsigned i : {12u, 25u}) {
            uint32_t h[5]{};
            const auto &s = cells.at(i);
            const unsigned count = s.levels[far ? 0 : 3];
            const unsigned size = count * sizeof(QuayVertex);
            auto *data = reinterpret_cast<Bytef *>(&vertices[far ? s.proxy : s.first]);
            if (gzread(stream, h, sizeof h) != int(sizeof h) || h[0] != i || h[1] != unsigned(far) ||
                h[2] != count || h[3] != crc32(0, data, size) ||
                gzread(stream, data, size) != int(size) || h[4] != crc32(0, data, size))
                throw std::runtime_error("Paris • géométrie des traversées incompatible");
        }
    }
    void decode(const std::filesystem::path &file, unsigned lanes) {
        std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(file.c_str(), "rb"), gzclose);
        auto read = [&](void *data, size_t n) {
            if (!f || gzread(f.get(), data, n) != int(n))
                throw std::runtime_error("Carte urbaine absente ou tronquée");
        };
        char magic[4];
        uint32_t nc, nv;
        read(magic, 4);
        read(&nc, 4);
        read(&nv, 4);
        const bool paris = !memcmp(magic, "IKP2", 4);
        if ((!paris && memcmp(magic, "IKP1", 4)) || nc > 50000 || nv > 10000000 || !nv || nv % 3)
            throw std::runtime_error("Format urbain incorrect");
        parisFormat = paris;
        residentCount = nv;
        cells.resize(nc);
        size_t cursor = 0;
        for (auto &cell : cells) {
            read(cell.levels.data(), 16);
            cell.first = cursor;
            if ((paris && (!cell.levels[0] || cell.levels[1] != cell.levels[3])) ||
                !std::is_sorted(cell.levels.begin(), cell.levels.end()) || !cell.levels.back() ||
                std::any_of(cell.levels.begin(), cell.levels.end(), [](auto n) { return n % 3; }))
                throw std::runtime_error("Niveau de détail urbain invalide");
            cursor += cell.levels.back();
        }
        if (cursor != nv)
            throw std::runtime_error("Secteurs urbains invalides");
        // Allocate once. The draw-only tail may then be written while the
        // BVH consumes the corrected full-resolution prefixes in place.
        if (paris)
            for (auto &s : cells) {
                s.proxy = cursor;
                cursor += s.levels[0];
            }
        vertices.resize(cursor);
        if (!paris)
            atlas.resize(3072 * 3072 * 3);
        sky.resize(2048 * 512 * 3);
        read(vertices.data(), nv * sizeof(QuayVertex));
        std::unique_ptr<gzFile_s, decltype(&gzclose)> crossings(nullptr, gzclose);
        if (paris) {
            crossings.reset(gzopen((file.parent_path() / "raccords.ikd").c_str(), "rb"));
            char header[4];
            if (!crossings || gzread(crossings.get(), header, 4) != 4 || memcmp(header, "IKR1", 4))
                throw std::runtime_error("Paris • raccords des traversées absents");
            applyCrossings(crossings.get(), false);
        }
        bool alexandre = false, maine = false, julyRebuilt = false;
        if (!paris) {
            perth_bridge::apply(file.parent_path(), vertices);
            clearEastBank();
        } else {
            // Arc de triomphe. Keep the stone backing of the IKA1 reliefs.
            constexpr Run arc[]{{3100, 9564},   {9624, 16088},  {18792, 21456}, {24340, 27004},
                                {27184, 27196}, {27208, 27220}, {27232, 27244}, {27256, 27268},
                                {27916, 27928}, {28084, 28096}};
            replaceResident(8, 28096, 0xc07afbc4, arc);
            // Keep the square pedestal and the stepped base below the shaft.
            // Each of the 32 turned sectors ends with 15 obsolete faces.
            // The final sector is followed by the balcony and gilt details.
            std::array<Run, 33> july{};
            july[0] = {12552, 12680};
            for (unsigned k = 0; k < 32; ++k)
                july[k + 1] = {12741 + 28 * k, k == 31 ? 23846 : 12756 + 28 * k};
            julyRebuilt = replaceResident(3, 24571, 0x86230493, july);
            // Eight gilt figures only, with the original plinths left intact.
            constexpr Run chaillot[]{{9916, 10780}};
            replaceResident(5, 12628, 0x3bd5c28e, chaillot);
            // Old clock and its two simplified figures, below the canopy.
            constexpr Run clockFace[]{{7558, 7830}, {17008, 17072}, {17504, 17676}};
            replaceResident(9, 17788, 0xcd7ddf1a, clockFace);
            // The new Montparnasse roof replaces the central box and mast.
            // Retain the outer parapet around the maintenance walkway.
            constexpr Run rooftop[]{{3024, 3060}, {4150, 4162}};
            maine = replaceResident(32, 24080, 0x856aaca8, rooftop);
            if (maine)
                alignMaine({vertices.data() + cells[32].first, cells[32].levels.back()});
            if (cells.size() > 24) {
                const auto &s = cells[24];
                ienaFitted = iena_bridge::fit({vertices.data() + s.first, s.levels.back()}, false);
            }
            // The old ramp also tilted the four caps by 2.56 m. The
            // replacement includes both passages through the abutments.
            constexpr Run pegasus[]{{6144, 6384}, {14976, 16240}, {19408, 19840}};
            alexandre = replaceResident(21, 50156, 0x0c7141f2, pegasus);
            if (alexandre) {
                auto &s = cells[21];
                alexandre_bridge::grade({vertices.data() + s.first, s.levels.back()});
            }
        }
        // Contacts use first and levels[3]. The proxy pass changes only
        // levels[0] and the vertices beyond the full-resolution ranges.
        map_startup::Task contacts(lanes > 1, [this, lanes] { buildIndex(cells, max(1u, lanes - 1)); });
        if (paris) {
            read(vertices.data() + nv, (cursor - nv) * sizeof(QuayVertex));
            applyCrossings(crossings.get(), true);
            if (gzgetc(crossings.get()) != -1 || !gzeof(crossings.get()))
                throw std::runtime_error("Paris • raccords des traversées tronqués");
            // The new column is streamed once for both LODs. Filter the old
            // silhouette out of the verified draw-only proxy too, otherwise
            // both statues would appear in reflections and on approach.
            if (julyRebuilt && cells[3].levels[0] == 20178) {
                auto &s = cells[3];
                auto *base = vertices.data() + s.proxy;
                if (crc32(0, reinterpret_cast<const Bytef *>(base), 20178 * sizeof(QuayVertex)) ==
                    0x7c2f342f) {
                    unsigned dst = 0;
                    for (unsigned i = 0; i < s.levels[0]; i += 3) {
                        auto j = i / 3;
                        if (j >= 5268 && j < 6329 &&
                            (j >= 5688 || (j - 5268) % 28 < 15))
                            continue;
                        if (dst != i)
                            std::copy_n(base + i, 3, base + dst);
                        dst += 3;
                    }
                    s.levels[0] = dst;
                }
            }
            if (maine && cells[32].levels[0] == 21024) {
                auto *proxy = vertices.data() + cells[32].proxy;
                if (crc32(0, reinterpret_cast<const Bytef *>(proxy), 21024 * sizeof(QuayVertex)) ==
                    0xb9fd707c)
                    alignMaine({proxy, 21024});
            }
            if (ienaFitted) {
                const auto &s = cells[24];
                iena_bridge::fit({vertices.data() + s.proxy, s.levels[0]}, true);
            }
            if (alexandre && cells[21].levels[0] == 16422) {
                auto *proxy = vertices.data() + cells[21].proxy;
                if (crc32(0, reinterpret_cast<const Bytef *>(proxy), 16422 * sizeof(QuayVertex)) ==
                    0x93171e0f)
                    alexandre_bridge::grade({proxy, 16422});
            }
        } else
            read(atlas.data(), atlas.size());
        read(sky.data(), sky.size());
        if (gzgetc(f.get()) != -1 || !gzeof(f.get()))
            throw std::runtime_error("Archive urbaine invalide");
        for (auto &s : cells) {
            s.surface = vertices[s.first].id == 5;
            for (unsigned i = s.first; i < s.first + s.levels.back(); ++i)
                s.add(vertices[i].p);
        }
        contacts.wait();
    }
};

class Perth : public ResidentCity {
    // The resident base is fully constructed before its reader starts.
    // If Metro throws, the reader joins before the base is destroyed.
    map_startup::Task resident;
    Perth(const std::filesystem::path &path, unsigned lanes)
        : resident(lanes > 1, [this, path, lanes] { decode(path, max(1u, lanes - 1)); }),
          metro(path.parent_path() / "metro.iks") {
        resident.wait();
        if (parisFormat != metro.paris)
            throw std::runtime_error("Format urbain incorrect");
        if (ienaFitted)
            metro.addIenaAprons(iena_bridge::aprons());
        std::cout << (parisFormat ? "Paris" : "Perth") << " • " << residentCount / 3
                  << " triangles résidents, " << cells.size() << " cellules\n";
    }

  public:
    Metro metro;
    explicit Perth(const char *file = "assets/perth/quay.ikp", unsigned lanes = map_startup::lanes())
        : Perth(resource(file), map_startup::lanes(lanes)) {}
    Surface below(V p, double distance) const {
        Surface out;
        double bottom = max(.001, p.y - distance);
        if (p.y >= bottom) {
            lower(p, bottom, out);
            metro.lower(p, bottom, out);
        }
        return out;
    }
    bool clearToLand(const Surface &s, Q attitude, double arm) const {
        if (!s.supports())
            return false;
        V center = s.point + (foot / s.normal.y) * up;
        for (double x : {-arm, arm})
            for (double z : {-arm, arm}) {
                V skid = center + attitude * V(x, -foot, z);
                auto hit = below(skid + .025 * up, .050);
                if (!hit.supports() || abs(hit.point.y - skid.y) > .008)
                    return false;
            }
        return !intersects(center, center,
                           V(max(hull, arm * sqrt(2.) + .063), foot, max(hull, arm * sqrt(2.) + .063)), &s);
    }
    bool intersects(V from, V to, V radius = V(hull, foot, hull), const Surface *floor = nullptr,
                    Surface *impact = nullptr) const {
        // At most half a vertical radius between samples even during a dive.
        int steps = max(1, int(ceil(2 * glm::length((to - from) / radius))));
        for (int i = 1; i <= steps; i++) {
            V p = glm::mix(from, to, double(i) / steps);
            Bounds box{F(p - radius), F(p + radius)};
            if (hit(box, p, 1. / radius, floor, impact) || metro.hit(box, p, 1. / radius, floor, impact)) {
                if (impact) {
                    if (glm::length(impact->normal) < .5)
                        impact->normal = from == to ? up : glm::normalize(from - to);
                    else if (glm::dot(impact->normal, to - from) > 0)
                        impact->normal = -impact->normal;
                }
                return true;
            }
        }
        return false;
    }
};
inline const Perth &perthMap(bool paris = false) {
    if (paris) {
        static const Perth seine("assets/paris/seine.ikp");
        return seine;
    }
    static const Perth m;
    return m;
}
} // namespace ik
