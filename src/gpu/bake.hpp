#pragma once
#include "gpu/indirect.hpp"
#include <thread>

namespace ik::gpu::indirect {
// Offline, top-down approximation to diffuse light transport. Keep terrain
// height separate so probes beside a wall do not jump to the neighbouring roof.
struct Column {
    float ground = 0, top = 0;
    F albedo{.2f};
};
struct Grid {
    F2 origin;
    float pitch;
    std::vector<Column> columns;
    Grid(F2 center, float extent)
        : origin(center - F2(.5f * extent)), pitch(extent / side), columns(side * side) {}
    F2 pixel(F p) const { return (F2(p.x, p.z) - origin) / pitch - .5f; }

    void triangle(F a, F b, F c, F albedo, bool ground) {
        F2 p = pixel(a), q = pixel(b), r = pixel(c);
        F2 low = glm::min(p, glm::min(q, r)), high = glm::max(p, glm::max(q, r));
        if (high.x < 0 || high.y < 0 || low.x >= side || low.y >= side)
            return;
        auto cross2 = [](F2 i, F2 j) { return i.x * j.y - i.y * j.x; };
        F2 u = q - p, v = r - p;
        float area = cross2(u, v);
        if (std::abs(area) < 1.e-7f)
            return; // closed roofs and terrain determine the height field
        int x0 = std::max(0, int(ceilf(low.x))), x1 = std::min(side - 1, int(floorf(high.x)));
        int z0 = std::max(0, int(ceilf(low.y))), z1 = std::min(side - 1, int(floorf(high.y)));
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x) {
                F2 w = F2(x, z) - p;
                float s = cross2(w, v) / area, t = cross2(u, w) / area;
                if (s < -.00001f || t < -.00001f || s + t > 1.00001f)
                    continue;
                float h = a.y + s * (b.y - a.y) + t * (c.y - a.y);
                auto &col = columns[z * side + x];
                if (ground)
                    col.ground = std::max(col.ground, h);
                if (h > col.top) {
                    col.top = h;
                    col.albedo = albedo;
                }
            }
    }

    // Treat a porous crown as a shorter diffuse occluder. Never bake
    // individual moving leaves, people, vehicles or their direct shadows.
    void crown(F p, float height, float radius) {
        F2 center = pixel(p);
        float r = radius / pitch;
        for (int z = std::max(0, int(ceilf(center.y - r)));
             z <= std::min(side - 1, int(floorf(center.y + r))); ++z)
            for (int x = std::max(0, int(ceilf(center.x - r)));
                 x <= std::min(side - 1, int(floorf(center.x + r))); ++x) {
                F2 delta = F2(x, z) - center;
                float h = p.y + .56f * height * (1.f - glm::dot(delta, delta) / (r * r));
                auto &col = columns[z * side + x];
                if (h > col.top && h > p.y) {
                    col.top = h;
                    col.albedo = {.12f, .29f, .07f};
                }
            }
    }

    // Integrate the cosine-weighted upper hemisphere. For each azimuth
    // sin²(elevation) is the fraction hidden below the highest horizon.
    // Replace that fraction with a single Lambertian bounce from the
    // blocking surface, lit by diffuse sky. Store linear RGB, not brightness.
    F irradiance(int x, int z) const {
        constexpr glm::ivec2 directions[]{{1, 0},  {1, 1},   {0, 1},  {-1, 1},
                                          {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
        float y = columns[z * side + x].ground + .8f;
        F energy(0);
        for (auto d : directions) {
            float coverage = 0;
            F bounce(0);
            float step2 = pitch * pitch * (d.x && d.y ? 2.f : 1.f);
            for (int k : {1, 2, 3, 5, 8, 13, 21, 34}) {
                int i = x + d.x * k, j = z + d.y * k;
                if (unsigned(i) >= side || unsigned(j) >= side || k * k * step2 > 180.f * 180.f)
                    break;
                auto &hit = columns[j * side + i];
                float dh = hit.top - y;
                if (dh <= 0)
                    continue;
                float blocked = dh * dh / (dh * dh + k * k * step2);
                if (blocked > coverage) {
                    bounce += (blocked - coverage) * hit.albedo * .67f;
                    coverage = blocked;
                }
            }
            energy += F(1.f - coverage) + bounce;
        }
        return energy / float(std::size(directions));
    }
    void integrate(uint8_t *out, float heightStep, unsigned workers) const {
        auto stripe = [&](unsigned k) {
            for (int z = int(k * side / workers); z < int((k + 1) * side / workers); ++z)
                for (int x = 0; x < side; ++x) {
                    auto i = z * side + x;
                    F rgb = glm::clamp(irradiance(x, z), F(0), F(1));
                    for (int c = 0; c < 3; ++c)
                        out[4 * i + c] = uint8_t(std::round(255.f * rgb[c]));
                    out[4 * i + 3] =
                        uint8_t(std::clamp(std::round(columns[i].ground / heightStep), 0.f, 255.f));
                }
        };
        std::vector<std::jthread> threads;
        for (unsigned k = 1; k < workers; ++k)
            threads.emplace_back(stripe, k);
        stripe(0);
    }
};
} // namespace ik::gpu::indirect
