#pragma once
#include "gpu/device.hpp"
#include "airlight.hpp"
#include "paris_horizon.hpp"
#include "gpu/indexed.hpp"
#include "quais_terrain.hpp"
#include "tuileries_space.hpp"
#include "gpu/draw_order.hpp"
#include "gpu/relief_lod.hpp"
#include "gpu/surfaces.hpp"
#include "gpu/prefetch.hpp"
#include "gpu/reflection.hpp"
#include "map_startup.hpp"
#include <utility>
#include "perth_materials.hpp"
#include "storefront_render.hpp"
#include "notre_dame.hpp"
#include <exception>
#include <functional>
#include <map>
#include <optional>
#include <semaphore>
#include <thread>
#include <tuple>

namespace ik::gpu::city {
// Match the High city ranges of the GL reference. The same geometry buffer
// serves the main view, mirror and light. SDL GPU uses 0 <= Z <= W in
// both projection directions (reversed for FPV, conventional for shadows).
inline float reach(unsigned layer, float altitude) {
    switch (layer) {
    case 0:
        return min(5500.f, 3150.f + altitude * 2);
    case 1:
        return 1980.f + min(1000.f, altitude);
    case 2:
        return 535.f;
    default:
        return 675.f;
    }
}

struct Range {
    unsigned first = 0, count = 0;
};

struct ResidentMesh {
    std::vector<QuayVertex> vertices;
    std::vector<uint32_t> indices;
};

// Low roofs become visible progressively as the camera clears the CBD.
// Keep the low-altitude budget and the original distant skyline. Switching
// the whole low-rise ring at 51.75 m revealed hundreds of cells at once.
inline float perthResidentReach(float summit, float altitude, bool mirror) {
    float limit = mirror ? 1650.f : 2300.f;
    if (summit >= 52.f)
        return limit;
    float t = min(1.f, abs(altitude) / 115.f);
    float far = min(limit, (mirror ? 575.f * .63f + 380.f : 920.f * 1.4f + 170.f) + 960.f * t);
    if (summit >= 15.f)
        return far;
    return glm::mix(mirror ? 430.f : 680.f, far, glm::smoothstep(.26f, .64f, t));
}

// Large, nearby resident monuments can cover the same samples many
// times (for example the roof, nave, towers and flying buttresses).
// The IKP2 stream is opaque. Within 72 m neither LOD history nor camera
// motion can switch to a proxy, even in the reflected view (193 m).
inline bool nearLandmark(const Sector &cell, F eye) {
    if (cell.surface || cell.lo.y <= .1f || cell.hi.y - cell.lo.y < 55.f ||
        cell.levels[3] < 3 * 20000)
        return false;
    const F offset = eye - glm::clamp(eye, cell.lo, cell.hi);
    return glm::dot(offset, offset) <= sq(72.f);
}

// A bridge and its submerged foundations share one sector. Only the
// uninterrupted run of solid masonry at the front of each LOD can use
// early depth. Leave the first mixed triangle and all later triangles
// in their original order with the per-fragment waterline test.
struct Arch {
    unsigned full = 0, proxy = 0;
    static Arch collect(const std::vector<QuayVertex> &vertices, const Sector &cell) {
        if (cell.surface || cell.lo.y > .1f || cell.hi.y < 3.f)
            return {};
        auto prefix = [&](unsigned first, unsigned count) {
            unsigned i = 0;
            for (; i < count; ++i) {
                const auto &v = vertices[first + i];
                if (!(v.p.y > .1f) || (v.id & 63) != 8)
                    break;
            }
            // Avoid adding two pipeline changes for a few isolated faces.
            return i < 3 * 256 ? 0u : i - i % 3;
        };
        return {prefix(cell.first, cell.levels[1]), prefix(cell.proxy, cell.levels[0])};
    }
    bool nearby(const Sector &cell, F eye) const {
        // Even with LOD hysteresis the closest proxy transition in
        // either view is beyond 193 m. No mutable history in depth pass.
        const F d = eye - glm::clamp(eye, cell.lo, cell.hi);
        return full && glm::dot(d, d) <= sq(120.f);
    }
};

struct View {
    F eye;
    bool mirror, depth;
    std::array<glm::vec4, 6> planes;

    View(const M &vp, F pos, bool reflected, bool shadow) : eye(pos), mirror(reflected), depth(shadow) {
        M rows = glm::transpose(vp);
        for (int i = 0; i < 6; ++i)
            planes[i] = rows[3] + (i % 2 ? -1.f : 1.f) * rows[i / 2];
        planes[4] = rows[2];
    }
    bool visible(const Bounds &b) const {
        for (const auto &plane : planes) {
            F n(plane);
            // Same support corner, without branching on the sign of each
            // plane for every page, block and resident sector. Keep the
            // original summation order for boxes touching the frustum.
            F d = glm::max(n * b.lo, n * b.hi);
            if (d.x + d.y + d.z + plane.w < 0.f)
                return false;
        }
        return true;
    }
    Range resident(const Sector &cell, bool paris, bool prepass = false, int8_t *history = nullptr) const {
        F d = eye - glm::clamp(eye, cell.lo, cell.hi);
        float dd = glm::dot(d, d);
        // The Perth CBD is resident, outside the streamed building pages.
        // Seed early depth with nearby, tall opaque cells using exactly the
        // main view's LOD. Avoid doubling the work on trees and small props.
        if (prepass && (cell.surface || cell.hi.y - cell.lo.y < 6.f || dd > sq(180.f)))
            return {};
        if (depth && dd > sq(1470.f))
            return {};
        // Keep the same choice across the depth prepass and the colour pass.
        // An 8% dead band stops a hovering camera from toggling a whole sector.
        auto closer = [&](float distance, int detail) {
            if (history && *history >= 0)
                distance *= *history >= detail ? 1.04f : .96f;
            return dd < sq(distance);
        };
        // Keep a small exit margin at the last LOD as well. Forget the last
        // choice once the sector leaves, otherwise the margin never resets.
        auto beyond = [&](float distance) {
            if (history && *history >= 0)
                distance += min(16.f, .015f * distance);
            if (dd <= sq(distance))
                return false;
            if (history && !prepass)
                *history = -1;
            return true;
        };
        int level = 0;
        if (paris) {
            if (beyond(parisSectorReach(cell.hi.y, mirror)))
                return {};
            level = closer(mirror ? 201.6f : 896.f, 1);
        } else {
            float scale = mirror ? .63f : 1.4f;
            if (beyond(cell.surface ? reach(0, abs(eye.y)) : perthResidentReach(cell.hi.y, eye.y, mirror)) ||
                (!cell.levels[0] && beyond((mirror ? 290.f : 520.f) * scale)))
                return {};
            level = closer(42 * scale, 3) ? 3 : closer(142 * scale, 2) ? 2 : closer(575 * scale, 1) ? 1 : 0;
        }
        if (history)
            *history = int8_t(level);
        if (!cell.levels[level] || !visible(cell))
            return {};
        // Paris has separate lightweight landmark meshes. Perth uses
        // nested prefixes. Substituting one convention for the other leaves
        // partial buildings in the distance.
        return {paris && !level ? cell.proxy : cell.first, cell.levels[level]};
    }
};

// A single monument sector can span several hundred metres. Subdivide
// the original triangle stream without sorting it. Both LODs, the bridge
// prefix and its wet remainder keep their exact offsets. A partial slice
// gets the full box, so an edge can only retain extra geometry.
struct ResidentSlices {
    static constexpr unsigned stride = 3 * 512;
    std::vector<Bounds> boxes;
    void build(const std::vector<QuayVertex> &vertices) {
        boxes.assign((vertices.size() + stride - 1) / stride, {});
        for (size_t i = 0; i < vertices.size(); ++i) {
            auto &box = boxes[i / stride];
            const auto &v = vertices[i];
            box.add(v.p);
            // city.vert can lower the foundations of panorama materials.
            if (v.id == panorama::material || v.id == panorama::blockMaterial)
                box.add(v.p - F(0.f, v.params, 0.f));
        }
        for (auto &box : boxes) {
            box.lo -= F(.25f);
            box.hi += F(.25f);
        }
    }
    void visit(Range span, const View &view, const DistantWater &water, auto emit) const {
        if (boxes.empty() || span.count < 4 * stride || span.first % 3) {
            emit(span);
            return;
        }
        const unsigned end = span.first + span.count;
        for (unsigned first = span.first; first < end;) {
            const unsigned index = first / stride;
            const unsigned next = std::min(end, (index + 1) * stride);
            const auto &b = boxes[index];
            if (view.visible(b) && (!view.mirror || water.reachesMask(b)))
                emit(Range{first, next - first});
            first = next;
        }
    }
};

// Recover only complete, opaque rectangular portions of vertical walls
// from the cleaned full resolution vertex stream. No cadastral volumes.
struct LandmarkWall {
    F a, b;
    size_t cell;

