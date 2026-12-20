// Offline clearance for ground-level traffic. Each IKS1 or IKS3 block is decoded at
// most once. The sample order is retained in the output, including rejects.
#include "perth.hpp"
#include <span>

using namespace ik;

namespace {
constexpr double rejected = -std::numeric_limits<double>::infinity();
double radius = 1.10, bottom = .27, top = 2.12;
struct Sample {
    double x, z;
};
static_assert(sizeof(Sample) == 16);

// Exact triangle vs axis-aligned vehicle box. The three box axes have
// already been checked by the sample search. Test the triangle normal and
// the nine edge cross products, including degenerate faces and tangencies.
bool intersects(V a, V b, V c) {
    const V half(radius, (top - bottom) * .5, radius);
    auto separates = [&](V axis) {
        double extent = glm::dot(half, glm::abs(axis));
        double x = glm::dot(a, axis), y = glm::dot(b, axis), z = glm::dot(c, axis);
        return min(x, min(y, z)) > extent || max(x, max(y, z)) < -extent;
    };
    if (separates(glm::cross(b - a, c - a)))
        return false;
    for (V e : {b - a, c - b, a - c})
        if (separates({0., e.z, -e.y}) || separates({-e.z, 0., e.x}) || separates({e.y, -e.x, 0.}))
            return false;
    return true;
}

class Probe {
    std::vector<Sample> samples;
    std::vector<double> heights;
    std::vector<uint32_t> candidates;
    double lowest{}, highest{};

    template <class Visit> void query(const Bounds &b, double margin, Visit visit) const {
        auto first = std::lower_bound(samples.begin(), samples.end(), b.lo.x - margin,
                                      [](Sample s, double x) { return s.x < x; });
        for (auto p = first; p != samples.end() && p->x <= b.hi.x + margin; ++p)
            if (p->z >= b.lo.z - margin && p->z <= b.hi.z + margin)
                visit(uint32_t(p - samples.begin()));
    }

    bool select(const Bounds &b) {
        candidates.clear();
        lowest = std::numeric_limits<double>::infinity();
        highest = rejected;
        query(b, radius, [&](uint32_t i) {
            double h = heights[i];
            if (h <= 0. || h + bottom > b.hi.y)
                return;
            candidates.push_back(i);
            lowest = min(lowest, h + bottom);
            highest = max(highest, h + top);
        });
        return !candidates.empty();
    }

    void face(V a, V b, V c, bool roof) {
        V lo = glm::min(a, glm::min(b, c)), hi = glm::max(a, glm::max(b, c));
        if (hi.y < lowest || (!roof && lo.y > highest))
            return;
        auto first = std::lower_bound(candidates.begin(), candidates.end(), lo.x - radius,
                                      [&](uint32_t i, double x) { return samples[i].x < x; });
        for (auto p = first; p != candidates.end(); ++p) {
            auto [x, z] = samples[*p];
            if (x > hi.x + radius)
                break;
            auto &h = heights[*p];
            if (h == rejected || h + bottom > hi.y || z < lo.z - radius || z > hi.z + radius)
                continue;
            V centre(x, h + .5 * (bottom + top), z);
            if (h + top >= lo.y && intersects(a - centre, b - centre, c - centre)) {
                h = rejected;
                continue;
            }
            // A sample well inside a building can miss all four walls.
            // Test actual roof triangles, preserving holes in courtyards.
            // Never project a bridge deck or monument over an open passage.
            if (roof) {
                auto side = [&](V u, V v) { return (v.x - u.x) * (z - u.z) - (v.z - u.z) * (x - u.x); };
                double ab = side(a, b), bc = side(b, c), ca = side(c, a);
                if (abs(ab + bc + ca) > 1.e-10 &&
                    ((ab >= 0 && bc >= 0 && ca >= 0) || (ab <= 0 && bc <= 0 && ca <= 0)))
                    h = rejected;
            }
        }
    }

    void obstacles(std::span<const QuayVertex> data, bool buildings, bool perth) {
        for (size_t i = 0; i + 2 < data.size(); i += 3) {
            unsigned id = data[i].id;
            if ((perth && id == 5) || id == 30)
                continue; // Skip Perth terrain and non-solid fountain spray.
            face(data[i].p, data[i + 1].p, data[i + 2].p,
                 buildings && ((perth && id == 4) || id == 10 || id == 16 || id == 22));
        }
    }

