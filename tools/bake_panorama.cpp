// Static background from the actual Paris terrain and the finished roof
// meshes. No ray cast, topography decoding or collision work during flight.
#include "sim.hpp"
#include "paris_horizon.hpp"
#include <iostream>
#include <map>
#include <set>
#include <sstream>
using namespace ik;
using panorama::Point;
namespace {
constexpr int xmin = -2048, zmin = -4096, width = 10240, height = 8192, pitchMetres = 2,
              nx = width / pitchMetres, nz = height / pitchMetres, cell = 32, sub = 8;
struct Pixel {
    int16_t ground = -32000, roof = -32000;
    uint8_t rgb[3] = {110, 120, 112};
};
std::vector<Pixel> grid(nx *nz);
struct Site {
    std::string name;
    double x, z, r;
};
std::vector<Site> sites;
std::set<std::pair<int, int>> detailed;
void readPlaces(const char *path) {
    std::ifstream in(path);
    std::string line;
    std::getline(in, line);
    std::set<std::string> seen;
    while (std::getline(in, line)) {
        std::istringstream s(line);
        Site p{};
        char c;
        if (!std::getline(s, p.name, ';') || !(s >> p.x >> c) || c != ';' || !(s >> p.z >> c) || c != ';' ||
            !(s >> p.r >> c) || c != ';' || !seen.insert(p.name).second || !(p.r >= 30 && p.r <= 90) ||
            !(parisBoundary({p.x, 0, p.z}).gap >= 0))
            throw std::runtime_error("Repère urbain invalide");
        sites.push_back(p);
        for (int i = -4; i <= 4; ++i)
            for (int j = -4; j <= 4; ++j) {
                int x = int(floor(p.x / cell) + i) * cell, z = int(floor(p.z / cell) + j) * cell;
                double dx = std::max(0., std::abs(p.x - x - cell * .5) - cell * .5);
                double dz = std::max(0., std::abs(p.z - z - cell * .5) - cell * .5);
                if (dx * dx + dz * dz <= p.r * p.r)
                    detailed.emplace(x, z);
            }
    }
    if (sites.size() != 200)
        throw std::runtime_error("200 repères attendus");
}
// Sample triangle interiors, not vertex density. Sparse terrain triangles
// and very finely tessellated zinc roofs then receive the same area weight.
void paint(const QuayVertex *v, bool buildings) {
    const F a = v[0].p, b = v[1].p, c = v[2].p, u = b - a, w = c - a;
    const float den = u.x * w.z - u.z * w.x;
    if (std::abs(den) < .002f)
        return;
    F lo = glm::min(a, glm::min(b, c)), hi = glm::max(a, glm::max(b, c));
    const int left = std::max(0, int(ceil((lo.x - xmin - 1) / pitchMetres))),
              right = std::min(nx - 1, int(floor((hi.x - xmin - 1) / pitchMetres))),
              top = std::max(0, int(ceil((lo.z - zmin - 1) / pitchMetres))),
              bottom = std::min(nz - 1, int(floor((hi.z - zmin - 1) / pitchMetres)));
    for (int j = top; j <= bottom; ++j)
        for (int i = left; i <= right; ++i) {
            float x = xmin + 1 + pitchMetres * i - a.x, z = zmin + 1 + pitchMetres * j - a.z;
            float f = (x * w.z - z * w.x) / den, g = (u.x * z - u.z * x) / den;
            if (f < -.00001f || g < -.00001f || f + g > 1.00001f)
                continue;
            float h = a.y + f * u.y + g * w.y;
            if (!(h >= -20 && h <= 400))
                continue;
            auto &p = grid[j * nx + i];
            auto &y = buildings ? p.roof : p.ground;
            int mm = int(std::lround(10 * h));
            if (mm <= y)
                continue;
            y = int16_t(mm);
            if (buildings || p.roof == -32000)
                for (int k = 0; k < 3; ++k)
                    p.rgb[k] = v->rgb[k];
        }
}
const Pixel *find(int x, int z) {
    if (x < xmin || x >= xmin + width || z < zmin || z >= zmin + height)
        return nullptr;
    auto &p = grid[((z - zmin) / pitchMetres) * nx + (x - xmin) / pitchMetres];
    return p.ground == -32000 && p.roof == -32000 ? nullptr : &p;
}
struct Sample {
    int ground = 0, ng = 0, high = 0, count = 0, peak = -32000;
    int rgb[3] = {};
    void add(const Pixel &p) {
        if (p.ground != -32000) {
            ground += p.ground;
            ++ng;
        }
        auto top = std::max(p.ground, p.roof);
        high += top;
        peak = std::max(peak, int(top));
        for (int c = 0; c < 3; ++c)
            rgb[c] += p.rgb[c];
        ++count;
    }
};
using Key = std::pair<int, int>;
bool refined(int x, int z) {
    return detailed.contains({x, z});
}
// Compute one value per shared grid coordinate, including tile borders.
// Pin fine edge samples to the coarse line at transitions to avoid cracks.
Point sample(int x, int z) {
    bool fine = refined(x, z) || refined(x - cell, z) || refined(x, z - cell) || refined(x - cell, z - cell);
    if (x % cell || z % cell)
        fine = true;
    int r = fine ? 4 : 14;
    Sample s;
    for (int j = z - r; j < z + r; j += pitchMetres)
        for (int i = x - r; i < x + r; i += pitchMetres)
            if (auto p = find(i, j))
                s.add(*p);
    Point v{int16_t(x), int16_t(z), -32000, {0, 0, 0}, 0};
    if (!s.ng)
        return v;
    // Never interpolate a rooftop into the ground. The individual blocks
    // are a separate mesh. Blend just their shadows into the distant base.
    int y = s.ground / s.ng - 4;
    v.decimetres = int16_t(y);
    for (int i = 0; i < 3; ++i)
        v.rgb[i] = uint8_t((s.rgb[i] / s.count) * (s.high / s.count > y + 40 ? .65f : .89f));
    v.lift = 5;
    return v;
}
Point stitch(int x, int z) {
    int u = (x - xmin) % cell, v = (z - zmin) % cell;
    bool a = u && !v && (!refined(x - u, z - cell) || !refined(x - u, z));
    bool b = v && !u && (!refined(x - cell, z - v) || !refined(x, z - v));
    if (!a && !b)
        return sample(x, z);
    Point l = sample(x - u, z - v), r = sample(x - u + (a ? cell : 0), z - v + (b ? cell : 0));
    if (l.decimetres == -32000 || r.decimetres == -32000)
        return sample(x, z);
    auto lerp = [&](int i, int j) { return (i * (cell - u - v) + j * (u + v)) / cell; };
    Point p{
        int16_t(x), int16_t(z), int16_t(lerp(l.decimetres, r.decimetres)), {}, uint8_t(lerp(l.lift, r.lift))};
    for (int c = 0; c < 3; ++c)
        p.rgb[c] = uint8_t(lerp(l.rgb[c], r.rgb[c]));
    return p;
}
struct Packed {
    std::vector<Point> nodes;
    std::vector<uint16_t> ids;
    void bake(int x0, int z0) {
        std::map<Key, uint16_t> lookup;
        auto node = [&](int x, int z) {
            auto [it, added] = lookup.try_emplace({x, z}, uint16_t(nodes.size()));
            if (added) {
                auto p = stitch(x, z);
                if (p.decimetres != -32000)
                    nodes.push_back(p);
                else
                    it->second = 0xffff;
            }
            return it->second;
        };
        auto tri = [&](uint16_t a, uint16_t b, uint16_t c) {
            if (a != 0xffff && b != 0xffff && c != 0xffff)
                ids.insert(ids.end(), {a, b, c});
        };
        for (int z = z0; z < z0 + 256; z += cell)
            for (int x = x0; x < x0 + 256; x += cell) {
                int d = refined(x, z) ? sub : cell;
                for (int j = z; j < z + cell; j += d)
                    for (int i = x; i < x + cell; i += d) {
                        auto a = node(i, j), b = node(i, j + d), c = node(i + d, j + d), e = node(i + d, j);
                        if (((i + j) / d) % 2) {
                            tri(a, b, c);
                            tri(a, c, e);
                        } else {
                            tri(a, b, e);
                            tri(b, c, e);
                        }
                    }
            }
    }
};
void save(const char *file) {
    std::vector<Packed> tiles;
    for (int z = zmin; z < zmin + height; z += 256)
        for (int x = xmin; x < xmin + width; x += 256) {
            Packed tile;
            tile.bake(x, z);
            if (!tile.ids.empty())
                tiles.push_back(std::move(tile));
        }
    std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(file, "wb9"), gzclose);
    auto write = [&](const void *p, unsigned n) {
        if (!f || gzwrite(f.get(), p, n) != int(n))
            throw std::runtime_error("Écriture du panorama");
    };
    write("IKV1", 4);
    uint32_t count = uint32_t(tiles.size());
    write(&count, 4);
    for (auto &t : tiles) {
        uint32_t nv = uint32_t(t.nodes.size()), ni = uint32_t(t.ids.size());
        write(&nv, 4);
        write(&ni, 4);
        write(t.nodes.data(), nv * sizeof(Point));
        write(t.ids.data(), ni * sizeof(uint16_t));
    }
    if (gzclose(f.release()) != Z_OK)
        throw std::runtime_error("Fermeture du panorama");
}
} // namespace
int main(int argc, char **argv) try {
    if (argc != 4 && argc != 5)
        throw std::runtime_error("ikaros_panorama tools/paris-200.csv horizon.ikv controle.csv [sol.dm]");
    readPlaces(argv[1]);
    const auto &m = perthMap(true).metro;
    for (unsigned layer : {0u, 1u})
        for (unsigned i = 0; i < m.blocks.size(); ++i) {
            const auto &b = m.blocks[i];
            if (b.layer != layer || b.lo.x > xmin + width)
                continue;
            auto v = m.load(i);
            for (size_t j = 0; j + 2 < v.size(); j += 3)
                paint(&v[j], layer == 1);
        }
    std::ofstream out(argv[3]);
    out << "id;echantillons_2m;sol_m;moyenne_m;haut_m;resident_sommets;resident_haut_m\n";
    for (auto &p : sites) {
        Sample s;
        const int radius = int(p.r);
        for (int j = -radius; j <= radius; j += pitchMetres)
            for (int i = -radius; i <= radius; i += pitchMetres)
                if (i * i + j * j <= radius * radius)
                    if (auto v = find(int(floor(p.x)) + i, int(floor(p.z)) + j))
                        s.add(*v);
        // A bridge over the open river can have no terrain samples at all.
        // Count its resident geometry separately, never fill in the water.
        const auto &map = perthMap(true);
        unsigned resident = 0;
        float summit = -1.e3f;
        for (const auto &sector : map.cells) {
            if (sector.lo.x > p.x + p.r || sector.hi.x < p.x - p.r || sector.lo.z > p.z + p.r ||
                sector.hi.z < p.z - p.r)
                continue;
            for (const auto &v : std::span(map.vertices.data() + sector.first, sector.levels[1]))
                if (sq(v.p.x - p.x) + sq(v.p.z - p.z) <= p.r * p.r) {
                    ++resident;
                    summit = std::max(summit, v.p.y);
                }
        }
        if (!s.count && !resident)
            throw std::runtime_error("Zone absente " + p.name);
        out << p.name << ';' << s.count << ';';
        if (s.ng)
            out << .1 * s.ground / s.ng;
        out << ';';
        if (s.count)
            out << .1 * s.high / s.count << ';' << .1 * s.peak;
        else
            out << ';';
        out << ';' << resident << ';';
        if (resident)
            out << summit;
        out << '\n';
    }
    out.close();
    if (!out)
        throw std::runtime_error("Écriture du rapport");
    save(argv[2]);
    if (argc == 5) {
        std::ofstream heights(argv[4], std::ios::binary);
        std::vector<int16_t> ground;
        ground.reserve(grid.size());
        for (auto &p : grid)
            ground.push_back(p.ground);
        heights.write(reinterpret_cast<const char *>(ground.data()), ground.size() * sizeof(int16_t));
        if (!heights)
            throw std::runtime_error("Écriture du sol mesuré");
    }
    auto mesh = panorama::load(argv[2]);
    std::cout << sites.size() << " sites, " << detailed.size() << " cellules affinées, " << mesh.tiles.size()
              << " tuiles, " << mesh.vertices.size() << " sommets, " << mesh.indices.size() / 3
              << " triangles\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
