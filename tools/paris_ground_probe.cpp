// CPU companion of paris_ground_check.py. Use the actual IKS3 loader and
// collision ray, restricted to ground blocks. Bridges, roofs and traffic
// are deliberately excluded so they cannot conceal defects in the terrain.
#include "perth.hpp"
#include <algorithm>
#include <limits>
#include <vector>

using namespace ik;

struct Sample {
    double x, z;
};
static_assert(sizeof(Sample) == 16);

int main(int argc, char **argv) try {
    if (argc != 2)
        throw std::runtime_error("Expected a path to metro.iks");
    // Input consists of a native uint32 count and sorted X,Z double pairs.
    // Send loader diagnostics to stderr; stdout carries one double per ray.
    auto *output = std::cout.rdbuf(std::cerr.rdbuf());
    Metro map(argv[1]);
    std::cout.rdbuf(output);
    if (!map.paris)
        throw std::runtime_error("Expected a Paris IKS3 map");
    uint32_t count;
    if (!std::cin.read(reinterpret_cast<char *>(&count), sizeof(count)) || !count || count > 10000000)
        throw std::runtime_error("Invalid ground query count");
    std::vector<Sample> samples(count);
    if (!std::cin.read(reinterpret_cast<char *>(samples.data()), count * sizeof(Sample)))
        throw std::runtime_error("Incomplete ground queries");
    for (size_t i = 0; i < samples.size(); ++i)
        if (!std::isfinite(samples[i].x) || !std::isfinite(samples[i].z) ||
            (i && samples[i].x < samples[i - 1].x))
            throw std::runtime_error("Invalid or unsorted ground queries");

    // Intersect the actual block bounds, including shared edges. A block's
    // BVH is needed only until all the samples in that block have been hit.
    std::vector<double> heights(count, -std::numeric_limits<double>::infinity());
    for (unsigned i = 0; i < map.blocks.size(); ++i) {
        const auto &block = map.blocks[i];
        if (block.layer != 0)
            continue;
        auto first = std::lower_bound(samples.begin(), samples.end(), block.lo.x,
                                      [](Sample s, double x) { return s.x < x; });
        CollisionMesh mesh;
        for (auto p = first; p != samples.end() && p->x <= block.hi.x; ++p) {
            if (p->z < block.lo.z || p->z > block.hi.z)
                continue;
            if (mesh.vertices.empty()) {
                mesh.vertices = map.load(i);
                mesh.buildIndex();
            }
            Surface hit;
            mesh.lower({p->x, 500., p->z}, heights[p - samples.begin()], hit);
        }
    }
    if (!std::cout.write(reinterpret_cast<const char *>(heights.data()), count * sizeof(double)))
        throw std::runtime_error("Incomplete ground results");
    return 0;
} catch (const std::exception &error) {
    std::cerr << "Ground probe: " << error.what() << '\n';
    return 1;
}