    void trunks(const Metro &map, unsigned block) {
        // Match the loader's transformation but skip all the canopy faces.
        for (const auto &t : map.treeInstances(block)) {
            const auto &model = map.treeModels()[int(t.model) - 5];
            const float c = cosf(t.angle), s = sinf(t.angle);
            auto world = [&](F p) { return t.pos + t.scale * F(c * p.x + s * p.z, p.y, c * p.z - s * p.x); };
            for (size_t i = 0; i + 2 < model.size(); i += 3)
                if (model[i].id == 0)
                    face(world(model[i].p), world(model[i + 1].p), world(model[i + 2].p), false);
        }
    }

  public:
    void read() {
        uint32_t count;
        if (!std::cin.read(reinterpret_cast<char *>(&count), sizeof count) || !count || count > 10000000)
            throw std::runtime_error("Invalid query count");
        samples.resize(count);
        if (!std::cin.read(reinterpret_cast<char *>(samples.data()), count * sizeof(Sample)))
            throw std::runtime_error("Incomplete traffic queries");
        for (size_t i = 0; i < samples.size(); ++i)
            if (!std::isfinite(samples[i].x) || !std::isfinite(samples[i].z) ||
                (i && samples[i].x < samples[i - 1].x))
                throw std::runtime_error("Invalid or unsorted traffic queries");
        heights.assign(count, rejected);
    }

    void run(const Perth &city) {
        const auto &map = city.metro;
        // The Australian archive stores the inner 4550 m of terrain in IKP1.
        if (!map.paris) {
            CollisionMesh core;
            for (const auto &cell : city.cells)
                if (cell.surface)
                    core.vertices.insert(core.vertices.end(), city.vertices.begin() + cell.first,
                                         city.vertices.begin() + cell.first + cell.levels.back());
            core.buildIndex();
            for (size_t j = 0; j < samples.size(); ++j) {
                Surface hit;
                core.lower({samples[j].x, 500., samples[j].z}, heights[j], hit);
            }
        }
        for (unsigned i = 0; i < map.blocks.size(); ++i) {
            const auto &b = map.blocks[i];
            if (b.layer)
                continue;
            CollisionMesh mesh;
            query(b, 0., [&](uint32_t j) {
                if (mesh.vertices.empty()) {
                    mesh.vertices = map.load(i);
                    mesh.buildIndex();
                }
                Surface hit;
                mesh.lower({samples[j].x, 500., samples[j].z}, heights[j], hit);
            });
        }
        // Never put a road vehicle on the submerged part of the embankment.
        for (auto &h : heights)
            if (h <= 0.)
                h = rejected;
        for (const auto &cell : city.cells)
            if ((map.paris || !cell.surface) && select(cell))
                obstacles(std::span(city.vertices).subspan(cell.first, cell.levels.back()), !map.paris,
                          !map.paris);
        for (unsigned i = 0; i < map.blocks.size(); ++i) {
            const auto &b = map.blocks[i];
            if (!b.layer || !select(b))
                continue;
            if (b.layer == 3)
                trunks(map, i);
            else
                obstacles(map.load(i), b.layer == 1, !map.paris);
        }
        if (!std::cout.write(reinterpret_cast<const char *>(heights.data()), heights.size() * sizeof(double)))
            throw std::runtime_error("Incomplete traffic results");
    }
};
} // namespace

int main(int argc, char **argv) try {
    if ((argc != 2 && argc != 3) || std::filesystem::path(argv[1]).filename() != "metro.iks")
        throw std::runtime_error("Expected metro.iks [--perth | --perth-walk]");
    const bool perth = argc == 3;
    if (perth && std::string(argv[2]) == "--perth-walk") {
        radius = .72;
        top = 2.45;
        bottom = .12;
    } else if (perth && std::string(argv[2]) != "--perth")
        throw std::runtime_error("Unknown probe option");
    Probe probe;
    probe.read();
    auto *output = std::cout.rdbuf(std::cerr.rdbuf());
    auto path = std::filesystem::absolute(argv[1]).parent_path() / (perth ? "quay.ikp" : "seine.ikp");
    Perth city(path.c_str());
    std::cout.rdbuf(output);
    if (city.metro.paris == perth)
        throw std::runtime_error("Unexpected city archive");
    probe.run(city);
    return 0;
} catch (const std::exception &error) {
    std::cerr << "Traffic probe: " << error.what() << '\n';
    return 1;
}