    static std::vector<LandmarkWall> collect(const std::vector<QuayVertex> &vertices,
                                             const std::vector<Sector> &cells) {
        std::vector<LandmarkWall> out;
        for (size_t i = 0; i < cells.size(); ++i) {
            const auto &s = cells[i];
            if (!nearLandmark(s, s.lo))
                continue;
            for (unsigned j = s.first; j + 6 <= s.first + s.levels.back(); j += 3) {
                const auto *v = vertices.data() + j;
                F a = v[0].p, b = v[1].p, c = v[2].p;
                if (glm::length(glm::cross(b - a, c - a)) < 350.f)
                    continue;
                if (!std::all_of(v, v + 6, [](const auto &u) {
                        const int id = u.id & 63;
                        return id != 24 && id != 30 && id != panorama::material &&
                               id != panorama::blockMaterial;
                    }))
                    continue;
                // Two shared endpoints must form a diagonal. The remaining
                // two corners must be directly above and below its ends.
                auto matches = [&](F p) { return p == v[3].p || p == v[4].p || p == v[5].p; };
                if (!matches(a))
                    std::swap(a, c);
                else if (!matches(b))
                    std::swap(b, c);
                if (!matches(a) || !matches(b) || matches(c))
                    continue;
                F d = v[3].p;
                if (d == a || d == b)
                    d = v[4].p;
                if (d == a || d == b)
                    d = v[5].p;
                if (a.y > b.y)
                    std::swap(a, b);
                if (c.y < d.y)
                    std::swap(c, d);
                if (a.x != c.x || a.z != c.z || b.x != d.x || b.z != d.z)
                    continue;
                a.y = max(a.y, d.y);
                b.y = min(b.y, c.y);
                if (b.y - a.y < 8.f || glm::length(F2(b.x - a.x, b.z - a.z)) < 8.f)
                    continue;
                out.push_back({a, b, i});
                j += 3;
            }
        }
        return out;
    }
};

// Reject a box only when a single solid wall hides all eight corners.
// Independent of lens, bank and jitter. An inset at the wall and a
// second margin at the box keep tangencies and the edges of openings.
struct WallCones {
    struct Plane {
        F n;
        float d;
    };
    using Cone = std::array<Plane, 5>;
    std::array<Cone, 16> cones;
    unsigned count = 0;
    F eye;

    WallCones(const View &view, const std::vector<Sector> &cells, const std::vector<LandmarkWall> &walls)
        : eye(view.eye) {
        if (view.mirror || view.depth)
            return;
        for (const auto &w : walls) {
            if (count == cones.size())
                break;
            const auto &s = cells[w.cell];
            if (!nearLandmark(s, eye) || !view.visible(s))
                continue;
            F a = w.a - eye, b = w.b - eye;
            float low = a.y + .10f, high = b.y - .10f;
            a.y = b.y = 0.f;
            const F inset = glm::normalize(b - a) * .10f;
            a += inset;
            b -= inset;
            const F up(0, 1, 0);
            F n = glm::normalize(glm::cross(b - a, up));
            if (glm::dot(n, a) < 0) {
                std::swap(a, b);
                n = -n;
            }
            const float d = glm::dot(n, a);
            if (d < 3.f || d > 85.f)
                continue;
            auto edge = [](F axis) { return Plane{glm::normalize(axis), .45f}; };
            cones[count++] = {Plane{n, d + .45f}, edge(glm::cross(up, a)), edge(glm::cross(b, up)),
                              edge(up * d - n * low), edge(n * high - up * d)};
        }
    }

