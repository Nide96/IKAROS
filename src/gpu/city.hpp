#pragma once
#include "gpu/device.hpp"
#include "gpu/indexed.hpp"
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
    Range resident(const Sector &cell, bool paris) const {
        F d = eye - glm::clamp(eye, cell.lo, cell.hi);
        float dd = glm::dot(d, d);
        if (depth && dd > sq(1470.f))
            return {};
        int level = 0;
        if (paris) {
            if (dd > sq((mirror ? .68f : 1.f) * (cell.hi.y > 92.f ? 4900.f : 2900.f)))
                return {};
            level = dd < sq(mirror ? 201.6f : 896.f);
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
            level = dd < sq(42 * scale) ? 3 : dd < sq(142 * scale) ? 2 : dd < sq(575 * scale) ? 1 : 0;
        }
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
    unsigned layer = 0, capacity = 0;
    std::vector<Part> parts;
    SDL_GPUBuffer *buffer = nullptr, *indices = nullptr;
    bool loaded = false, cutouts = false;

    float gap(F eye) const { return glm::distance(eye, glm::clamp(eye, lo, hi)) - reach(layer, abs(eye.y)); }

    void decode(const Metro &metro, std::vector<QuayVertex> &data) {
        data.clear();
        data.reserve(capacity);
        for (auto &part : parts) {
            part.distant = {};
            auto section = metro.load(part.block);
            part.vertices = {unsigned(data.size()), unsigned(section.size())};
            part.inRange[0] = part.inRange[1] = false;
            // Transparent metalwork and fountain spray have dedicated IKS3
            // blocks. Their backing quads would otherwise cast solid shadows.
            if (metro.paris && !section.empty())
                part.castsShadow = section.front().id != 24 && section.front().id != 30;
            cutouts |= !part.castsShadow;
            data.insert(data.end(), section.begin(), section.end());
        }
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
        if (b.layer || b.lo.y <= .01f || b.hi.y - b.lo.y > 16.f || b.hi.x - b.lo.x != 128.f ||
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

// One decoder and one scratch allocation for a whole flight. The worker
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
    std::map<std::tuple<unsigned, int, int>, std::vector<unsigned>> tiles;
    for (unsigned i = 0; i < metro.blocks.size(); ++i) {
        const auto &b = metro.blocks[i];
        if (instanced && b.layer == 3)
            continue;
        F center = (b.lo + b.hi) * .5f;
        tiles[{b.layer, int(floor(center.z / 384.f)), int(floor(center.x / 384.f))}].push_back(i);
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
    city::Decoder decoder;
    city::Forecast forecast;

    void release(city::Page &page) {
        if (page.buffer)
            SDL_ReleaseGPUBuffer(device, page.buffer);
        if (page.indices)
            SDL_ReleaseGPUBuffer(device, page.indices);
        page.buffer = page.indices = nullptr;
        page.loaded = false;
    }
    void transfer(SDL_GPUCopyPass *copy, city::Page &page, const std::vector<QuayVertex> &data) {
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
                    page.decode(map.metro, decoder.data);
                    page.pack(map.metro, decoder.data, decoder.cache);
                    transfer(copy, page, decoder.data);
                }
                if (jump)
                    for (auto &part : page.parts)
                        part.inRange[0] = part.inRange[1] = false;
                active.push_back(&page);
            } else if (forecast.retain(page, gap, map.metro.paris)) {
                if (!page.loaded)
                    queue.emplace_back(forecast.priority(page, eye, gap), &page);
            } else if (page.loaded)
                release(page);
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
    explicit City(bool paris, bool instanced = false)
        : map(perthMap(paris)), cells(map.cells), pages(city::layout(map.metro, instanced)),
          decoder(map.metro) {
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
                city::markMonuments(vertices);
                core = upload(dev, copy, vertices.data(), vertices.size() * sizeof(QuayVertex));
            } else if (treeEnd) {
                std::vector<QuayVertex> packed;
                packed.reserve(map.vertices.size() - (treeEnd - treeBegin));
                packed.insert(packed.end(), map.vertices.begin(), map.vertices.begin() + treeBegin);
                packed.insert(packed.end(), map.vertices.begin() + treeEnd, map.vertices.end());
                core = upload(dev, copy, packed.data(), packed.size() * sizeof(QuayVertex));
            } else
                core = upload(dev, copy, map.vertices.data(), map.vertices.size() * sizeof(QuayVertex));
        }
        // Decode one page ahead off the render thread. Only the owner of the
        // copy pass accesses SDL. Complete any pending decode before changing
        // the page lists, including when a restart teleports the camera.
        bool moved = glm::distance(eye, anchor) > 32.f;
        if (auto *page = decoder.collect(moved)) {
            transfer(copy, *page, decoder.data);
            ++stats.staged;
        }
        city::Forecast next{predictedTravel(velocity), upcoming};
        // A turn or an approaching cut can change priorities while hovering.
        // Never block the worker solely to reorder speculative requests.
        if (moved || (!decoder.busy() && next.changed(forecast))) {
            forecast = next;
            refresh(copy, eye, moved);
        }
        if (!decoder.busy() && !queue.empty()) {
            decoder.submit(*queue.back().second);
            queue.pop_back();
        }
    }
    bool shadowReady(F eye) { return city::shadowPages(pages, eye, upcomingShadow); }
    enum class Draw { Opaque, Cutout, Occluders, Shadow, FutureShadow, Mirror };
    void draw(SDL_GPURenderPass *pass, const M &vp, F eye, Draw mode, float sweep = 0.f) {
        const bool mirror = mode == Draw::Mirror, depth = mode == Draw::Shadow || mode == Draw::FutureShadow;
        const bool mask = mode == Draw::Cutout, prepass = mode == Draw::Occluders;
        city::View view(vp, eye, mirror, depth);
        city::Batch batch{pass};
        if (!mask && !prepass)
            for (const auto &cell : cells)
                batch.append(core, view.resident(cell, map.metro.paris));
        for (auto *page : mode == Draw::FutureShadow ? upcomingShadow : active) {
            if (!page->buffer || (mask && !page->cutouts) || (prepass && page->layer > 1) ||
                !view.visible(*page))
                continue;
            float radius = city::reach(page->layer, abs(eye.y));
            if (mirror && page->layer)
                radius *= .62f;
            for (auto &part : page->parts) {
                const auto &b = map.metro.blocks[part.block];
                if (!mirror && part.castsShadow == mask)
                    continue;
                if (depth || prepass) {
                    if (b.distance2(eye) > sq(depth ? 1250.f : 180.f))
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
