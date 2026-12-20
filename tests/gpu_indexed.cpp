#include "gpu/indexed.hpp"

using namespace ik;
using gpu::city::IndexCache;

static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}

static size_t verify(IndexCache &cache, const std::vector<QuayVertex> &source, bool indexed) {
    auto vertices = source;
    cache.pack(vertices);
    check(cache.indices.empty() != indexed, "Unexpected page format");
    check((indexed ? cache.indices.size() : vertices.size()) == source.size(), "Page length");
    for (size_t i = 0; i < source.size(); ++i) {
        const auto &v = vertices.at(indexed ? cache.indices[i] : i);
        check(!std::memcmp(&v, &source[i], sizeof v), "Vertex attributes or triangle order changed");
    }
    return vertices.size();
}

int main() {
    IndexCache cache;
    QuayVertex q{};
    std::vector<QuayVertex> variants(6, q);
    variants[1].n[1] = -1;
    variants[2].id = 5;
    variants[3].rgb[2] = 4;
    variants[4].params = 19;
    variants[5].uv[1] = 1;
    auto twice = variants;
    twice.insert(twice.end(), variants.begin(), variants.end());
    check(verify(cache, twice, true) == variants.size(), "Merged a material seam");
    verify(cache, {}, false);
    verify(cache, variants, false);

    // Test the final representable index, then overflow with the last new
    // vertex after many in-place writes. The fallback must restore all bytes.
    std::vector<QuayVertex> page;
    for (int i = 0; i < 65536; ++i) {
        q.p.x = float(i);
        page.push_back(q);
        if (i % 4 == 0)
            page.push_back(q);
    }
    check(verify(cache, page, true) == 65536, "Last uint16 index");
    q.p.x += 1.f;
    page.push_back(q);
    verify(cache, page, false);

    // Reuse the same decoder scratch on real Paris and Perth ground tiles.
    for (bool paris : {true, false}) {
        const auto &metro = perthMap(paris).metro;
        auto it = std::find_if(metro.blocks.begin(), metro.blocks.end(),
                               [](const auto &b) { return b.layer == 0 && b.count >= 128; });
        check(it != metro.blocks.end(), "Missing ground tile");
        auto tile = metro.load(unsigned(it - metro.blocks.begin()));
        check(verify(cache, tile, true) < tile.size(), "No ground vertex sharing");
    }
}