    bool hidden(const Bounds &b) const {
        const F lo = b.lo - eye, hi = b.hi - eye;
        for (unsigned i = 0; i < count; ++i) {
            bool inside = true;
            for (const auto &p : cones[i]) {
                const F v = glm::min(lo * p.n, hi * p.n);
                if (v.x + v.z + v.y < p.d) {
                    inside = false;
                    break;
                }
            }
            if (inside)
                return true;
        }
        return false;
    }
};

// Keep QuayVertex packed. Only the GPU copy gets the monument bit. The
// normal's fourth signed byte contains the material id, which must fit in 7 bits.
inline void markMonuments(std::vector<QuayVertex> &vertices) {
    for (auto &v : vertices)
        if (v.id < 64 && v.params && v.params <= 198)
            v.id |= 64;
}

// Trim and handles from the 58 m detail layer. Keep the archive colour
// and all geometry for contacts and light baking. Only the GPU copy uses
// the shop brass finish instead of the default masonry shader.
inline void dressBrass(std::vector<QuayVertex> &data) {
    for (size_t i = 0; i < data.size(); i += 3) {
        auto *v = data.data() + i;
        if (v->id || v->params || v->rgb[0] != 183 || v->rgb[1] != 135 || v->rgb[2] != 67 ||
            v->p.y > 12.5f || rivoli_gallery::across(v->p) < 8.35f || rivoli_gallery::across(v->p) > 10.8f)
            continue;
        for (int j = 0; j < 3; j++)
            v[j].id = storefront::Brass;
    }
}

// The Tuileries shell restarts UVs every 2 m. Restore the station on
// the drawing copy so a 4 m luminaire pitch stays aligned through bends.
// Each IKH strip has one floor and one soffit quad, from west to east.
inline void dressTuileries(unsigned block, std::span<QuayVertex> data) {
    if (block == 54094) {
        // Original west murals share the plain masonry material with the
        // ramp and the tunnel roof. The mural panels are double-sided.
        for (size_t j = 0; j < data.size(); j += 3) {
            const auto &v = data[j];
            if (v.id || v.params || std::abs(v.n[1]) > 12)
                continue;
            const F p = (v.p + data[j + 1].p + data[j + 2].p) / 3.f - F(2844.139f, 0, -485.577f);
            float u = p.x * .890446f + p.z * .455105f, side = p.z * .890446f - p.x * .455105f;
            if (u < 34.18f || u > 86.18f || std::abs(side) < 3.72f || std::abs(side) > 4.12f ||
                p.y > 7.12f)
                continue;
            for (auto &point : data.subspan(j, 3)) {
                point.id = 41;
                point.params = 232;
            }
        }
        return;
    }
    if (block < 54519 || block > 54531 || data.size() != (block == 54531 ? 20u : 32u) * 24)
        return;
    unsigned top = 0, road = 0;
    for (auto &v : data) {
        const bool soffit = !v.id && v.n[1] < -120;
        if (!soffit && !(v.id == 41 && v.params == 2))
            continue;
        const unsigned strip = (soffit ? top++ : road++) / 6;
        const float u = 64.f * float(block - 54519) + 2.f * float(strip) + glm::unpackHalf1x16(v.uv[1]);
        // Same longitudinal profile as the painted walls and luminaires.
        // Only the drawing copy is tinted. No new fragment work or light map.
        const int side = glm::unpackHalf1x16(v.uv[0]) > (soffit ? 4.f : 0.f) ? 1 : -1;
        const float bias = tuileries::stripBias(u, side);
        if (bias != 0.f) {
            float gain = 1.f + (soffit ? .16f : .28f) * bias;
            for (auto &channel : v.rgb)
                channel = uint8_t(std::min(255.f, channel * gain + .5f));
        }
        v.uv[1] = glm::packHalf1x16(u);
        v.id = 41;
        v.params = soffit ? 231 : 230;
    }
}

struct Part {
    unsigned block;
    Range vertices{};
    bool inRange[2]{};
    bool castsShadow = true, glazed = false, trim = false;
    Range mirrorOccluder{};
    bool haussmann = false;
    int8_t reliefHistory[2]{-1, -1};
    Range distant{};
};

struct Page : Bounds {
    unsigned layer = 0, capacity = 0, detail = 0;
    unsigned reordered = 0;
    std::vector<Part> parts;
    const ReliefLod *reliefs = nullptr; // Optional immutable cache owned by City.
    SDL_GPUBuffer *buffer = nullptr, *indices = nullptr;
    bool loaded = false, cutouts = false, counted = false, trim = false;
    surfaces::Audit audit;

    float radius(F eye) const { return detail ? float(detail) : reach(layer, abs(eye.y)); }
    float gap(F eye) const { return glm::distance(eye, glm::clamp(eye, lo, hi)) - radius(eye); }

    void decode(const Metro &metro, std::vector<QuayVertex> &data, const DrawOrder *order = nullptr) {
        data.clear();
        reordered = 0;
        data.reserve(capacity);
        surfaces::Filter filter;
        for (auto &part : parts) {
            part.distant = {};
            part.reliefHistory[0] = part.reliefHistory[1] = -1;
            auto section = metro.load(part.block);
            if (metro.paris && layer == 1 && part.block >= 54094)
                dressTuileries(part.block, section);
            if (layer != 3)
                section.resize(filter.triangles(section.data(), unsigned(section.size())));
            if (metro.paris && !layer)
                quais_terrain::dress(metro.blocks[part.block], section);
            else if (metro.paris && layer == 2 && !detail)
                quais_terrain::dressLamps(part.block, section);
            if (metro.paris && rivoli_gallery::candidate(metro.blocks[part.block])) {
                if (layer == 1 && !detail)
                    rivoli_gallery::dressPlinths(section);
                else if (layer == 2 && detail == 58)
                    dressBrass(section);
                else if (layer == 2 && detail == 132)
                    metro.rivoliGalleries().dressShops(section);
            }
            part.vertices = {unsigned(data.size()), unsigned(section.size())};
            part.inRange[0] = part.inRange[1] = false;
            // Transparent metalwork and fountain spray have dedicated IKS3
            // blocks. Their backing quads would otherwise cast solid shadows.
            if (metro.paris && !section.empty())
                part.castsShadow = section.front().id != 24 && section.front().id != 30;
            // The new opaque trim sits in front of a costly procedural wall.
            // Use the identical mesh in the depth and colour passes. Exclude
            // all other details, especially masks and displaced skyline tiles.
            // The final IKA1 archive follows the overlays. Unlike Iéna's
            // in-memory apron it has a nonzero file part. No coordinate guess.
            const auto &bounds = metro.blocks[part.block];
            part.trim = metro.paris && layer == 2 && (detail == 58 || detail == 132) &&
                        !bounds.overlayArea && part.castsShadow && !section.empty() &&
                        metro.blocks.size() >= 2 && bounds.part != 0 &&
                        bounds.part == metro.blocks[metro.blocks.size() - 2].part &&
                        std::all_of(section.begin(), section.end(), [](const QuayVertex &v) {
                            return !v.params && (v.id == 0 || v.id == 8 || v.id == 32);
                        });
            // Restrict specialization to the full extent of 17-19 boulevard
            // Haussmann. Rivoli's small photo trims keep the generic pipeline.
            part.haussmann = part.trim && bounds.lo.x > 3265.f && bounds.hi.x < 3329.f &&
                             bounds.lo.z > -1735.f && bounds.hi.z < -1718.f;
            trim |= part.trim;
            // The depth pass reuses the exact colour indices. On mixed river
            // tiles keep just one contiguous dry span, without reordering
            // coplanar faces or drawing a triangle that needs water clipping.
            part.mirrorOccluder = {};
            if (metro.paris && layer <= 1 && !detail && part.castsShadow) {
                auto safe = [](const QuayVertex &v) {
                    const unsigned id = v.id & 63;
                    return v.p.y > .1f && id != 24 && id != 30 &&
                           id != panorama::material && id != panorama::blockMaterial;
                };
                if (bounds.lo.y > .1f) {
                    if (std::all_of(section.begin(), section.end(), safe))
                        part.mirrorOccluder = part.vertices;
                } else if (!layer) {
                    Range best{};
                    unsigned run = 0;
                    for (unsigned j = 0; j + 2 < section.size(); j += 3) {
                        run = safe(section[j]) && safe(section[j + 1]) && safe(section[j + 2]) ? run + 3 : 0;
                        if (run > best.count)
                            best = {part.vertices.first + j + 3 - run, run};
                    }
                    if (best.count >= 3 * 256)
                        part.mirrorOccluder = best;
                }
            }
            // Only independent clear panes can move to the translucent pass.
            // Mixed pages keep their opaque frames, sample masks and shadows.
            part.glazed = !part.castsShadow && Metro::arcade(metro.blocks[part.block]) &&
                          std::all_of(section.begin(), section.end(), [](const QuayVertex &v) {
                              return v.id == 24 && v.params == 242;
                          });
            cutouts |= !part.castsShadow;
            if (order && metro.paris && layer == 2 && part.castsShadow &&
                order->append(part.block, section, data))
                ++reordered;
            else
                data.insert(data.end(), section.begin(), section.end());
        }
        audit = filter.total;
        if (layer == 3)
            for (auto &v : data)
                if (v.id == 0)
                    v.params = 255;
    }

