// CPU-only integration checks for the optional caches, on the real map.
#include "gpu/city.hpp"
#include "gpu/facades.hpp"
#include "gpu/rivoli_materials.hpp"
#include "gpu/textures.hpp"
#include <iostream>
#include <sstream>

using namespace ik;
namespace city = gpu::city;
namespace f = gpu::facades;
namespace fs = std::filesystem;
static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

static void gallery(const fs::path &root) {
    namespace r = gpu::rivoli;
    static_assert(r::levels == 11 && r::layers == 6 && r::size <= 32 * 1024 * 1024);
    auto file = root / "rivoli.ikm";
    std::vector<uint8_t> data(r::size);
    check(r::load(file, data), "Missing or corrupt gallery");
    check(!r::load(root / "absent.ikm", data), "Absent gallery accepted");
    check(!r::load(file, std::span(data).first(r::size - 4)), "Tiny gallery upload");
    for (unsigned layer = 0; layer < r::layers; ++layer) {
        const auto *pixels = data.data() + r::stride * layer;
        const auto *tail = pixels + r::offset(r::levels - 1);
        if (layer < r::materials) {
            for (unsigned k = 0; k < 3; ++k)
                check(std::abs(int(tail[k]) - 128) < 12, "Biased surface mip");
            check(tail[3] > 78 && tail[3] < 240, "Unfiltered roughness");
        } else {
            unsigned lettering = 0, display = 0;
            for (unsigned j = 0; j < r::side * r::side; ++j) {
                unsigned alpha = pixels[4 * j + 3];
                for (int c = 0; c < 3; c++)
                    check(pixels[4 * j + c] <= alpha, "Unassociated colour on transparent pixels");
                lettering += alpha > 127 && j < r::side * 128;
                display += alpha > 127 && j >= r::side * 744;
            }
            check(lettering > 4000 && display > 50000 && tail[3] > 135 && tail[3] < 245, "Empty gallery art");
        }
    }
    auto h = r::header(data);
    std::string bytes(reinterpret_cast<char *>(h.data()), sizeof h);
    bytes.append(reinterpret_cast<char *>(data.data()), data.size());
    std::istringstream bad(std::move(bytes), std::ios::binary);
    check(r::read(bad, data), "In-memory gallery read");
    bytes = std::move(bad).str();
    bytes.back() ^= 1;
    std::istringstream corrupt(std::move(bytes), std::ios::binary);
    check(!r::read(corrupt, data), "Gallery tail corruption");
    std::istringstream shortFile(std::string(reinterpret_cast<char *>(h.data()), sizeof h));
    check(!r::read(shortFile, data), "Truncated gallery accepted");
}

static void photos(const fs::path &root) {
    static_assert(f::size == 56626560 && f::levels == 10 && f::rgbaBytes(72) == 226491840);
    static_assert(f::pixels(7) == 6 && f::pixels(8) == 3 && f::pixels(9) == 1);
    auto file = root / "paris.i7c";
    std::vector<uint8_t> data(f::size);
    check(f::load(file, data), "Unreadable BC7");
    check(!f::load(file, std::span(data).first(data.size() - 1)), "Short upload");
    check(!f::load(root / "absent.i7c", data), "Missing cache accepted");
    unsigned next = 0;
    for (unsigned i = 0; i < f::layers; ++i)
        for (unsigned j = 0; j < f::levels; ++j) {
            unsigned n = (f::pixels(j) + 3) / 4;
            check(i * f::stride + f::offset(j) == next, "Discontinuous mip");
            for (unsigned last = next + 16 * n * n; next < last; next += 16)
                check(data[next] != 0, "Invalid BC7 mode");
        }
    check(next == data.size(), "Invalid BC7 length");
    auto tmp = root / "bad-cache.test";
    auto write = [&](uint32_t crc, unsigned n) {
        auto h = f::header(crc, f::checksum(data));
        std::ofstream out(tmp, std::ios::binary);
        out.write(reinterpret_cast<const char *>(h.data()), sizeof h);
        out.write(reinterpret_cast<const char *>(data.data()), n);
        out.close();
        check(bool(out), "Fixture write");
    };
    uint32_t crc = f::sourceCRC();
    write(crc ^ 1, f::size);
    check(!f::load(tmp, data), "Ignored source signature");
    write(crc, 64);
    check(!f::load(tmp, data), "Partial cache accepted");
    write(crc, f::size);
    {
        std::fstream bad(tmp, std::ios::in | std::ios::out | std::ios::binary);
        bad.seekp(-1, std::ios::end);
        bad.put(char(data.back() ^ 1));
    }
    check(!f::load(tmp, data), "Corrupt cache accepted");
    fs::remove(tmp);
    gpu::CityImages images(true);
    auto material = gpu::CityImages::materials();
    gpu::CityImages::ParisDetails details;
    bool relief = false;
    images.init(
        [&](int binding, int w, int h, int layers, const uint8_t *rgba) {
            check(binding != 5, "BC7 replaced by RGBA");
            if (binding != 11)
                return;
            check(!relief && w == 768 && h == 768 && layers == 29, "Invalid detail array");
            relief = true;
            ParisElevations original;
            for (int i = 0; i < layers; ++i) {
                auto *ref = original.readDetail();
                for (int j = 0; j < w * h; ++j, rgba += 4, ref += 3)
                    check(!std::memcmp(rgba, ref, 3) && rgba[3] == 255, "Changed relief");
            }
        },
        true, &material, &details);
    check(relief, "Detail array missing");
}

