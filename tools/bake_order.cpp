// Build-time only. Retain the game's draw ranges and all corner attributes.
#include "gpu/city.hpp"
#include "gpu/draw_order.hpp"
#include "third_party/meshoptimizer/meshoptimizer.h"
#include <iostream>
#include <unordered_map>

namespace city = ik::gpu::city;
using ik::QuayVertex;
using Indices = std::vector<unsigned>;
struct Stats {
    uint64_t before = 0, after = 0, triangles = 0;
};

// A run ends on a material or tag boundary. Never reorder alpha-tested
// surfaces, triangles with mixed tags or pages with surface conflicts.
static unsigned material(std::span<const QuayVertex> data, size_t i) {
    auto &v = data[i];
    if (v.id == 24 || v.id == 30)
        return ~0u;
    for (unsigned j = 1; j <= 2; ++j)
        if (v.id != data[i + j].id || v.params != data[i + j].params)
            return ~0u;
    return (unsigned(v.id) << 8) | v.params;
}

static void optimize(city::DrawOrder &result, Stats &stats, unsigned block, std::span<const QuayVertex> src,
                     std::span<const uint16_t> indices, Indices &local) {
    if (indices.size() < 3 * 32 || indices.size() > 3 * 65536)
        return;
    unsigned vertices = 0;
    Indices input;
    input.reserve(indices.size());
    for (auto k : indices) {
        if (local[k] == ~0u)
            local[k] = vertices++;
        input.push_back(local[k]);
    }
    for (auto k : indices)
        local[k] = ~0u;
    Indices output = input;
    for (size_t first = 0; first < src.size();) {
        auto mat = material(src, first);
        size_t end = first + 3;
        while (end < src.size() && material(src, end) == mat)
            end += 3;
        if (mat != ~0u && end - first >= 3 * 16)
            meshopt_optimizeVertexCache(output.data() + first, input.data() + first, end - first, vertices);
        first = end;
    }
    if (input == output)
        return;
    auto work = [&](const Indices &a, unsigned cache) {
        return meshopt_analyzeVertexCache(a.data(), a.size(), vertices, cache, 0, 0).vertices_transformed;
    };
    unsigned before = work(input, 32), after = work(output, 32);
    if (100 * after > 95 * before || work(output, 16) > work(input, 16) || work(output, 64) > work(input, 64))
        return;

    // Convert oriented, deduplicated triplets back to original triangle
    // numbers. A duplicate key or a changed winding invalidates the plan.
    auto key = [](const Indices &a, size_t i) {
        return (uint64_t(a[i]) << 32) | (uint64_t(a[i + 1]) << 16) | a[i + 2];
    };
    std::unordered_map<uint64_t, uint16_t> ids;
    for (size_t i = 0; i < input.size(); i += 3)
        if (!ids.emplace(key(input, i), uint16_t(i / 3)).second)
            return;
    std::vector<uint16_t> order;
    order.reserve(ids.size());
    for (size_t i = 0; i < output.size(); i += 3)
        order.push_back(ids.at(key(output, i)));
    result.add(block, src, std::move(order));
    stats.before += before;
    stats.after += after;
    stats.triangles += src.size() / 3;
}