    // A fan reuses every edge vertex of the original triangulation. Neither
    // neighbouring tiles nor the river can open a crack. Never approximate
    // wet, incomplete, steep or non-terrain blocks.
    static Range groundFan(const District &b, Range full, const std::vector<QuayVertex> &data,
                           std::vector<uint16_t> &indices) {
        if (b.layer || b.clippedGround || b.lo.y <= .01f || b.hi.y - b.lo.y > 16.f || b.hi.x - b.lo.x != 128.f ||
            b.hi.z - b.lo.z != 128.f || !full.count)
            return {};
        const F2 centre(b.lo.x + 64.f, b.lo.z + 64.f);
        float nearest = 16.f * 16.f;
        uint16_t hub = 0;
        std::vector<std::pair<float, uint16_t>> edge;
        unsigned corners = 0;
        for (unsigned i = full.first; i < full.first + full.count; ++i) {
            auto k = indices[i];
            const auto &v = data[k];
            if (v.id != 5)
                return {};
            const float x = v.p.x - b.lo.x, z = v.p.z - b.lo.z;
            if (x == 0 || z == 128 || x == 128 || z == 0) {
                if ((x == 0 || x == 128) && (z == 0 || z == 128))
                    corners |= 1u << (unsigned(x == 128) + 2 * unsigned(z == 128));
                float t = x == 0 ? z : z == 128 ? 128 + x : x == 128 ? 384 - z : 512 - x;
                edge.emplace_back(t, k);
            } else {
                F2 d = F2(v.p.x, v.p.z) - centre;
                if (glm::dot(d, d) < nearest) {
                    nearest = glm::dot(d, d);
                    hub = k;
                }
            }
        }
        if (corners != 15 || nearest == 16.f * 16.f)
            return {};
        std::sort(edge.begin(), edge.end());
        edge.erase(std::unique(edge.begin(), edge.end()), edge.end());
        if (edge.size() * 3 >= full.count)
            return {};
        for (size_t i = 1; i < edge.size(); ++i)
            if (edge[i].first == edge[i - 1].first)
                return {};
        Range fan{unsigned(indices.size()), unsigned(edge.size() * 3)};
        auto prev = edge.back().second;
        for (auto [t, cur] : edge) {
            indices.insert(indices.end(), {hub, prev, cur});
            prev = cur;
        }
        return fan;
    }

    void pack(const Metro &metro, std::vector<QuayVertex> &data, IndexCache &cache) {
        // Only the landmark pages pay the signature check. Source
        // indices must correspond to this exact triangle order (IKO1).
        std::vector<uint32_t> signatures;
        if (reliefs && metro.paris && detail == 232 && reliefs->count())
            for (const auto &part : parts)
                signatures.push_back(
                    ReliefLod::signature(std::span(data).subspan(part.vertices.first, part.vertices.count)));
        cache.pack(data);
        if (!signatures.empty() && !cache.indices.empty()) {
            cache.indices.reserve(2 * cache.indices.size());
            for (size_t i = 0; i < parts.size(); ++i) {
                auto &part = parts[i];
                auto first = unsigned(cache.indices.size());
                unsigned count = reliefs->append(part.block, signatures[i], part.vertices.first,
                                                 part.vertices.count, cache.indices);
                part.distant = count ? Range{first, count} : Range{};
            }
        }
        if (metro.paris && layer == 0 && !cache.indices.empty())
            for (auto &part : parts)
                part.distant = groundFan(metro.blocks[part.block], part.vertices, data, cache.indices);
    }
};

// Only the warm queue looks ahead. Active pages and their drawing order
// always come from the current camera, including on an unplanned teleport.
struct Forecast {
    F travel{0};
    std::optional<F> cut;
    F early{0};
    bool seek = false;

    bool changed(const Forecast &old) const {
        return seek != old.seek || glm::distance(travel, old.travel) > 24.f || glm::distance(early, old.early) > 16.f ||
               cut.has_value() != old.cut.has_value() ||
               (cut && glm::distance(*cut, *old.cut) > 16.f);
    }
    static constexpr float activeGap = 112.f, recenter = 32.f, guard = activeGap + recenter;
    bool retain(const Page &page, float gap, bool paris) const {
        // Two road tiles cover the outer Perth districts. Also allow for
        // a 70 m climb and give resident pages a 128 m eviction margin.
        float radius = paris ? 512.f : 2.f * StreetMap::metres;
        radius += page.layer == 0 ? 140.f : page.layer == 1 ? 70.f : 0.f;
        return gap <= radius + (page.loaded ? 128.f : 0.f) || (cut && page.gap(*cut) <= activeGap);
    }
    float priority(const Page &page, F eye, float gap) const {
        // Keep the next 32 m safety margin first, even on a hard reversal.
        const float middle = page.gap(eye + early);
        if (middle <= activeGap && gap > activeGap) {
            const float distance = glm::length(early) * (gap - activeGap) / (gap - middle);
            if (distance <= recenter + 4.f)
                return distance;
        }
        if (gap <= guard)
            return gap;
        float score = min(gap, min(middle, page.gap(eye + travel)));
        if (cut)
            score = min(score, page.gap(*cut));
        return guard + max(0.f, score);
    }
    // Keep the existing eviction margin for resident pages. For a cold
    // page require an actual approach to its display range. Allow two
    // recentres from any direction and the possible extra range on climb.
    bool warm(const Page &page, float priority) const {
        const float rise = page.layer == 0 ? 128.f : page.layer == 1 ? 64.f : 0.f;
        return seek || priority <= guard + activeGap + 2.f * recenter + rise;
    }
};

// A future sun map must have exactly the geometry a recenter would select.
// A decoder can still be writing a non-resident page. Only inspect the
// immutable bounds and the render thread's residency flag during selection.
inline bool shadowPages(std::vector<Page> &pages, F eye, std::vector<Page *> &selection) {
    selection.clear();
    for (auto &page : pages) {
        if (page.gap(eye) > Forecast::activeGap)
            continue;
        if (!page.loaded) {
            selection.clear();
            return false;
        }
        selection.push_back(&page);
    }
    return true;
}

// A forecast produces at most one upload per frame. Keep the vertices and
// optional 16-bit indices together so one mapping serves both GPU buffers.
struct ForecastUpload {
    static constexpr size_t capacity = 3u << 20;
    size_t vertices, indices;

    bool fits() const {
        return vertices > 0 && vertices <= capacity && indices <= capacity - vertices;
    }
    void write(void *target, const void *points, const void *order) const {
        // Snapshot both sizes before writing to the byte buffer. An unindexed
        // page legitimately passes a null order pointer.
        const auto vertexBytes = vertices, indexBytes = indices;
        std::memcpy(target, points, vertexBytes);
        if (indexBytes)
            std::memcpy(static_cast<uint8_t *>(target) + vertexBytes, order, indexBytes);
    }
};

// Each decoder owns its scratch allocation for the whole flight. Its worker
// touches only pages outside the active list, never the graphics device.
class Decoder {
  public:
    std::vector<QuayVertex> data;
    IndexCache cache;