using Triangle = std::array<uint8_t, 3 * sizeof(QuayVertex)>;
static auto sorted(std::span<const QuayVertex> data) {
    std::vector<Triangle> triangles(data.size() / 3);
    std::memcpy(triangles.data(), data.data(), data.size_bytes());
    std::sort(triangles.begin(), triangles.end());
    return triangles;
}

static void neighbourhood(const Metro &map, const city::DrawOrder &order) {
    auto pages = city::layout(map, true);
    const F eye{2911.326f, 4.f, -841.765f};
    auto wanted = [&](const auto &p) { return p.gap(eye) <= city::Forecast::activeGap; };
    const unsigned expected = unsigned(std::count_if(pages.begin(), pages.end(), wanted));
    check(expected > 12, "Insufficient coverage of first neighbourhood");
    auto noTransfer = [](auto &, auto &) { throw std::logic_error("Unexpected upload"); };
    check(!city::initialPages(map, &order, pages, eye, 2, noTransfer), "Low core count fallback");
    std::vector<QuayVertex> reference;
    city::IndexCache cache;
    unsigned seen = 0;
    auto transfer = [&](city::Page &page, const city::Decoder &worker) {
        check(wanted(page) && !page.loaded, "Duplicate or out-of-range upload");
        auto copy = page;
        copy.decode(map, reference, &order);
        copy.pack(map, reference, cache);
        check(reference.size() == worker.data.size() &&
                  (reference.empty() ||
                   !std::memcmp(reference.data(), worker.data.data(), reference.size() * sizeof(QuayVertex))),
              "Concurrent vertex decode changed");
        check(cache.indices == worker.cache.indices && page.reordered == copy.reordered,
              "Concurrent triangle order changed");
        page.loaded = true;
        ++seen;
    };
    check(city::initialPages(map, &order, pages, eye, 6, transfer) == expected && seen == expected,
          "Incomplete first neighbourhood");
    check(!city::initialPages(map, &order, pages, eye, 6, noTransfer), "Loaded neighbourhood resubmitted");
    for (auto &page : pages)
        page.loaded = false;
    bool caught = false;
    try {
        city::initialPages(map, &order, pages, eye, 3, noTransfer);
    } catch (const std::logic_error &) {
        caught = true;
    }
    check(caught, "First neighbourhood ignored a failed transfer");
    std::cout << "First neighbourhood: " << seen << " identical pages\n";
}

