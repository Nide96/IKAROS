#pragma once
#include "gpu/device.hpp"
#include "gpu/indexed.hpp"
#include "gpu/surfaces.hpp"
#include "gpu/prefetch.hpp"
#include "perth_materials.hpp"
#include <exception>
#include <functional>
#include <map>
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
            F corner = glm::mix(b.lo, b.hi, glm::greaterThan(n, F(0)));
            if (glm::dot(n, corner) + plane.w < 0.f)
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
        int level = 0;
        if (paris) {
            if (dd > sq((mirror ? .68f : 1.f) * (cell.hi.y > 92.f ? 4900.f : 2900.f)))
                return {};
            level = closer(mirror ? 201.6f : 896.f, 1);
        } else {
            float scale = mirror ? .63f : 1.4f;
            if (cell.surface) {
                if (dd > sq(reach(0, abs(eye.y))))
                    return {};
            } else {
                float altitude = min(1.f, abs(eye.y) / 115.f);
                float far = (mirror ? 575.f : 920.f) * scale + 960.f * altitude + (mirror ? 380.f : 170.f);
                if (dd > sq(mirror ? 1650.f : 2300.f) || (cell.hi.y < 52.f && dd > sq(far)) ||
                    (cell.hi.y < 15.f && altitude < .45f && dd > sq(mirror ? 430.f : 680.f)))
                    return {};
            }
            if (!cell.levels[0] && dd > sq((mirror ? 290.f : 520.f) * scale))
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

// Keep QuayVertex packed. Only the GPU copy gets the monument bit. The
// normal's fourth signed byte contains the material id, which must fit in 7 bits.
inline void markMonuments(std::vector<QuayVertex> &vertices) {
    for (auto &v : vertices)
        if (v.id < 64 && v.params && v.params <= 198)
            v.id |= 64;
}

struct Part {
    unsigned block;
    Range vertices{};
    bool inRange[2]{};
    bool castsShadow = true;
    Range distant{};
};

struct Page : Bounds {
    unsigned layer = 0, capacity = 0, detail = 0;
    std::vector<Part> parts;
    SDL_GPUBuffer *buffer = nullptr, *indices = nullptr;
    bool loaded = false, cutouts = false, counted = false;
    surfaces::Audit audit;

    float radius(F eye) const { return detail ? float(detail) : reach(layer, abs(eye.y)); }
    float gap(F eye) const { return glm::distance(eye, glm::clamp(eye, lo, hi)) - radius(eye); }

    void decode(const Metro &metro, std::vector<QuayVertex> &data) {
        data.clear();
        data.reserve(capacity);
        surfaces::Filter filter;
        for (auto &part : parts) {
            part.distant = {};
            auto section = metro.load(part.block);
            if (layer != 3)
                section.resize(filter.triangles(section.data(), unsigned(section.size())));
            part.vertices = {unsigned(data.size()), unsigned(section.size())};
            part.inRange[0] = part.inRange[1] = false;
            // Transparent metalwork and fountain spray have dedicated IKS3
            // blocks. Their backing quads would otherwise cast solid shadows.
            if (metro.paris && !section.empty())
                part.castsShadow = section.front().id != 24 && section.front().id != 30;
            cutouts |= !part.castsShadow;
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
        cache.pack(data);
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

    bool changed(const Forecast &old) const {
        return glm::distance(travel, old.travel) > 24.f || cut.has_value() != old.cut.has_value() ||
               (cut && glm::distance(*cut, *old.cut) > 16.f);
    }
    static constexpr float activeGap = 112.f;
    bool retain(const Page &page, float gap, bool paris) const {
        // Two road tiles cover the outer Perth districts. Also allow for
        // a 70 m climb and give resident pages a 128 m eviction margin.
        float radius = paris ? 512.f : 2.f * StreetMap::metres;
        radius += page.layer == 0 ? 140.f : page.layer == 1 ? 70.f : 0.f;
        return gap <= radius + (page.loaded ? 128.f : 0.f) || (cut && page.gap(*cut) <= activeGap);
    }
    float priority(const Page &page, F eye, float gap) const {
        // Keep the next 32 m safety margin first, even on a hard reversal.
        constexpr float guard = activeGap + 32.f;
        if (gap <= guard)
            return gap;
        float score = min(gap, page.gap(eye + travel));
        if (cut)
            score = min(score, page.gap(*cut));
        return guard + max(0.f, score);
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
    explicit Decoder(const Metro &metro)
        : worker([this, &metro] {
              for (;;) {
                  start.acquire();
                  if (!pending)
                      return;
                  try {
                      pending->decode(metro, data);
                      pending->pack(metro, data, cache);
                  } catch (...) {
                      error = std::current_exception();
                  }
                  finished.release();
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
    void append(SDL_GPUBuffer *buffer, Range next, SDL_GPUBuffer *indices = nullptr) {
        if (!next.count)
            return;
        if (bound != buffer) {
            flush();
            bound = buffer;
            SDL_GPUBufferBinding binding{buffer, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);
            index = indices;
            if (index) {
                SDL_GPUBufferBinding elements{index, 0};
                SDL_BindGPUIndexBuffer(pass, &elements, SDL_GPU_INDEXELEMENTSIZE_16BIT);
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
    unsigned treeBegin = 0, treeEnd = 0;
    std::vector<city::Page> pages;
    SDL_GPUDevice *device = nullptr;
    SDL_GPUBuffer *core = nullptr;
    F anchor{1e8f};
    std::vector<city::Page *> active, upcomingShadow;
    std::vector<std::pair<float, city::Page *>> queue;
    std::array<city::Decoder, 2> decoders;
    std::vector<std::array<int8_t, 2>> lod;
    city::Forecast forecast;

    void release(city::Page &page) {
        if (page.buffer)
            SDL_ReleaseGPUBuffer(device, page.buffer);
        if (page.indices)
            SDL_ReleaseGPUBuffer(device, page.indices);
        page.buffer = page.indices = nullptr;
        page.loaded = false;
    }
    void transfer(SDL_GPUCopyPass *copy, city::Page &page, const city::Decoder &decoder) {
        const auto &data = decoder.data;
        if (!page.counted) {
            audit += page.audit;
            page.counted = true;
        }
        if (!data.empty())
            page.buffer = upload(device, copy, data.data(), data.size() * sizeof(QuayVertex));
        const auto &indices = decoder.cache.indices;
        if (!indices.empty())
            page.indices = upload(device, copy, indices.data(), indices.size() * sizeof(uint16_t),
                                  SDL_GPU_BUFFERUSAGE_INDEX);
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
        // A second speculative transfer stays queued until the next
        // frame. Only promote it to a direct transfer if it is now visible.
        city::Decoder *reserved = nullptr;
        for (auto &worker : decoders) {
            if (auto *p = worker.current()) {
                if (p->gap(anchor) <= city::Forecast::activeGap) {
                    worker.collect(true);
                    transfer(copy, *p, worker);
                    ++stats.direct;
                } else
                    reserved = &worker;
            }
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
                    auto &worker = reserved ? decoders[reserved == &decoders[0] ? 1 : 0]
                                            : decoders[stats.direct % decoders.size()];
                    if (auto *ready = worker.collect(true))
                        transfer(copy, *ready, worker);
                    worker.submit(page);
                }
                if (jump && page.loaded)
                    for (auto &part : page.parts)
                        part.inRange[0] = part.inRange[1] = false;
                active.push_back(&page);
            } else if (forecast.retain(page, gap, map.metro.paris)) {
                if (!page.loaded && (!reserved || reserved->current() != &page))
                    queue.emplace_back(forecast.priority(page, eye, gap), &page);
            } else if (page.loaded)
                release(page);
        }
        if (moved)
            for (auto &worker : decoders) {
                if (&worker == reserved)
                    continue;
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
    unsigned concurrent = 0, nextWorker = 0;
    explicit City(bool paris, bool instanced = false)
        : map(perthMap(paris)), cells(map.cells), pages(city::layout(map.metro, instanced)),
          decoders{city::Decoder(map.metro), city::Decoder(map.metro)} {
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
    }
    void prepare(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, F eye, F velocity = F(0),
                 std::optional<F> upcoming = std::nullopt) {
        stats = {};
        if (!core) {
            device = dev;
            if (map.metro.paris) {
                auto vertices = map.vertices;
                audit = cleanCore(vertices, cells, true);
                city::markMonuments(vertices);
                core = upload(dev, copy, vertices.data(), vertices.size() * sizeof(QuayVertex));
            } else if (treeEnd) {
                std::vector<QuayVertex> packed;
                packed.reserve(map.vertices.size() - (treeEnd - treeBegin));
                packed.insert(packed.end(), map.vertices.begin(), map.vertices.begin() + treeBegin);
                packed.insert(packed.end(), map.vertices.begin() + treeEnd, map.vertices.end());
                audit = cleanCore(packed, cells, false);
                core = upload(dev, copy, packed.data(), packed.size() * sizeof(QuayVertex));
            } else {
                auto vertices = map.vertices;
                audit = cleanCore(vertices, cells, false);
                core = upload(dev, copy, vertices.data(), vertices.size() * sizeof(QuayVertex));
            }
        }
        // Both workers have disjoint page ownership. Throttle
        // speculative uploads to one per frame. A change
        // of heading drains the old forecast without stalling this frame.
        const bool moved = glm::distance(eye, anchor) > 32.f;
        unsigned startWorker = nextWorker;
        for (unsigned offset = 0; offset < decoders.size(); ++offset) {
            if (stats.staged)
                break;
            auto &worker = decoders[(startWorker + offset) % decoders.size()];
            if (auto *ready = worker.collect(moved)) {
                transfer(copy, *ready, worker);
                nextWorker = (startWorker + offset + 1) % decoders.size();
                ++stats.staged;
            }
        }
        city::Forecast next{predictedTravel(velocity), upcoming};
        if (!moved && next.changed(forecast) && (decoders[0].busy() || decoders[1].busy()))
            return;
        if (moved || next.changed(forecast)) {
            forecast = next;
            refresh(copy, eye, moved);
        }
        for (auto &worker : decoders)
            if (!worker.busy() && !queue.empty()) {
                worker.submit(*queue.back().second);
                queue.pop_back();
            }
        if (decoders[0].busy() && decoders[1].busy())
            ++concurrent;
    }
    bool shadowReady(F eye) { return city::shadowPages(pages, eye, upcomingShadow); }
    enum class Draw { Opaque, Cutout, Occluders, Shadow, FutureShadow, Mirror };
    void draw(SDL_GPURenderPass *pass, const M &vp, F eye, Draw mode, float sweep = 0.f) {
        const bool mirror = mode == Draw::Mirror, depth = mode == Draw::Shadow || mode == Draw::FutureShadow;
        const bool mask = mode == Draw::Cutout, prepass = mode == Draw::Occluders;
        city::View view(vp, eye, mirror, depth);
        city::Batch batch{pass};
        if (!mask && (!prepass || !map.metro.paris))
            for (size_t i = 0; i < cells.size(); ++i)
                batch.append(core, view.resident(cells[i], map.metro.paris, prepass,
                                                 depth ? nullptr : &lod[i][mirror]));
        for (auto *page : mode == Draw::FutureShadow ? upcomingShadow : active) {
            if (!page->buffer || (mask && !page->cutouts) || (prepass && page->layer > 1) ||
                !view.visible(*page))
                continue;
            float radius = page->radius(eye);
            if (mirror && page->layer)
                radius *= .62f;
            for (auto &part : page->parts) {
                const auto &b = map.metro.blocks[part.block];
                if (!mirror && part.castsShadow == mask)
                    continue;
                if (depth || prepass) {
                    if (b.distance2(eye) > sq(b.detail ? radius + 8.f : depth ? 1250.f : 180.f))
                        continue;
                } else {
                    bool &inRange = part.inRange[mirror];
                    inRange = b.distance2(eye) <= sq(radius + (inRange ? 8.f : 0.f));
                    if (!inRange)
                        continue;
                }
                if (view.visible(b)) {
                    const bool distant = sweep > 0 && part.distant.count &&
                                         b.distance2(eye) > sq(3250.f - 2350.f * sweep);
                    batch.append(page->buffer, distant ? part.distant : part.vertices, page->indices);
                }
            }
        }
        batch.flush();
    }
};
} // namespace ik::gpu
