#pragma once
#include "local_light_bake.hpp"
#include <map>

// Offline diffuse contribution from luminous fittings and the sky scattered
// by the sloping roof glass. The visible lamp and solar reflection stay in
// the material shader. No extra sample or light list at render time.
namespace ik::gpu::local::bake {
struct ArcadeLights {
    struct Source {
        F point{}, power{};
        float area = 0.f;
    };
    using Cell = std::array<int, 4>;
    std::map<Cell, Source> sources;

    // Area, not triangle count, determines brightness. Split long panes
    // before binning so that a single triangle can light the entire aisle.
    void add(F a, F b, F c, F tint, bool glass) {
        F normal = glm::cross(b - a, c - a);
        float area = .5f * glm::length(normal);
        if (area < 1.e-7f || (glass && std::abs(normal.y) < .7f * area))
            return;
        const float ab = glm::dot(a - b, a - b), ac = glm::dot(a - c, a - c), bc = glm::dot(b - c, b - c);
        if (std::max({ab, ac, bc}) > 1.44f) {
            if (bc >= ac && bc >= ab)
                std::swap(a, c);
            else if (ac > ab)
                std::swap(b, c);
            F mid = .5f * (a + b);
            add(a, mid, c, tint, glass);
            add(mid, b, c, tint, glass);
            return;
        }
        F p = (a + b + c) / 3.f;
        F cell = glm::floor(p * (glass ? 1.f : 3.f));
        auto &s = sources[{int(cell.x), int(cell.y), int(cell.z), int(glass)}];
        s.point += p * area;
        s.area += area;
        // Project pane area onto the horizontal plane. The gains below
        // are artistic diffuse weights, not photometric measurements.
        s.power += glass ? F(.095f, .103f, .112f) * (.5f * std::abs(normal.y)) : tint * tint * (area * .61f);
    }

    void apply(const Scene &scene, const Volume &v, std::vector<uint8_t> &data, unsigned workers) const {
        if (sources.empty())
            return;
        constexpr float radius = 11.f;
        struct Light {
            F p, power;
            int x0, x1;
            bool glass;
        };
        // Build lists per slice of the oriented grid. A worker owns every
        // channel of a probe, and accumulates the same ordered sources.
        std::vector<std::vector<Light>> slices(v.nz);
        for (auto &[key, s] : sources) {
            bool glass = key[3];
            F p = s.point / s.area;
            F q = (v.coordinates(p + v.center) + v.halfSize()) / v.pitch;
            F range = radius / v.pitch;
            if (glm::any(glm::lessThan(q + range, F(0))) ||
                glm::any(glm::greaterThan(q - range, v.dimensions())))
                continue;
            if (glass && !scene.clear(p, F(0, reach, 0)))
                continue;
            Light light{p, s.power, std::max(0, int(q.x - range.x)),
                        std::min(int(v.nx), int(q.x + range.x) + 1), glass};
            for (int z = std::max(0, int(q.z - range.z)); z < int(v.nz) && z <= q.z + range.z; ++z)
                slices[z].push_back(light);
        }
        workers = std::clamp(workers, 1u, v.nz);
        auto stripe = [&](unsigned first) {
            std::vector<std::array<F, 6>> row(v.nx);
            for (unsigned z = first; z < v.nz; z += workers)
                for (unsigned y = 0; y < v.ny; ++y) {
                    std::fill(row.begin(), row.end(), std::array<F, 6>{});
                    for (auto &light : slices[z]) {
                        for (int x = light.x0; x < light.x1; ++x) {
                            F p = v.point(x, y, z) - v.center;
                            F d = light.p - p;
                            float r2 = glm::dot(d, d);
                            if (r2 >= radius * radius || r2 < 1.e-6f || (light.glass && d.y <= 0))
                                continue;
                            if (!scene.clear(p, d))
                                continue;
                            d *= glm::inversesqrt(r2);
                            float fade = 1.f - glm::smoothstep(.36f, 1.f, r2 / (radius * radius));
                            F flux = light.power * (fade * (light.glass ? d.y : 1.f) / (r2 + .75f));
                            for (int j = 0; j < 3; ++j)
                                row[x][2 * j + (d[j] < 0.f)] += std::abs(d[j]) * flux;
                        }
                    }
                    for (unsigned x = 0; x < v.nx; ++x)
                        for (unsigned face = 0; face < 6; ++face) {
                            auto k = v.index(face, x, y, z);
                            for (unsigned c = 0; c < 3; ++c) {
                                float energy = row[x][face][c];
                                float gain = energy / (1.f + energy / .42f);
                                data[k + c] =
                                    uint8_t(std::min(255.f, data[k + c] + std::round(255.f * gain)));
                            }
                        }
                }
        };
        std::vector<std::jthread> pool;
        for (unsigned i = 1; i < workers; ++i)
            pool.emplace_back(stripe, i);
        stripe(0);
    }
};
} // namespace ik::gpu::local::bake