static void geometry(const fs::path &root) {
    auto &map = perthMap(true).metro;
    city::DrawOrder order;
    for (auto invalid : {std::vector<uint16_t>{1, 1}, std::vector<uint16_t>{2, 0}}) {
        std::array<QuayVertex, 6> input{};
        bool rejected = false;
        try {
            order.add(0, input, invalid);
        } catch (const std::logic_error &) {
            rejected = true;
        }
        check(rejected && order.count() == 0, "Invalid permutation accepted");
    }
    auto file = root / "paris.iko";
    check(!order.load(root / "absent.iko", map), "Missing order accepted");
    check(!order.load(file, perthMap(false).metro), "Paris order applied to Perth");
    check(order.load(file, map) && order.count() > 0, "Order not loaded");
    neighbourhood(map, order);
    size_t blocks = 0, triangles = 0, handles = 0;
    std::array<unsigned, 3> boards{};
    std::vector<QuayVertex> ref, opt, scratch;
    city::IndexCache cache;
    for (auto &page : city::layout(map, true)) {
        if (page.layer != 2)
            continue;
        page.decode(map, ref);
        auto original = page.parts;
        page.decode(map, opt, &order);
        // rvShop relies on the raised brass handles up to its 55 m cutoff.
        // Match their front triangles separately from the brass mouldings.
        if (page.detail == 58 && rivoli_gallery::candidate(page)) {
            for (size_t j = 0; j < opt.size(); j += 3) {
                const auto &v = opt[j];
                if (v.id != storefront::Brass || v.rgb[0] != 183 || v.rgb[1] != 135 || v.rgb[2] != 67 ||
                    glm::dot(F2(v.n[0], v.n[2]), rivoli_gallery::inward) > -124.f ||
                    rivoli_gallery::across(v.p) < 8.35f || rivoli_gallery::across(v.p) > 10.8f)
                    continue;
                float a = v.p.y, b = opt[j + 1].p.y, c = opt[j + 2].p.y;
                if (std::abs(std::max({a, b, c}) - std::min({a, b, c}) - 5.33f * .128f) < .003f)
                    ++handles;
            }
        }
        if (page.detail == 132 && rivoli_gallery::candidate(page)) {
            for (size_t j = 0; j < opt.size(); j += 3) {
                const auto &v = opt[j];
                if (v.id || v.params < 252 || v.params > 254)
                    continue;
                ++boards[v.params - 252];
                for (int k = 0; k < 3; ++k) {
                    check(v.params == opt[j + k].params, "Mixed shop labels");
                    for (auto h : opt[j + k].uv) {
                        float u = glm::unpackHalf1x16(h);
                        check(std::min(std::abs(u), std::abs(1.f - u)) < .002f, "Fascia UV");
                    }
                }
            }
        }
        check(ref.size() == opt.size(), "Draw size");
        if (page.reordered) {
            scratch = opt;
            page.pack(map, scratch, cache);
            check(cache.indices.size() == opt.size(), "Lost indexed page");
            for (size_t j = 0; j < opt.size(); ++j)
                check(!std::memcmp(&opt[j], &scratch.at(cache.indices[j]), sizeof(QuayVertex)),
                      "Index mismatch");
        }
        unsigned changed = 0;
        for (size_t i = 0; i < page.parts.size(); ++i) {
            auto &part = page.parts[i];
            auto range = original[i].vertices;
            check(range.first == part.vertices.first && range.count == part.vertices.count,
                  "Changed draw range");
            if (!range.count)
                continue;
            auto a = std::span(ref).subspan(range.first, range.count);
            auto b = std::span(opt).subspan(range.first, range.count);
            if (!std::memcmp(a.data(), b.data(), a.size_bytes()))
                continue;
            check(part.castsShadow && !page.audit.conflicts, "Sensitive draw reordered");
            check(sorted(a) == sorted(b), "Triangle, winding or attribute changed");
            for (unsigned j = 0; j < range.count; ++j)
                check(a[j].id == b[j].id && a[j].params == b[j].params, "Changed material order");
            if (!blocks) {
                ++a[0].rgb[0];
                scratch.clear();
                check(!order.append(part.block, a, scratch) && scratch.empty(), "Stale order used");
            }
            ++blocks;
            ++changed;
            triangles += range.count / 3;
        }
        check(changed == page.reordered, "Inconsistent counters");
    }
    check(blocks == order.count(), "Missing or stale records");
    unsigned shops = 0;
    for (const auto &row : map.rivoliGalleries().rows)
        shops += row.bays;
    for (unsigned n : boards)
        check(n > 0 && n % 2 == 0, "Incomplete fascia");
    check(shops == 181 && boards[0] + boards[1] + boards[2] == 2 * shops, "Missing Rivoli sign");
    check(handles == 4 * shops, "Missing Rivoli door handle");
    auto tmp = root / "bad-order.test";
    fs::copy_file(file, tmp, fs::copy_options::overwrite_existing);
    fs::resize_file(tmp, fs::file_size(file) - 1);
    check(!order.load(tmp, map) && !order.count(), "Partial plan retained");
    fs::remove(tmp);
    std::cout << blocks << " reordered blocks, " << triangles << " intact triangles\n";
}

