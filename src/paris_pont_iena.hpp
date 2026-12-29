#pragma once
// Pont d'Iéna, IKP2. The OSM way used as the model centreline followed
// the downstream edge. IGN LiDAR HD 0647/0648_6863 (class 17, datum 26.9)
// places the 35 m deck between -3.6 and +31.3 m at Chaillot and between
// -2.0 and +33.0 m at the tower in the original transverse frame.
namespace ik::iena_bridge {
inline constexpr V packedBank{95.98, 0., -375.43};
inline constexpr double deck(double s) {
    // Smooth crown through the surveyed medians, in metres above the Seine.
    double x = s / 155.8;
    return 9.45 + .035 * x + .135 * x * (1. - x);
}

inline bool fit(std::span<QuayVertex> vertices, bool far) {
    if (vertices.size() != (far ? 13320u : 62028u) ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) !=
            (far ? 0x02bbbb29u : 0x9db10078u))
        return false;

    // Each packed strip starts with its two road triangles, then the
    // underside and sides. Sample BOTH edges before moving any vertices.
    // The old ramp fell by over two metres and differed between the LODs.
    struct Edge {
        double s, y;
    };
    constexpr int maxStrips = 52;
    const int strips = far ? 34 : maxStrips;
    Edge profile[2][maxStrips + 1];
    for (int i = 0; i <= strips; ++i) {
        const auto *q = vertices.data() + 24 * std::min(i, strips - 1);
        for (int side : {0, 1}) {
            V p = q[i == strips ? (side ? 4 : 2) : side].p;
            profile[side][i] = {glm::dot(p - packedBank, acrossIena), p.y};
        }
    }
    auto height = [&](int side, double s) {
        auto a = profile[side];
        auto b = std::lower_bound(a + 1, a + strips, s, [](Edge e, double x) { return e.s < x; });
        auto l = b - 1;
        return std::lerp(l->y, b->y, std::clamp((s - l->s) / (b->s - l->s), 0., 1.));
    };
    bridge_mesh::transform(vertices, [&](V p) {
        const V r = p - packedBank;
        double s = glm::dot(r, acrossIena), t = glm::dot(r, upstream);
        double w = std::clamp(.5 - t / 35., 0., 1.);
        // The last deck strips are skewed relative to the first ones.
        double skew = s > 134. ? .772 : -.067;
        double y = std::lerp(height(0, s + w * skew), height(1, s - (1. - w) * skew), w);
        double lift = (deck(s) - y) * std::clamp((p.y - 1.5) / 4.5, 0., 1.);
        return p + (13.66 + .011 * s) * upstream + lift * up;
    });

    // The verified IKP2 mesh stores two end beams and four 4 m stone
    // plinths as six consecutive boxes. Their lower corners followed the
    // old ground ramp. The inner toes projected up to 3.4 m below the
    // arch, producing a triangular spur at the terrain intersection.
    // Match the inside of each beam to the adjacent springing (8.14 and
    // 8.18 m). Inset the end faces behind the fascia to avoid coplanar
    // flicker. Keep the landward bearing at its present elevation.
    const size_t firstBeam = 3u * (far ? 4240u : 20220u);
    constexpr size_t box = 12 * 3;
    bridge_mesh::transform(vertices.subspan(firstBeam, 2 * box), [](V p) {
        const V r = p - packedBank;
        const double s = glm::dot(r, acrossIena);
        if (p.y > 7.9)
            p.y = std::max(p.y, deck(s) - .12);
        else if (s > 2. && s < 154.)
            p.y = deck(s) - 1.32;
        return p + (glm::dot(r, upstream) > 15. ? -.08 : .08) * upstream;
    });
    // Seat all four plinths inside the deck, preserving their outlines
    // above the pavement. Contacts and both visual LODs share this fix.
    bridge_mesh::transform(vertices.subspan(firstBeam + 2 * box, 4 * box), [](V p) {
        if (p.y < 8.)
            p.y = deck(glm::dot(p - packedBank, acrossIena)) - .12;
        return p;
    });
    return true;
}