  private:
    Page *pending = nullptr;
    std::exception_ptr error;
    std::binary_semaphore start{0}, finished{0};
    std::jthread worker;

  public:
    explicit Decoder(const Metro &metro, const DrawOrder *order = nullptr,
                     std::counting_semaphore<6> *arrivals = nullptr)
        : worker([this, &metro, order, arrivals] {
              for (;;) {
                  start.acquire();
                  if (!pending)
                      return;
                  try {
                      pending->decode(metro, data, order);
                      pending->pack(metro, data, cache);
                  } catch (...) {
                      error = std::current_exception();
                  }
                  finished.release();
                  if (arrivals)
                      arrivals->release();
              }
          }) {}
    ~Decoder() {
        if (pending)
            finished.acquire();
        pending = nullptr;
        start.release();
        worker.join();
    }
    void submit(Page &page) {
        if (pending)
            throw std::logic_error("Décodage de quartier déjà en cours");
        pending = &page;
        start.release();
    }
    bool busy() const { return pending != nullptr; }
    Page *current() const { return pending; }
    Page *collect(bool wait) {
        if (!pending)
            return nullptr;
        if (wait)
            finished.acquire();
        else if (!finished.try_acquire())
            return nullptr;
        auto *page = pending;
        pending = nullptr;
        if (error)
            std::rethrow_exception(error);
        return page;
    }
};

// Only the first neighbourhood has hundreds of missing pages at once. Keep
// one scratch buffer per worker and hand completed pages to the copy thread.
// The active list is still built in archive order by refresh(), never in the
// order the workers finish. Normal flight retains the two original decoders.
template <class Upload>
unsigned initialPages(const Metro &metro, const DrawOrder *order, std::vector<Page> &pages, F eye,
                      unsigned lanes, Upload upload) {
    if (!metro.paris || lanes < 3)
        return 0;
    std::vector<Page *> missing;
    for (auto &page : pages)
        if (!page.loaded && page.gap(eye) <= Forecast::activeGap)
            missing.push_back(&page);
    if (missing.size() < 3)
        return 0;
    std::sort(missing.begin(), missing.end(),
              [](const Page *a, const Page *b) { return a->capacity > b->capacity; });
    // The semaphore must outlive all workers on both success and failure.
    std::counting_semaphore<6> arrivals{0};
    std::array<std::unique_ptr<Decoder>, 6> workers;
    size_t next = 0;
    for (size_t i = 0; i < std::min({workers.size(), size_t(lanes), missing.size()}); ++i) {
        try {
            workers[i] = std::make_unique<Decoder>(metro, order, &arrivals);
        } catch (const std::system_error &) {
            break;
        }
    }
    if (!workers[2])
        return 0; // The regular synchronous path is already faster here.
    for (auto &worker : workers)
        if (worker)
            worker->submit(*missing[next++]);
    for (size_t done = 0; done < missing.size(); ++done) {
        arrivals.acquire();
        // A non-blocking semaphore acquire may spuriously fail. The arrival
        // tells us at least one result is available, so retry the short scan.
        Page *page = nullptr;
        while (!page)
            for (auto &worker : workers)
                if (worker && (page = worker->collect(false))) {
                    upload(*page, *worker);
                    if (next != missing.size())
                        worker->submit(*missing[next++]);
                    break;
                }
    }
    return unsigned(missing.size());
}

// Archive order is not spatial (particularly for trees). Group local
// neighbours once, without merging their visibility bounds or changing the
// order of equal-depth surfaces within a tile. Limit expanded pages, not
// compressed bytes, so a grove cannot monopolize a transfer.
inline std::vector<Page> layout(const Metro &metro, bool instanced = false) {
    std::map<std::tuple<unsigned, unsigned, int, int>, std::vector<unsigned>> tiles;
    for (unsigned i = 0; i < metro.blocks.size(); ++i) {
        const auto &b = metro.blocks[i];
        if (instanced && b.layer == 3)
            continue;
        F center = (b.lo + b.hi) * .5f;
        const float span = b.detail ? 64.f : 384.f;
        tiles[{b.layer, b.detail, int(floor(center.z / span)), int(floor(center.x / span))}].push_back(i);
    }
    unsigned treeSize = 0;
    for (const auto &tree : metro.treeModels())
        treeSize = max(treeSize, unsigned(tree.size()));
    constexpr unsigned maxVertices = (2u << 20) / sizeof(QuayVertex);
    std::vector<Page> pages;
    for (const auto &[key, group] : tiles) {
        Page *page = nullptr;
        for (auto i : group) {
            const auto &b = metro.blocks[i];
            unsigned vertices = b.count * (b.layer == 3 ? treeSize : 3u);
            if (!page || page->capacity + vertices > maxVertices) {
                page = &pages.emplace_back();
                page->layer = b.layer;
                page->detail = b.detail;
            }
            page->capacity += vertices;
            page->parts.push_back({i});
            page->add(b.lo);
            page->add(b.hi);
        }
    }
    return pages;
}

// Bind only visible buffers and collapse contiguous draws in the same page.
struct Batch {
    SDL_GPURenderPass *pass;
    SDL_GPUBuffer *bound = nullptr, *index = nullptr;
    Range pending{};
    void flush() {
        if (pending.count) {
            if (index)
                SDL_DrawGPUIndexedPrimitives(pass, pending.count, 1, pending.first, 0, 0);
            else
                SDL_DrawGPUPrimitives(pass, pending.count, 1, pending.first, 0);
        }
        pending = {};
    }
    void append(SDL_GPUBuffer *buffer, Range next, SDL_GPUBuffer *indices = nullptr,
                SDL_GPUIndexElementSize size = SDL_GPU_INDEXELEMENTSIZE_16BIT) {
        if (!next.count)
            return;
        if (bound != buffer || index != indices) {
            flush();
            bound = buffer;
            SDL_GPUBufferBinding binding{buffer, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);
            index = indices;
            if (index) {
                SDL_GPUBufferBinding elements{index, 0};
                SDL_BindGPUIndexBuffer(pass, &elements, size);
            }
        } else if (pending.first + pending.count != next.first)
            flush();
        if (!pending.count)
            pending.first = next.first;
        pending.count += next.count;
    }
};
} // namespace ik::gpu::city