static void sculptures(const fs::path &root) {
    auto &map = perthMap(true).metro;
    city::DrawOrder order;
    city::ReliefLod cache;
    auto file = root / "paris.ikl2";
    check(order.load(root / "paris.iko", map), "Order needed for IKL2");
    check(!cache.load(root / "absent.ikl2", map), "Absent IKL2 accepted");
    check(!cache.load(file, perthMap(false).metro), "Paris cache applied to Perth");
    check(cache.load(file, map) && cache.count() > 0, "Sculpture LOD missing");
    int8_t level = -1;
    auto coarse = [&](float d) { return city::ReliefLod::coarse(d * d, level); };
    check(!coarse(100) && !coarse(103) && coarse(105) && coarse(99) && coarse(97) && !coarse(96),
          "Relief hysteresis");
    level = -1;
    check(coarse(101) && !coarse(3), "First distant relief and dive");

    unsigned full[2] = {}, low[2] = {}, hits = 0;
    city::IndexCache base, extra;
    std::vector<QuayVertex> data, ref;
    bool stale = false;
    for (auto &page : city::layout(map, true)) {
        if (page.detail != 232)
            continue;
        page.decode(map, data, &order);
        auto original = data;
        ref = data;
        page.pack(map, ref, base);
        page.reliefs = &cache;
        page.pack(map, data, extra);
        check(ref.size() == data.size() &&
                  !std::memcmp(data.data(), ref.data(), ref.size() * sizeof(QuayVertex)),
              "Changed relief vertices");
        check(extra.indices.size() >= base.indices.size() &&
                  std::equal(base.indices.begin(), base.indices.end(), extra.indices.begin()),
              "Changed close-up triangles");
        unsigned cursor = base.indices.size();
        for (auto &part : page.parts) {
            const auto &b = map.blocks.at(part.block);
            unsigned i = b.lo.x > 2000;
            full[i] += part.vertices.count / 3;
            auto [first, n] = part.distant;
            if (!n) {
                low[i] += part.vertices.count / 3;
                continue;
            }
            low[i] += n / 3;
            ++hits;
            check(n % 3 == 0 && n < part.vertices.count && first == cursor &&
                      first + n <= extra.indices.size(),
                  "Coarse stream bounds");
            cursor += n;
            auto originalPart = std::span(base.indices).subspan(part.vertices.first, part.vertices.count);
            auto lowerPart = std::span(extra.indices).subspan(first, n);
            std::vector<bool> allowed(data.size());
            for (auto k : originalPart)
                allowed[k] = true;
            for (auto k : lowerPart)
                check(k < data.size() && allowed[k], "Foreign relief vertex");
            // Position seams share an edge even if normals or UVs differ.
            // Signed interior edges cancel. Keep every geometric edge at the boundary.
            using Position = std::array<float, 3>;
            std::map<std::pair<Position, Position>, int> edges;
            auto point = [&](uint16_t k) {
                auto p = data[k].p;
                return Position{p.x, p.y, p.z};
            };
            auto add = [&](std::span<uint16_t> indices, int sign) {
                for (size_t j = 0; j < indices.size(); j += 3)
                    for (unsigned t = 0; t < 3; ++t) {
                        auto a = point(indices[j + t]), b = point(indices[j + (t + 1) % 3]);
                        if (a != b)
                            edges[std::minmax(a, b)] += a < b ? sign : -sign;
                    }
            };
            add(originalPart, 1);
            add(lowerPart, -1);
            for (auto &edge : edges)
                check(edge.second == 0, "Changed sculpture boundary");
            if (!stale) {
                // A changed colour must invalidate this part even with the same positions.
                auto probe = page;
                auto changed = original;
                changed[part.vertices.first].rgb[0] ^= 1;
                city::IndexCache temp;
                probe.pack(map, changed, temp);
                for (auto &p : probe.parts)
                    if (p.block == part.block)
                        check(!p.distant.count, "Stale sculpture indices");
                stale = true;
            }
        }
        check(cursor == extra.indices.size(), "Unused relief indices");
    }
    check(stale && hits == cache.count(), "Lost IKL2 entries");
    for (int i = 0; i < 2; ++i) {
        check(full[i] > 0 && low[i] * 2 + 100 >= full[i] && low[i] * 10 < full[i] * 7,
              "Unexpected relief reduction");
        std::cout << (i ? "Madeleine" : "Arc") << " triangles " << full[i] << " -> " << low[i] << '\n';
    }
    auto tmp = root / "bad-relief.test";
    fs::copy_file(file, tmp, fs::copy_options::overwrite_existing);
    {
        std::fstream f(tmp, std::ios::in | std::ios::out | std::ios::binary);
        f.seekg(-1, std::ios::end);
        auto byte = f.get();
        f.seekp(-1, std::ios::end);
        f.put(char(byte ^ 1));
    }
    check(!cache.load(tmp, map) && !cache.count(), "Corrupt relief accepted");
    fs::resize_file(tmp, fs::file_size(file) - 1);
    check(!cache.load(tmp, map) && !cache.count(), "Truncated relief accepted");
    fs::remove(tmp);
}

int main(int argc, char **argv) {
    check(argc == 2, "GPU data directory required");
    gallery(argv[1]);
    photos(argv[1]);
    geometry(argv[1]);
    sculptures(argv[1]);
}