// The IGN ground mesh descends to the river under the deck. Span the
// remaining strip with stone landings, without lifting the lower towpath.
// Distances here use the original s,t axes, not the offset gameplay gates.
inline std::vector<QuayVertex> aprons() {
    std::vector<QuayVertex> mesh;
    auto quad = [&](V a, V b, V c, V d, F color, uint8_t id) {
        auto world = [](V p) { return packedBank + p.x * acrossIena + p.y * up + p.z * upstream; };
        auto n = glm::normalize(glm::cross(world(b) - world(a), world(c) - world(a)));
        for (V p : {a, b, c, a, c, d}) {
            QuayVertex v{};
            v.p = F(world(p));
            v.id = id;
            for (int j = 0; j < 3; ++j) {
                v.n[j] = int8_t(std::lround(127. * n[j]));
                v.rgb[j] = uint8_t(color[j]);
            }
            v.uv[0] = glm::packHalf1x16(float(p.x));
            v.uv[1] = glm::packHalf1x16(float(p.z));
            mesh.push_back(v);
        }
    };
    auto slab = [&](std::array<V, 4> corners, double depth, F color, uint8_t id) {
        quad(corners[0], corners[1], corners[2], corners[3], color, id);
        for (int i = 0; i < 4; ++i) {
            V a = corners[i], b = corners[(i + 1) % 4];
            quad(b, a, a - depth * up, b - depth * up, color * .88f, id == 36 ? 21 : id);
        }
    };
    // The old road paint is part of the ground mesh, crowned up to 9.52 m.
    // A low kerb clears that crown. Stop at the live lanes on the right bank.
    constexpr F paving{164, 157, 145};
    slab({V(-6.1, 9.57, -3.72), V(.21, 9.56, -3.72), V(.143, 9.56, 31.28), V(-6.1, 9.57, 31.28)},
         4.8, paving, 36);
    // The tower-side landing continues to the existing raised pedestrian
    // crossing. Follow its skew and keep the extension above the underpass.
    slab({V(155.33, 9.56, -2.24), V(161., 9.55, -2.24), V(161., 9.55, 32.77), V(156.10, 9.56, 32.77)},
         4.8, paving, 36);
    slab({V(161., 9.55, -2.24), V(181.12, 9.465, -.79), V(180.31, 9.465, 32.28), V(161., 9.55, 32.77)},
         .45, paving, 36);

    auto band = [&](double s0, double s1, double t0, double t1, double y, double depth, F color, uint8_t id) {
        auto point = [=](double s, double t) { return V(s, deck(s) + y, 13.78 + .011 * s + t); };
        slab({point(s0, t0), point(s1, t0), point(s1, t1), point(s0, t1)}, depth, color, id);
    };
    for (double side : {-1., 1.}) {
        // Light footways and dressed kerbs inside the original parapets.
        for (int k = 0; k < 4; ++k) {
            double a = .12 + k * 38.8, b = a + 38.8;
            double t = side * 13.48;
            band(a, b, t - 3.14, t + 3.14, .094, .145, {147, 143, 132}, 36);
            band(a, b, side * 10.2 - .14, side * 10.2 + .14, .104, .145, {183, 174, 158}, 21);
        }

        // Post-2024 pedestrian layout. Paired concrete planters frame
        // the central promenade, with open access on both sides.
        for (double s : {5., 8., 147.8, 150.8}) {
            double t = side * 6.1;
            band(s - 1., s + 1., t - .55, t + .55, .81, .86, {173, 168, 155}, 21);
            band(s - .91, s + .91, t - .46, t + .46, .824, .04, {83, 67, 51}, 21);
            for (int i = 0; i < 3; ++i) {
                double x = s + .61 * (i - 1), z = t + .15 * cos(s + side + i * 3);
                double y = .94 + .075 * sin(7. * s + i);
                F color = i == 1 ? F(120, 139, 64) : F(82, 111, 58);
                auto ring = [&](int j, double r, double h) {
                    double a = j * pi / 3.;
                    return V(x + r * cos(a), deck(s) + h, 13.78 + .011 * x + z + r * sin(a));
                };
                for (int j = 0; j < 6; ++j) {
                    V a = ring(j, .46, y), b = ring(j + 1, .46, y);
                    quad(a, b, ring(j + 1, .16, y + .33), ring(j, .16, y + .33), color, 6);
                    quad(b, a, ring(j, .29, .75), ring(j + 1, .29, .75), color * .78f, 6);
                }
                for (int j : {0, 3})
                    quad(ring(j, .16, y + .33), ring(j + 1, .16, y + .33), ring(j + 2, .16, y + .33),
                         ring(j + 3, .16, y + .33), color * 1.09f, 6);
            }
        }
    }
    return mesh;
}
} // namespace ik::iena_bridge