// Bake against the same unreordered source as the CPU study. Resolve
// the result through the IKO1 permutation by matching all 24 vertex bytes.
static void sculptures(const ik::Metro &metro, const city::DrawOrder &order,
                       const std::filesystem::path &file) {
    city::ReliefLod result;
    std::vector<QuayVertex> source, ordered;
    uint64_t before = 0, after = 0;
    for (auto &page : city::layout(metro, true)) {
        if (page.detail != 232)
            continue;
        page.decode(metro, source);
        page.decode(metro, ordered, &order);
        for (auto &p : page.parts) {
            if (!city::ReliefLod::eligible(metro.blocks.at(p.block)) || !p.castsShadow || p.glazed)
                continue;
            const auto [first, n] = p.vertices;
            if (n < 12 || n > 65535)
                continue;
            auto data = std::span(source).subspan(first, n), draw = std::span(ordered).subspan(first, n);
            before += n;
            after += n;
            std::vector<QuayVertex> vertices(data.begin(), data.end());
            city::IndexCache cache;
            cache.pack(vertices);
            if (cache.indices.empty())
                continue;
            Indices input(cache.indices.begin(), cache.indices.end()), output(n);
            const auto nv = vertices.size();
            std::vector<unsigned char> lock(nv);
            std::vector<float> normals(3 * nv);
            for (size_t k = 0; k < nv; ++k)
                for (int j = 0; j < 3; ++j)
                    normals[3 * k + j] = vertices[k].n[j] / 127.f;
            for (unsigned k = 0; k < n; k += 3)
                if (material(data, k) == ~0u)
                    lock[input[k]] = lock[input[k + 1]] = lock[input[k + 2]] = 1;
            float error = 0, w[3] = {.5f, .5f, .5f};
            size_t reduced = meshopt_simplifyWithAttributes(
                output.data(), input.data(), n, &vertices[0].p.x, nv, sizeof(QuayVertex), normals.data(), 12,
                w, 3, lock.data(), (n / 6) * 3, .020f,
                meshopt_SimplifyLockBorder | meshopt_SimplifyErrorAbsolute, &error);
            if (!reduced || reduced >= n || reduced % 3 || !std::isfinite(error) || error > .02001f)
                continue;
            using Key = std::array<uint64_t, 3>;
            std::map<Key, uint16_t> corners;
            for (unsigned i = 0; i < n; ++i)
                corners.try_emplace(std::bit_cast<Key>(draw[i]), uint16_t(i));
            // Reorder only the reduced stream, retaining the triangle winding.
            meshopt_optimizeVertexCache(output.data(), output.data(), reduced, nv);
            std::vector<uint16_t> coarse;
            coarse.reserve(reduced);
            for (size_t i = 0; i < reduced; ++i)
                coarse.push_back(corners.at(std::bit_cast<Key>(vertices.at(output[i]))));
            result.add(p.block, draw, std::move(coarse));
            after -= n - reduced;
        }
    }
    result.save(file);
    city::ReliefLod check;
    if (!check.load(file, metro) || check.count() != result.count())
        throw std::runtime_error("Vérification IKL2 impossible");
    std::cout << "IKL2 • " << result.count() << " blocs • " << before / 3 << " ➝ " << after / 3
              << " triangles\n";
}

int main(int argc, char **argv) try {
    if (argc != 2)
        return 2;
    const auto &metro = ik::perthMap(true).metro;
    city::DrawOrder result;
    Stats stats;
    city::IndexCache cache;
    std::vector<QuayVertex> source, packed;
    for (auto &page : city::layout(metro, true)) {
        if (page.layer != 2)
            continue;
        page.decode(metro, source);
        if (page.audit.conflicts)
            continue;
        packed = source;
        cache.pack(packed);
        if (cache.indices.empty())
            continue;
        Indices local(packed.size(), ~0u);
        for (auto &p : page.parts) {
            if (!p.castsShadow)
                continue;
            auto [first, count] = p.vertices;
            optimize(result, stats, p.block, std::span(source).subspan(first, count),
                     std::span(cache.indices).subspan(first, count), local);
        }
    }
    result.save(argv[1]);
    city::DrawOrder check;
    if (!check.load(argv[1], metro) || check.count() != result.count())
        throw std::runtime_error("Vérification IKO1 impossible");
    sculptures(metro, check, std::filesystem::path(argv[1]).parent_path() / "paris.ikl2");
    std::cout << result.count() << " blocs • " << stats.triangles
              << " triangles • cache simulé 32 : " << stats.before << " -> " << stats.after << '\n';
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