namespace ik::gpu {
// The Paris proxies are separate meshes. Perth uses nested prefixes, so
// compact each added range independently without moving the next sector.
inline surfaces::Audit cleanCore(std::vector<QuayVertex> &vertices, std::vector<Sector> &cells, bool paris) {
    surfaces::Filter filter;
    for (auto &s : cells) {
        auto *start = vertices.data() + s.first;
        if (paris) {
            s.levels[0] = filter.triangles(vertices.data() + s.proxy, s.levels[0]);
            s.levels[1] = s.levels[2] = s.levels[3] = filter.triangles(start, s.levels[3]);
        } else {
            unsigned before = 0, after = 0;
            for (auto &end : s.levels) {
                unsigned n = filter.triangles(start + before, end - before);
                if (n && before != after)
                    std::memmove(start + after, start + before, n * sizeof(QuayVertex));
                before = end;
                end = after += n;
            }
        }
    }
    return filter.total;
}

class City {
    const Perth &map;
    std::vector<Sector> cells;
    std::vector<city::Arch> arches;
    std::vector<city::LandmarkWall> walls;
    unsigned treeBegin = 0, treeEnd = 0;
    std::vector<city::Page> pages;
    SDL_GPUDevice *device = nullptr;
    SDL_GPUBuffer *core = nullptr, *coreIndices = nullptr;
    city::ResidentSlices slices;
    void drawCore(city::Batch &batch, city::Range span, const city::View &view,
                  const DistantWater &water) const {
        slices.visit(span, view, water, [&](city::Range part) {
            batch.append(core, part, coreIndices, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        });
    }
    SDL_GPUBuffer *skyline = nullptr, *skylineIndices = nullptr;
    std::vector<panorama::Tile> skylineTiles;
    F anchor{1e8f};
    std::vector<city::Page *> active, upcomingShadow;
    std::vector<std::pair<float, city::Page *>> queue;
    struct Pane {
        SDL_GPUBuffer *buffer, *indices;
        city::Range range;
    };
    std::vector<Pane> panes;
    city::DrawOrder order; // Outlives both workers.
    city::ReliefLod reliefs;
    uint64_t savedReliefTriangles = 0, trimSubmitted = 0;
    std::array<city::Decoder, 2> decoders;
    std::optional<Transfer> forecastUpload;
    std::vector<std::array<int8_t, 2>> lod;
    unsigned primed = 0;
    storefront::Groups shops;
    city::Forecast forecast;
    Tracker path;

    void release(city::Page &page) {
        if (page.buffer)
            SDL_ReleaseGPUBuffer(device, page.buffer);
        if (page.indices)
            SDL_ReleaseGPUBuffer(device, page.indices);
        page.buffer = page.indices = nullptr;
        page.loaded = false;
    }
    void transfer(SDL_GPUCopyPass *copy, city::Page &page, const city::Decoder &decoder,
                  bool speculative = false) {
        const auto &data = decoder.data;
        if (!page.counted) {
            audit += page.audit;
            reordered += page.reordered;
            page.counted = true;
        }
        const auto &indices = decoder.cache.indices;
        const city::ForecastUpload layout{data.size() * sizeof(QuayVertex), indices.size() * sizeof(uint16_t)};
        if (speculative && layout.fits()) {
            if (!forecastUpload)
                forecastUpload.emplace(device, layout.capacity, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
            auto *buffer = forecastUpload->buffer;
            // Cycle if a previous command still references this transfer.
            void *mapped = requireGPU(SDL_MapGPUTransferBuffer(device, buffer, true), "Transfert de quartier");
            layout.write(mapped, data.data(), indices.data());
            SDL_UnmapGPUTransferBuffer(device, buffer);
            page.buffer = uploadFrom(device, copy, buffer, 0, Uint32(layout.vertices), SDL_GPU_BUFFERUSAGE_VERTEX);
            if (!indices.empty())
                page.indices = uploadFrom(device, copy, buffer, Uint32(layout.vertices),
                                          Uint32(layout.indices), SDL_GPU_BUFFERUSAGE_INDEX);
        } else {
            // A camera cut or the initial load can require many simultaneous
            // transfers. Do not retain a full-size allocation per page.
            if (!data.empty())
                page.buffer = upload(device, copy, data.data(), layout.vertices);
            if (!indices.empty())
                page.indices = upload(device, copy, indices.data(), layout.indices, SDL_GPU_BUFFERUSAGE_INDEX);
        }
        page.loaded = true;
    }
    void refresh(SDL_GPUCopyPass *copy, F eye, bool moved) {
        bool jump = glm::distance(anchor, eye) > 150.f;
        if (moved) {
            anchor = eye;
            active.clear();
            if (jump)
                lod.assign(cells.size(), {-1, -1});
        }
        // A recenter must not wait for an off-screen decoder. Borrow an
        // idle worker for direct loads, leaving all other jobs in flight.
        std::array<city::Decoder *, 2> idle{};
        unsigned available = 0;
        for (auto &worker : decoders) {
            if (auto *p = worker.current()) {
                if (p->gap(anchor) > city::Forecast::activeGap)
                    continue;
                worker.collect(true);
                transfer(copy, *p, worker);
                ++stats.direct;
            }
            idle[available++] = &worker;
        }
        queue.clear();
        for (auto &page : pages) {
            float gap = page.gap(anchor);
            // Before the next 32 m recenter the outer ground radius can
            // grow by another 64 m. Include 8 m of visibility hysteresis.
            if (gap <= city::Forecast::activeGap) {
                if (!moved)
                    continue;
                if (!page.loaded) {
                    ++stats.direct;
                    if (!available) {
                        // Both workers are still busy and a required page
                        // is cold. No spare transfer has occurred this frame.
                        auto &spare = decoders[nextWorker];
                        auto *pending = spare.collect(true);
                        if (forecast.retain(*pending, pending->gap(anchor), map.metro.paris)) {
                            transfer(copy, *pending, spare);
                            ++stats.staged;
                        }
                        idle[available++] = &spare;
                    }
                    auto &worker = *idle[stats.direct % available];
                    if (auto *ready = worker.collect(true))
                        transfer(copy, *ready, worker);
                    worker.submit(page);
                }
                if (jump && page.loaded)
                    for (auto &part : page.parts) {
                        part.inRange[0] = part.inRange[1] = false;
                        part.reliefHistory[0] = part.reliefHistory[1] = -1;
                    }
                active.push_back(&page);
            } else if (forecast.retain(page, gap, map.metro.paris)) {
                if (!page.loaded && decoders[0].current() != &page && decoders[1].current() != &page) {
                    float rank = forecast.priority(page, eye, gap);
                    if (forecast.warm(page, rank))
                        queue.emplace_back(rank, &page);
                }
            } else if (page.loaded)
                release(page);
        }
        if (moved)
            for (unsigned i = 0; i < available; ++i) {
                auto &worker = *idle[i];
                if (auto *ready = worker.collect(true))
                    transfer(copy, *ready, worker);
            }
        std::sort(queue.begin(), queue.end(), std::greater<>());
        if (!moved)
            return;
        // Preserve the order of coplanar surfaces within each layer.
        // Draw nearby buildings ahead of terrain and more distant districts.
        std::stable_sort(active.begin(), active.end(), [eye](const auto *a, const auto *b) {
            auto bucket = [eye](const auto *page) {
                F d = eye - glm::clamp(eye, page->lo, page->hi);
                return int(glm::length(d) / 128.f) * 4 + (page->layer == 1   ? 0u
                                                          : page->layer == 0 ? 1u
                                                                             : page->layer);
            };
            return bucket(a) < bucket(b);
        });
    }

  public:
    struct {
        unsigned direct = 0, staged = 0;
    } stats;
    surfaces::Audit audit;
    unsigned concurrent = 0, nextWorker = 0, reordered = 0;
    size_t cachedBlocks() const { return order.count(); }
    size_t reliefBlocks() const { return reliefs.count(); }
    uint64_t reliefSavings() const { return savedReliefTriangles; }
    uint64_t trimTriangles() const { return trimSubmitted; }
    explicit City(bool paris, bool instanced = false, const std::filesystem::path &cache = {})
        : map(perthMap(paris)), cells(map.cells), pages(city::layout(map.metro, instanced)),
          decoders{city::Decoder(map.metro, &order), city::Decoder(map.metro, &order)} {
        if (paris && !cache.empty()) {
            order.load(cache, map.metro);
            if (reliefs.load(cache.parent_path() / "paris.ikl2", map.metro))
                for (auto &page : pages)
                    if (page.detail == 232)
                        page.reliefs = &reliefs;
        }
        if (instanced && !paris) {
            std::unique_ptr<gzFile_s, decltype(&gzclose)> f(
                gzopen(resource("assets/perth/groves.ikg").c_str(), "rb"), gzclose);
            char magic[4];
            if (!f || gzread(f.get(), magic, 4) != 4 || memcmp(magic, "IKG1", 4) ||
                gzread(f.get(), &treeBegin, 4) != 4 || gzread(f.get(), &treeEnd, 4) != 4 ||
                treeBegin >= treeEnd || treeEnd > map.vertices.size())
                throw std::runtime_error("Perth • intervalle des arbres invalide");
            std::erase_if(cells,
                          [this](const Sector &s) { return s.first >= treeBegin && s.first < treeEnd; });
            for (auto &s : cells) {
                if (s.first >= treeEnd)
                    s.first -= treeEnd - treeBegin;
                else if (s.first + s.levels.back() > treeBegin)
                    throw std::runtime_error("Perth • secteur d’arbres incomplet");
            }
        }
    }
    City(const City &) = delete;
    City &operator=(const City &) = delete;
    ~City() {
        for (auto &page : pages)
            release(page);
        if (core)
            SDL_ReleaseGPUBuffer(device, core);
        if (coreIndices)
            SDL_ReleaseGPUBuffer(device, coreIndices);
        if (skyline)
            SDL_ReleaseGPUBuffer(device, skyline);
        if (skylineIndices)
            SDL_ReleaseGPUBuffer(device, skylineIndices);
    }
    // Build the immutable mesh on the CPU while the device is preparing
    // shaders and textures. The collision vertices always remain untouched.
    city::ResidentMesh buildCore() {
        city::ResidentMesh mesh;
        auto &vertices = mesh.vertices;
        vertices.reserve(map.vertices.size() - (treeEnd - treeBegin) + storefront::capacity(map.metro.paris) +
                         (map.metro.paris ? notre_dame::capacity : 0u));
        vertices.insert(vertices.end(), map.vertices.begin(), map.vertices.begin() + treeBegin);
        vertices.insert(vertices.end(), map.vertices.begin() + treeEnd, map.vertices.end());
        if (map.metro.paris)
            notre_dame::install(vertices, cells);
        audit = cleanCore(vertices, cells, map.metro.paris);
        if (map.metro.paris)
            city::markMonuments(vertices);
        if (map.metro.paris)
            walls = city::LandmarkWall::collect(vertices, cells);
        if (map.metro.paris) {
            arches.resize(cells.size());
            for (size_t i = 0; i < cells.size(); ++i)
                arches[i] = city::Arch::collect(vertices, cells[i]);
        }
        storefront::paint(vertices, shops, map.metro.paris);
        if (map.metro.paris) {
            slices.build(vertices);
            mesh.indices = city::IndexCache::resident(vertices);
        }
        return mesh;
    }
    void init(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, const city::ResidentMesh &mesh,
              panorama::Mesh &background) {
        device = dev;
        core = upload(dev, copy, mesh.vertices.data(), mesh.vertices.size() * sizeof(QuayVertex));
        if (!mesh.indices.empty())
            coreIndices = upload(dev, copy, mesh.indices.data(), mesh.indices.size() * sizeof(uint32_t),
                                 SDL_GPU_BUFFERUSAGE_INDEX);
        if (!background.tiles.empty()) {
            skyline = upload(dev, copy, background.vertices.data(),
                             background.vertices.size() * sizeof(QuayVertex));
            skylineIndices = upload(dev, copy, background.indices.data(),
                                    background.indices.size() * sizeof(uint32_t), SDL_GPU_BUFFERUSAGE_INDEX);
            skylineTiles = std::move(background.tiles);
        }
    }
    void prime(SDL_GPUCopyPass *copy, F eye) {
        if (lod.empty())
            primed = city::initialPages(map.metro, &order, pages, eye, map_startup::lanes(),
                                        [&](auto &page, auto &worker) { transfer(copy, page, worker); });
    }
    void prepare(SDL_GPUCopyPass *copy, F eye, F velocity = F(0), std::optional<F> upcoming = std::nullopt,
                 double seconds = -1.) {
        stats = {std::exchange(primed, 0u), 0};
        // Poll, never wait for speculation. After a jump a completed
        // job may be outside the retention radius. Drop it before upload.
        const bool moved = glm::distance(eye, anchor) > city::Forecast::recenter;
        const auto predicted = path.observe(eye, velocity, seconds);
        const city::Forecast next{predicted.travel, upcoming, predicted.early, predicted.seek};
        const bool changed = moved || next.changed(forecast);
        if (changed)
            forecast = next;
        unsigned startWorker = nextWorker;
        for (unsigned offset = 0; offset < decoders.size(); ++offset) {
            if (stats.staged)
                break;
            auto &worker = decoders[(startWorker + offset) % decoders.size()];
            if (auto *ready = worker.collect(false)) {
                if (!forecast.retain(*ready, ready->gap(moved ? eye : anchor), map.metro.paris))
                    continue;
                transfer(copy, *ready, worker, true);
                nextWorker = (startWorker + offset + 1) % decoders.size();
                ++stats.staged;
            }
        }
        if (changed)
            refresh(copy, eye, moved);
        for (auto &worker : decoders)
            if (!worker.busy() && !queue.empty()) {
                worker.submit(*queue.back().second);
                queue.pop_back();
            }
        if (decoders[0].busy() && decoders[1].busy())
            ++concurrent;
    }
    bool shadowReady(F eye) { return city::shadowPages(pages, eye, upcomingShadow); }
    bool referencePanes = false; // A/B inspection only
    bool hasPanes() const { return !panes.empty(); }
    // Prime the wide reflection's reverse-Z buffer before distant monuments
    // are shaded. Use only the same nearby opaque spans as the colour pass.
    // The 180 m subset is inside both full-detail reach and the shortest
    // terrain fan threshold, regardless of streaming history or camera roll.
    void drawMirrorOccluders(SDL_GPURenderPass *pass, const M &vp, F eye,
                             const DistantWater &water) const {
        const city::View view(vp, eye, true, false);
        city::Batch batch{pass};
        for (size_t i = 0; i < cells.size(); ++i) {
            const auto &cell = cells[i];
            const auto &arch = arches[i];
            if ((city::nearLandmark(cell, eye) || arch.nearby(cell, eye)) && water.visible(cell) &&
                water.reachesMask(cell)) {
                auto span = view.resident(cell, true, true);
                if (arch.full)
                    span.count = min(span.count, arch.full);
                if (span.count)
                    drawCore(batch, span, view, water);
            }
        }
        for (const auto *page : active) {
            if (page->layer > 1 || page->detail || !page->buffer)
                continue;
            const F d = eye - glm::clamp(eye, page->lo, page->hi);
            if (glm::dot(d, d) > sq(180.f) || !view.visible(*page))
                continue;
            for (const auto &part : page->parts) {
                if (!part.mirrorOccluder.count)
                    continue;
                const auto &b = map.metro.blocks[part.block];
                if (b.distance2(eye) <= sq(180.f) && view.visible(b) && water.visible(b) && water.reachesMask(b))
                    batch.append(page->buffer, part.mirrorOccluder, page->indices);
            }
        }
        batch.flush();
    }
    void drawPanes(SDL_GPURenderPass *pass) const {
        city::Batch batch{pass};
        for (auto &pane : panes)
            batch.append(pane.buffer, pane.range, pane.indices);
        batch.flush();
    }
    enum class Draw { Opaque, Cutout, Occluders, Shadow, FutureShadow, Mirror };
    void draw(SDL_GPURenderPass *pass, const M &vp, F eye, Draw mode, float sweep = 0.f,
              const DistantWater &water = {}, const std::function<void(bool)> &selectPipeline = {}) {
        const bool mirror = mode == Draw::Mirror, depth = mode == Draw::Shadow || mode == Draw::FutureShadow;
        const bool mask = mode == Draw::Cutout, prepass = mode == Draw::Occluders;
        if (mask)
            panes.clear();
        city::View view(vp, eye, mirror, depth);
        const city::WallCones hiddenBy(view, cells, walls);
        city::Batch batch{pass};
        // Keep coplanar ties in archive order. Ground intersecting the
        // water must keep the original per-pixel waterline discard. Moving
        // it to a geometric clip changes MSAA coverage on the banks.
        const bool split = mirror && map.metro.paris && selectPipeline;
        const bool specialize = (prepass || mode == Draw::Opaque) && map.metro.paris && selectPipeline;
        bool alternate = false;
        auto select = [&](bool next) {
            if (next != alternate) {
                batch.flush();
                alternate = next;
                selectPipeline(alternate);
            }
        };
        if (!mask)
            for (size_t i = 0; i < cells.size(); ++i) {
                const auto &cell = cells[i];
                if (prepass && map.metro.paris && !city::nearLandmark(cell, eye) && !arches[i].nearby(cell, eye))
                    continue;
                auto span = view.resident(cell, map.metro.paris, prepass, depth ? nullptr : &lod[i][mirror]);
                if (!span.count || (mirror && (!water.visible(cell) || !water.reachesMask(cell))))
                    continue;
                if (split && cell.lo.y <= .1f) {
                    const unsigned count = span.first == cell.first ? arches[i].full : arches[i].proxy;
                    if (count && count <= span.count) {
                        select(true);
                        drawCore(batch, {span.first, count}, view, water);
                        if (count == span.count)
                            continue;
                        span.first += count;
                        span.count -= count;
                    }
                }
                if (split)
                    select(cell.lo.y > .1f);
                drawCore(batch, span, view, water);
            }
        if (!mask && !prepass)
            for (const auto &g : shops)
                if (auto n = g.count(eye, mirror); n && view.visible(g) && (!mirror || water.visible(g))) {
                    if (split)
                        select(g.lo.y > .1f);
                    drawCore(batch, {g.first, n}, view, water);
                }
        for (auto *page : mode == Draw::FutureShadow ? upcomingShadow : active) {
            if (!page->buffer || (mask && !page->cutouts) || (prepass && page->layer > 1 && !page->trim) ||
                !view.visible(*page))
                continue;
            float radius = page->radius(eye);
            if (mirror && page->layer)
                radius *= .62f;
            for (auto &part : page->parts) {
                const auto &b = map.metro.blocks[part.block];
                if (!mirror && part.castsShadow == mask)
                    continue;
                if (prepass && page->layer > 1) {
                    // Match the exact hysteresis decision of the opaque pass
                    // without changing it: a depth-only ghost would punch a hole.
                    if (!part.trim || b.distance2(eye) > sq(radius + (part.inRange[0] ? 8.f : 0.f)))
                        continue;
                } else if (depth || prepass) {
                    if (b.distance2(eye) > sq(b.detail ? radius + 8.f : depth ? 1250.f : 180.f))
                        continue;
                } else {
                    bool &inRange = part.inRange[mirror];
                    inRange = b.distance2(eye) <= sq(radius + (inRange ? 8.f : 0.f));
                    if (!inRange)
                        continue;
                }
                if (view.visible(b) && (!mirror || water.visible(b))) {
                    if (split && part.vertices.count)
                        select(part.castsShadow && b.lo.y > .1f);
                    // A solid can straddle two archive blocks. Keep the two-sided
                    // pipeline near the streaming limit and outside the main view.
                    if (specialize) {
                        const bool trim = part.haussmann && b.distance2(eye) <= sq(page->detail == 58 ? 27.f : 80.f);
                        select(trim);
                        if (trim && !prepass)
                            trimSubmitted += part.vertices.count / 3;
                    }
                    // Preserve the full shadow map, including a prefetched one.
                    // Neither light nor reflection can change the camera history.
                    const bool distant =
                        part.distant.count &&
                        (page->detail == 232
                             ? !depth && city::ReliefLod::coarse(b.distance2(eye), part.reliefHistory[mirror])
                             : sweep > 0 && b.distance2(eye) > sq(3250.f - 2350.f * sweep));
                    if (distant && mode == Draw::Opaque && page->detail == 232)
                        savedReliefTriangles += (part.vertices.count - part.distant.count) / 3;
                    // Reuse visibility and archive order. Never sort by eye distance:
                    // a change of side at a ridge must not swap overlapping sheets.
                    // Preserve visibility history before skipping a hidden draw.
                    // Exclude the skyline and moving foliage from this test.
                    // Preserve hysteresis even for a page below the masked horizon.
                    // Exclude the skyline, whose vertex shader moves its foundations.
                    if (mirror && !water.reachesMask(b))
                        continue;
                    if (hiddenBy.count && b.layer <= 2 && hiddenBy.hidden(b))
                        continue;
                    if (mask && part.glazed && !referencePanes)
                        panes.push_back({page->buffer, page->indices, part.vertices});
                    else
                        batch.append(page->buffer, distant ? part.distant : part.vertices, page->indices);
                }
            }
        }
        if (specialize)
            select(false);
        // Draw the far field last. Early depth rejects the part hidden
        // behind nearby roofs, and no background tile casts local shadows.
        if (!skylineTiles.empty() && (mode == Draw::Opaque || mirror)) {
            // The skyline sinks in the vertex shader during its LOD blend.
            if (split)
                select(false);
            const float inner = city::reach(1, abs(eye.y)) * (mirror ? .62f : 1.f) - 340.f;
            for (const auto &tile : skylineTiles)
                if (tile.inRange(eye, inner) && view.visible(tile) && (!mirror || water.visible(tile)))
                    batch.append(skyline, {tile.first, tile.count}, skylineIndices,
                                 SDL_GPU_INDEXELEMENTSIZE_32BIT);
        }
        batch.flush();
    }
};
} // namespace ik::gpu
