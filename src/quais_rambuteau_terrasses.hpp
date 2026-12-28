#pragma once
// Included by terrace_render.hpp in ik::cafe after the shared table settings.
// Cut the cloth to the original contact facets, keep the same cup anchors,
// patrons and planted chair feet. No new terrace footprints in the street.
namespace lescot {
constexpr unsigned count = 19;
static_assert(rambuteauTables[0].seed == 66851 && rambuteauTables[count - 1].seed == 83976);
inline int index(const Table &t) {
    if (t.seed < rambuteauTables[0].seed || t.seed > rambuteauTables[count - 1].seed)
        return -1;
    auto first = std::begin(rambuteauTables);
    auto it = std::lower_bound(first, first + count, t.seed,
                               [](const Table &a, unsigned id) { return a.seed < id; });
    return it != first + count && it->seed == t.seed && it->center == t.center ? int(it - first) : -1;
}

struct Livery {
    F canvas, weave, top;
    bool striped;
};
inline Livery livery(unsigned i) {
    // Group contiguous bays by pavement and shop. The opposite banks at
    // Café du Passage and Comptoir share a street coordinate, not a palette.
    constexpr F milk{.926, .868, .746}, cassis{.51, .063, .078}, jade{.044, .237, .196},
        navy{.099, .16, .245}, honey{.777, .303, .133}, cocoa{.284, .171, .128};
    if (i < 4)
        return {cassis, cassis, milk, true};
    if (i < 6)
        return {navy, navy, F(.814, .732, .60), true};
    if (i < 10)
        return {jade, jade, i < 8 ? cocoa : milk, false};
    if (i < 14)
        return {cassis, navy, milk, true};
    if (i < 17)
        return {honey, cocoa, F(.135, .095, .073), false};
    return {navy, navy, milk, false};
}

// The ends of stretchers meet the canes, and the feet enter the pavement.
// Only the outside of each short tube needs triangles.
inline void rod(Mesh &mesh, F a, F b, float radius, F colour, int sides = 4, bool cap = false) {
    const F axis = glm::normalize(b - a);
    const F x = glm::normalize(glm::cross(axis, abs(axis.x) < .8f ? X : Z));
    const F z = glm::cross(axis, x);
    const unsigned start = mesh.v.size();
    for (int j = 0; j < sides; ++j) {
        const float u = float(2. * pi * j / sides);
        const F n = x * cosf(u) + z * sinf(u);
        mesh.add(a + radius * n, n, colour);
        mesh.add(b + radius * n, n, colour);
        const unsigned p = start + 2 * j, next = start + 2 * ((j + 1) % sides);
        mesh.face(p, next, next + 1);
        mesh.face(p, next + 1, p + 1);
    }
    if (cap) {
        const unsigned end = mesh.v.size();
        for (int j = 0; j < sides; ++j) {
            mesh.add(mesh.v[start + 2 * j + 1].p, axis, colour);
            if (j >= 2)
                mesh.face(end, end + j - 1, end + j);
        }
    }
}

inline void chair(paris_walk::Dress frame, float side, const Livery &paint, unsigned i, int lod) {
    Mesh &m = frame.m;
    constexpr F cane{.74, .47, .228}, straw{.93, .835, .66};
    const glm::mat3 basis(frame.x, frame.y, frame.z);
    const F cushion(0, .433, side * seat);
    m.box(frame.at(cushion), {.436, .044, .392}, cane, 0, basis);
    if (lod) {
        frame.panel(cushion + F(-.204, .024, -.177), cushion + F(-.204, .024, .177),
                    cushion + F(.204, .024, .177), cushion + F(.204, .024, -.177), paint.weave);
        // Traditional bentwood stretcher between each pair of side rails.
        for (float x : {-.179f, .179f})
            rod(m, frame.at({x, .199, side * (seat - .16f)}), frame.at({x, .199, side * (seat + .16f)}),
                .012f, .8f * cane);
    }
    auto back = [&](float u, float v) {
        float arch = .869f + .027f * sqrtf(max(0.f, 1.f - u * u));
        return frame.at({.185f * u, std::lerp(.695f, arch, v), side * (seat + .16f + .01f * (1.f - u * u))});
    };
    // Compact coarse back keeps the arch. The two nearest levels keep the
    // same contour and the same pattern for a row of chairs.
    int cols = lod == 2 ? 10 : lod ? 6 : 4;
    int rows = lod == 2 ? 5 : lod ? 3 : 1;
    for (int j = 0; j < cols; ++j) {
        const float a = 2.f * j / cols - 1.f, b = 2.f * (j + 1) / cols - 1.f;
        for (int k = 0; k < rows; ++k) {
            float v = float(k) / rows, w = float(k + 1) / rows;
            bool light = i < 4 || i >= 14 ? (k + std::min(j, cols - 1 - j)) % 3 : (k + j) % 2;
            F tint = lod ? (light ? straw : paint.weave) : glm::mix(paint.weave, straw, .57f);
            m.quad(back(a, v), back(b, v), back(b, w), back(a, w), tint);
        }
        if (lod) {
            F p = back(a, 1), q = back(b, 1);
            m.quad(p, q, q + .014f * U, p + .014f * U, cane);
        }
    }
}

inline Mesh build(unsigned i, int lod) {
    const Table &t = rambuteauTables[i];
    auto basis = t.basis();
    Mesh m;
    const auto paint = livery(i);
    constexpr F linen{.926, .868, .746}, iron{.082, .098, .103}, brass{.796, .539, .283};
    paris_walk::Dress frame{m, t.center, basis[0], U, basis[2], 1.f};
    auto at = [&](F p) { return frame.at(p); };
    m.disk(at({0, .034, 0}), .237, .068, iron, lod ? 8 : 6);
    rod(m, at(.04f * U), at(t.pole() * U), .026f, iron, lod ? 6 : 4);
    // Single enamel face, no redundant copper disk behind it. The rim and
    // underside join it exactly at the edge instead of stacking decals.
    const int sides = lod == 2 ? 24 : lod ? 16 : 8;
    const unsigned start = m.v.size();
    for (int j = 0; j < sides; ++j) {
        F outward = radial(float(2. * pi * j / sides));
        F p = t.center + radius * outward;
        F a = p + (top - .022f) * U, b = p + (top + .0235f) * U;
        m.add(a, -U, iron);
        m.add(a, outward, brass, 4);
        m.add(b, outward, brass, 4);
        m.add(b, U, paint.top, 4);
        unsigned l = start + 4 * j, r = start + 4 * ((j + 1) % sides);
        m.face(l + 1, l + 2, r + 2);
        m.face(l + 1, r + 2, r + 1);
        if (j >= 2) {
            m.face(start, l - 4, l);
            m.face(start + 3, l + 3, l - 1);
        }
    }
    if (lod)
        service(m, t, paint.canvas, true, lod == 2);
    for (float s : {-1.f, 1.f})
        chair(frame, s, paint, i, lod);
    legs(t, [&](F a, F b, float r) {
        bool back = b.y > .8f;
        if (back)
            b.y = lod ? .888f : .872f;
        rod(m, at(a), at(b), r, {.64, .392, .189}, lod ? 5 : 3, back && lod);
    });
    if (!t.parasol)
        return m;
    // The actor fragment shader lights both sides. Avoid overlapping reverse
    // triangles on cloth and retain all sixteen facets in the collision mesh.
    awning([&](F a, F b, F c, bool light) {
        F tint = light ? (paint.striped ? linen : .91f * paint.canvas) : paint.canvas;
        F l = at(c), r = at(b);
        m.tri(at(a), r, l, tint);
        if (!lod) {
            m.quad(l, r, r - .084f * U, l - .084f * U, tint);
            return;
        }
        F mid = .5f * (r + l), hem = .017f * U;
        F x = l - .05f * U, y = mid - .073f * U, z = r - .05f * U;
        m.quad(l, mid, y, x, tint);
        m.quad(mid, r, z, y, tint);
        F piping = paint.striped ? paint.canvas : linen;
        m.quad(x, y, y - hem, x - hem, piping);
        m.quad(y, z, z - hem, y - hem, piping);
        if (light && lod == 2)
            // End inside the hem so the rod cannot protrude past its edge.
            rod(m, at(a) - .020f * U, glm::mix(r, at(a), .024f) - .020f * U, .009f, iron);
    });
    return m;
}

// The mesh is independent of guests, light and weather. It is built once on
// demand. Positions already include the surveyed translation and ground slope.
template <int Level> inline const Mesh &bank(unsigned i) {
    static const auto meshes = [] {
        std::array<Mesh, count> data;
        for (unsigned j = 0; j < count; ++j) {
            data[j] = build(j, Level);
            data[j].v.shrink_to_fit();
            data[j].idx.shrink_to_fit();
        }
        return data;
    }();
    return meshes[i];
}
inline void append(Mesh &dst, unsigned i, bool detail, bool close) {
    const auto &m = !detail ? bank<0>(i) : close ? bank<2>(i) : bank<1>(i);
    unsigned base = dst.v.size();
    dst.v.insert(dst.v.end(), m.v.begin(), m.v.end());
    for (auto k : m.idx)
        dst.idx.push_back(base + k);
}
} // namespace lescot
