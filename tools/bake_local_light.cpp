// CPU build step. The game loads only the resulting optional IKZ1 files.
#include "arcade_light.hpp"
#include "alpine.hpp"
#include "shore.hpp"
#include "storefront_render.hpp"
#include <charconv>
#include <string_view>

using namespace ik;
namespace local = ik::gpu::local;
namespace bake = local::bake;

namespace {
struct Region {
    bake::ArcadeLights lights;
    F origin;
    Bounds bounds;
    std::vector<bake::Triangle> triangles;

    explicit Region(const local::Volume &v) : origin(v.center) {
        for (auto x : {0u, v.nx - 1})
            for (auto z : {0u, v.nz - 1})
                for (auto y : {0u, v.ny - 1})
                    bounds.add(v.point(x, y, z));
        // Two segments of at most 'reach' each.
        bounds.lo -= 2.f * bake::reach + 1.f;
        bounds.hi += 2.f * bake::reach + 1.f;
    }

    void add(F a, F b, F c, F albedo) {
        Bounds box{glm::min(glm::min(a, b), c), glm::max(glm::max(a, b), c)};
        if (box.hi.y >= 0.f && bounds.overlaps(box))
            triangles.push_back({a - origin, b - origin, c - origin, glm::clamp(albedo, F(0.f), F(.79f))});
    }

    void city(const Perth &map) {
        auto collect = [&](std::span<const QuayVertex> data, bool arcade = false) {
            for (size_t j = 0; j + 2 < data.size(); j += 3) {
                const auto *v = data.data() + j;
                // No leaves, emission, transparent roofs, pool surfaces or spray.
                unsigned mat = v->id & 63;
                if (arcade && (mat == 14 || (mat == 24 && v->params == 242)))
                    lights.add(v[0].p - origin, v[1].p - origin, v[2].p - origin,
                               F(v->rgb[0], v->rgb[1], v->rgb[2]) / 255.f, mat == 24);
                if (mat == 6 || mat == 7 || mat == 14 || mat == 24 || mat == 25 || mat == 29 || mat == 30)
                    continue;
                F tint = F(v->rgb[0], v->rgb[1], v->rgb[2]) / 255.f;
                add(v[0].p, v[1].p, v[2].p, tint * tint);
            }
        };
        for (const auto &s : map.cells)
            if (bounds.overlaps(s))
                collect({map.vertices.data() + s.first, s.levels.back()});

        // Include layer 2: it contains the actual Rivoli shop thresholds.
        // Load repaired gallery geometry, never moving traffic or tree instances.
        for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
            const auto &b = map.metro.blocks[i];
            if (b.layer <= 2 && bounds.overlaps(b))
                collect(map.metro.load(i), Metro::arcade(b));
        }
        std::vector<QuayVertex> vertices;
        storefront::Groups shops;
        storefront::paint(vertices, shops, map.metro.paris);
        collect(vertices);
    }

    void lake() {
        auto collect = [&](const Mesh &mesh, bool ground = false) {
            for (size_t i = 0; i < mesh.idx.size(); i += 3) {
                const auto &a = mesh.v[mesh.idx[i]];
                if (a.mat == 9) // chalet lamps
                    continue;
                F albedo = a.c * a.c;
                if (ground)
                    albedo = glm::mix(F(.14, .25, .085), F(.36, .34, .31),
                                      std::clamp(1.3f - a.n.y + a.p.y / 180.f, 0.f, 1.f));
                add(a.p, mesh.v[mesh.idx[i + 1]].p, mesh.v[mesh.idx[i + 2]].p, albedo);
            }
        };
        std::vector<Patch> terrain;
        collect(mountain(alpineDetail, terrain), true);
        collect(outposts());
        collect(course());
    }
};
} // namespace

int main(int argc, char **argv) try {
    unsigned workers = std::clamp(std::thread::hardware_concurrency(), 1u, 6u);
    std::string_view map = argc > 1 ? argv[1] : "";
    unsigned id = map == "paris" ? 1 : map == "perth" ? 2 : map == "alpine" ? 3 : 0;
    if (!id || argc < 3 || argc > 4) {
        std::cerr << "Usage: ikaros_local_light paris|perth|alpine DIRECTORY [threads]\n";
        return 2;
    }
    if (argc == 4) {
        auto end = argv[3] + std::strlen(argv[3]);
        auto [p, ec] = std::from_chars(argv[3], end, workers);
        if (p != end || ec != std::errc{} || workers < 1 || workers > 64)
            throw std::invalid_argument("Expected 1 to 64 workers");
    }
    const auto dir = std::filesystem::path(argv[2]);
    std::filesystem::create_directories(dir);
    for (const auto &v : local::volumes) {
        if (v.map != id)
            continue;
        using clock = std::chrono::steady_clock;
        auto start = clock::now();
        Region area(v);
        if (id == 3)
            area.lake();
        else
            area.city(perthMap(id == 1));
        if (area.triangles.empty())
            throw std::runtime_error("No static geometry in " + std::string(v.name));
        std::cout << v.name << " • " << area.triangles.size() << " triangles, " << v.nx * v.ny * v.nz
                  << " probes, " << workers << " workers" << std::endl;
        bake::Scene scene(area.triangles);
        auto data = bake::integrate(scene, v, workers);
        area.lights.apply(scene, v, data, workers);
        auto file = dir / (std::string(v.name) + ".ikz");
        local::write(file, v, data);
        auto elapsed = std::chrono::duration<double>(clock::now() - start);
        std::cout << file.filename() << " • " << std::filesystem::file_size(file) << " bytes, "
                  << elapsed.count() << " s" << std::endl;
    }
    return 0;
} catch (const std::exception &e) {
    std::cerr << "ikaros_local_light: " << e.what() << '\n';
    return 1;
}
