// CPU-only build step. No graphics device, window or running game required.
#include "gpu/bake.hpp"
#include "alpine.hpp"
#include "shore.hpp"
#include "perth.hpp"

using namespace ik;
namespace gi = ik::gpu::indirect;

static void city(std::array<gi::Grid, 2> &fields, const Perth &map) {
    auto add = [&](std::span<const QuayVertex> data) {
        for (size_t j = 0; j + 2 < data.size(); j += 3) {
            const auto *v = data.data() + j;
            if (v->id == 7 || v->id == 14 || v->id == 30 ||
                (v->id == 24 && (v->params == 241 || v->params == 242 || v->params == 243)))
                continue;
            F tint = F(v->rgb[0], v->rgb[1], v->rgb[2]) / 255.f;
            F albedo = glm::clamp(tint * tint, F(.035f), F(.79f));
            bool ground = v->id == 5 || v->id == 31 || v->id == 36 || v->id == 41;
            for (auto &field : fields)
                field.triangle(v[0].p, v[1].p, v[2].p, albedo, ground);
        }
    };
    for (const auto &s : map.cells)
        add({map.vertices.data() + s.first, s.levels.back()});
    const auto &metro = map.metro;
    for (unsigned i = 0; i < metro.blocks.size(); ++i) {
        const auto &b = metro.blocks[i];
        if (b.layer == 3) {
            for (auto &t : metro.treeInstances(i)) {
                if (t.scale > 0)
                    for (auto &field : fields)
                        field.crown(t.pos, t.scale * 7.f, t.scale * 2.25f);
            }
        } else if (b.layer <= 1) {
            add(metro.load(i));
        }
    }
}

static void alpineMap(std::array<gi::Grid, 2> &fields) {
    auto add = [&](const Mesh &mesh, bool ground) {
        for (size_t i = 0; i < mesh.idx.size(); i += 3) {
            const auto &a = mesh.v[mesh.idx[i]];
            const auto &b = mesh.v[mesh.idx[i + 1]];
            const auto &c = mesh.v[mesh.idx[i + 2]];
            F albedo = a.c * a.c;
            if (ground) {
                albedo = glm::mix(F(.14, .25, .085), F(.36, .34, .31),
                                  std::clamp(1.3f - a.n.y + a.p.y / 180.f, 0.f, 1.f));
                if (a.p.y > 170.f)
                    albedo = F(.69, .76, .83);
            }
            for (auto &field : fields)
                field.triangle(a.p, b.p, c.p, albedo, ground);
        }
    };
    std::vector<Patch> terrain;
    add(mountain(alpineDetail, terrain), true);
    add(outposts(), false);
    for (auto &tree : trees())
        for (auto &field : fields)
            field.crown(tree.p, tree.h, tree.r);
}

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    const auto dir = std::filesystem::path(argv[2]);
    for (auto d : {gi::paris, gi::perth, gi::lake}) {
        if (std::string_view(argv[1]) != d.name)
            continue;
        std::array<gi::Grid, 2> fields{{{d.center, d.inner}, {d.center, d.outer}}};
        if (d.id == gi::lake.id)
            alpineMap(fields);
        else
            city(fields, perthMap(d.id == gi::paris.id));
        std::vector<uint8_t> rgb(2 * gi::plane);
        auto workers = std::clamp(std::thread::hardware_concurrency(), 1u, 6u);
        for (size_t i = 0; i < fields.size(); ++i)
            fields[i].integrate(rgb.data() + i * gi::plane, d.heightStep, workers);
        auto path = dir / (std::string(d.name) + ".ikb");
        auto temp = path.string() + ".tmp";
        std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(temp.c_str(), "wb5"), gzclose);
        auto h = gi::header(d);
        if (!f || gzwrite(f.get(), h.data(), sizeof h) != int(sizeof h) ||
            gzwrite(f.get(), rgb.data(), rgb.size()) != int(rgb.size()) || gzclose(f.release()) != Z_OK ||
            gi::read(temp, d) != rgb)
            throw std::runtime_error("Écriture de l’éclairage impossible");
        std::filesystem::rename(temp, path);
        std::cout << "Baked " << path.filename() << " • " << std::filesystem::file_size(path) << " bytes\n";
        return 0;
    }
    return 2;
}
