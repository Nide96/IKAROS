#include "gpu/trees.hpp"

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

static size_t verifyResident(const std::vector<QuayVertex> &source) {
    auto vertices = source;
    const auto indices = IndexCache::resident(vertices);
    check(indices.size() == source.size(), "Resident index count");
    for (size_t i = 0; i < source.size(); ++i)
        check(!std::memcmp(&vertices.at(indices[i]), &source[i], sizeof(QuayVertex)),
              "Resident material seam or triangle order changed");
    return vertices.size();
}

static void checkSlices() {
    using namespace gpu::city;
    constexpr unsigned size = ResidentSlices::stride;
    // Clip a span that starts and ends inside a slice, like a bridge's
    // solid prefix. Include a crossing triangle with no vertex on screen.
    std::vector<QuayVertex> mesh(size * 6 + 6);
    for (unsigned i = 0; i < mesh.size(); ++i) {
        auto &v = mesh[i];
        v.p = F(0.f, .5f, .5f);
        switch (i / size) {
        case 1: v.p.x = 2.f; break;
        case 2: v.p.x = i % 3 ? 2.f : -2.f; break;
        case 3:
            v.p.y = 3.f;
            v.id = panorama::material;
            v.params = 3; // The vertex shader can lower it into the image.
            break;
        case 4: v.p.y = -.75f; break;
        case 5: v.p.x = 1.01f; break; // Keep a conservative edge margin.
        }
    }
    ResidentSlices slices;
    slices.build(mesh);
    gpu::DistantWater mask;
    mask.horizon = glm::vec4(0, 1, 0, 0);
    const Range range{3, 6 * size};
    for (const View &view : {View(M(1), F(0), false, false), View(M(1), F(0), true, false),
                             View(M(1), F(0), false, true)}) {
        std::vector<bool> emitted(mesh.size());
        unsigned end = 0;
        slices.visit(range, view, mask, [&](Range part) {
            check(part.first >= end && part.first % 3 == 0 && part.count % 3 == 0, "Split or reordered triangle");
            end = part.first + part.count;
            for (unsigned i = part.first; i < end; ++i)
                emitted.at(i) = true;
        });
        for (unsigned i = 0; i < mesh.size(); ++i) {
            const bool inside = i >= range.first && i < range.first + range.count;
            const bool visible = i / size != 1 && (!view.mirror || i / size != 4);
            check(emitted[i] == (inside && visible), "Wrong resident visibility in colour, reflection or shadow");
        }
    }
}

int main() {
    checkSlices();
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
    verifyResident(twice);
    verifyResident({});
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
    check(verifyResident(page) == 65537, "Truncated resident index");

    // Reuse the same decoder scratch on real Paris and Perth ground tiles.
    for (bool paris : {true, false}) {
        const auto &metro = perthMap(paris).metro;
        const gpu::forest::Forest forest(metro);
        check(verifyResident(forest.vertices) < forest.vertices.size(), "No shared tree vertices");
        auto it = std::find_if(metro.blocks.begin(), metro.blocks.end(),
                               [](const auto &b) { return b.layer == 0 && b.count >= 128; });
        check(it != metro.blocks.end(), "Missing ground tile");
        auto tile = metro.load(unsigned(it - metro.blocks.begin()));
        check(verify(cache, tile, true) < tile.size(), "No ground vertex sharing");
    }
}
