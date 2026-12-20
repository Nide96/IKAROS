// Rebuild the holiday inventory from the installed Paris collision meshes.
// Run from the repository root. No network, window or GPU required.
#include "perth.hpp"
#include "paris_illuminations.hpp"
#include <map>

using namespace ik;
using namespace ik::festival;

static bool surveyed(const Perth &city, F a, F b) {
    V start(a), end(b);
    // 0.62 m parabola + 1.04 m pendants, with room for tall vehicles.
    // Probe the lower envelope, including the swept volume of the star.
    int n = int(std::ceil(glm::length(end - start)));
    for (int i = 1; i < n; ++i) {
        double u = double(i) / n;
        V p = glm::mix(start, end, u) + up * (lift - 2.48 * u * (1 - u));
        double drop = abs(u - .5) < .065 ? 1.10 : .74;
        auto ground = city.below(p + .2 * up, 22.);
        if (!ground || ground.kind == Site::Roof || p.y - ground.point.y < 4.65 + drop ||
            city.intersects(p - .33 * up, p - .33 * up, V(.56, drop + .08, .56)))
            return false;
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc != 2)
        throw std::runtime_error("Specify the output path for the IKX1 inventory");
    const auto &city = perthMap(true);
    auto lamps = ordered(city.metro.lampPositions);
    // Preserve the detailed, hand-authored routes and their FPV clearances.
    std::vector<Span> special;
    spans({2048, 0, 0}, 6000, lamps, [&](Span s, float) { special.push_back(s); });
    using Cell = std::pair<int, int>;
    std::map<Cell, std::vector<unsigned>> grid;
    for (unsigned i = 0; i < lamps.size(); ++i) {
        F p = lamps[i];
        if (glm::length(F2(p.x - 2048, p.z)) > 4016)
            continue;
        bool skip = false;
        for (auto s : special) {
            F d = s.b - s.a;
            if (glm::length(p - s.a - d * clamp(glm::dot(p - s.a, d) / glm::dot(d, d), 0.f, 1.f)) < 9.f) {
                skip = true;
                break;
            }
        }
        if (!skip)
            grid[{int(floor(p.x / 32)), int(floor(p.z / 32))}].push_back(i);
    }
    std::vector<bool> fit(lamps.size()), used(lamps.size());
    for (const auto &[cell, ids] : grid)
        for (unsigned i : ids) {
            V p(lamps[i]);
            // The socket on the standard is below the luminous motif.
            auto ground = city.below(p - up * 1.25, 20.);
            fit[i] = ground && ground.kind != Site::Roof && p.y - ground.point.y > 2.42 &&
                     !city.intersects(p + 1.51 * up, p + 1.51 * up, V(.94, 1.10, .94));
        }
    std::vector<Fixture> fixtures;
    std::map<Cell, std::vector<Fixture>> arcs;
    auto chord = [&](unsigned i, unsigned j, Cell key) {
        F a = lamps[i], b = lamps[j], ab = b - a;
        auto side = [](F p, F d) { return p.x * d.z - p.z * d.x; };
        // Check for a crossing cable in the surrounding cells.
        for (int x = -2; x <= 2; ++x)
            for (int z = -2; z <= 2; ++z) {
                auto k = arcs.find({key.first + x, key.second + z});
                if (k == arcs.end())
                    continue;
                for (auto [u, v] : k->second) {
                    F c = lamps[u], d = lamps[v];
                    if (side(c - a, ab) * side(d - a, ab) < 0 && side(a - c, d - c) * side(b - c, d - c) < 0)
                        return false;
                }
            }
        if (!surveyed(city, a, b))
            return false;
        arcs[key].push_back({i, j});
        return true;
    };
    for (const auto &[cell, ids] : grid)
        for (unsigned i : ids) {
            if (!fit[i] || used[i])
                continue;
            std::vector<std::pair<float, unsigned>> choices;
            for (int x = -1; x <= 1; ++x)
                for (int z = -1; z <= 1; ++z) {
                    auto k = grid.find({cell.first + x, cell.second + z});
                    if (k == grid.end())
                        continue;
                    for (unsigned j : k->second) {
                        if (!fit[j] || used[j])
                            continue;
                        F d = lamps[j] - lamps[i];
                        float len = glm::length(d);
                        if (len >= 10 && len <= 30 && abs(d.y) < 1.55)
                            choices.emplace_back(len + abs(d.y) * 6.f, j);
                    }
                }
            std::sort(choices.begin(), choices.end());
            for (auto [cost, j] : choices)
                if (chord(i, j, cell)) {
                    used[i] = used[j] = true;
                    fixtures.push_back({i, j});
                    break;
                }
        }
    unsigned cables = fixtures.size();
    for (unsigned i = 0; i < lamps.size(); ++i)
        if (fit[i] && !used[i])
            fixtures.push_back({i, i});
    std::ofstream out(argv[1], std::ios::binary);
    unsigned header[]{fingerprint(lamps), unsigned(fixtures.size())};
    out.write("IKX1", 4);
    out.write(reinterpret_cast<const char *>(header), sizeof(header));
    out.write(reinterpret_cast<const char *>(fixtures.data()), fixtures.size() * sizeof(Fixture));
    out.close();
    if (!out || !cables)
        throw std::runtime_error("Unable to write the holiday inventory");
    std::cout << cables << " câbles, " << fixtures.size() - cables << " couronnes isolées\n";
}
