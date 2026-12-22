#pragma once
#include <glm/gtc/packing.hpp>
#include <map>
#include <set>

// IKS3 stores the surveyed arcade and the original side of each property
// in separate blocks. A cap and a wall can occupy exactly the same plane.
// Repair both before rendering, baking indirect light or building collision trees.
namespace ik::rivoli_gallery {
using Section = std::vector<QuayVertex>;
using Blocks = std::map<unsigned, Section>;
inline constexpr Bounds street{{2527, 3, -1043}, {3288, 15, -658}};
inline constexpr F2 along{.89396337f, .44814004f}, inward{along.y, -along.x};
inline F2 xz(F p) {
    return {p.x, p.z};
}
inline float across(F p) {
    return glm::dot(xz(p) - F2(2911.326f, -841.765f), inward);
}
inline bool candidate(const Bounds &b) {
    return street.overlaps(b) && across({b.lo.x, 0, b.hi.z}) <= 11.f && across({b.hi.x, 0, b.lo.z}) >= 5.f;
}

struct Portal {
    F2 front, axis;
    float ceiling;
    float depth(F p) const { return glm::dot(xz(p) - front, axis); }
    float lateral(F p) const { return glm::dot(xz(p) - front, F2(-axis.y, axis.x)); }
    static constexpr float width = 3.82f;

    // The survey generator emits two triangles spanning exactly 3.82 m, from
    // below pavement to the top of the 38 cm slab. Read the lower edge once.
    static bool cap(const QuayVertex *v) {
        if (v->id != 8 || v->rgb[0] != 210 || v->rgb[1] != 195 || v->rgb[2] != 170)
            return false;
        F a = v[0].p, b = v[1].p, c = v[2].p;
        return a.y < 6.f && c.y > 12.f && c.y < 15.f && b.y == a.y && std::abs(across(a) - 5.9f) < 1.f &&
               across(b) - across(a) > 3.8f && std::abs(glm::distance(a, b) - width) < .003f &&
               glm::distance(xz(b), xz(c)) < .002f;
    }
    static Portal from(const QuayVertex *v) {
        return {xz(v[0].p), glm::normalize(xz(v[1].p - v[0].p)), v[2].p.y - .39f};
    }

    bool crosses(const QuayVertex *v) const {
        if (v->id != 15 && v->id != 27 && v->id != 8)
            return false;
        F2 n(v->n[0], v->n[2]);
        if (std::abs(glm::dot(n, F2(-axis.y, axis.x))) < 123.f)
            return false;
        float low = 1e6f, high = -1e6f, bottom = 1e6f, side = 1e6f;
        for (int i = 0; i < 3; ++i) {
            F p = v[i].p;
            float d = depth(p);
            if (d < low) {
                low = d;
                side = std::abs(lateral(p));
            }
            high = std::max(high, d);
            bottom = std::min(bottom, p.y);
        }
        // Keep the terminal pier and its mouldings, the shop window behind
        // the passage, and any unrelated transverse walls on adjacent lots.
        if (v->id == 8)
            return std::abs(low) < .003f && std::abs(high - width) < .003f && side < .003f && bottom < 6.f;
        return low > -.02f && low < width - .02f && side < .08f + .16f * low && high > 1.1f &&
               bottom < ceiling - .001f;
    }
};

inline QuayVertex interpolate(const QuayVertex &a, const QuayVertex &b, float t) {
    auto v = a;
    // Keep even constant components bit-exact on the archive boundary.
    // A weighted sum of large map coordinates can round outside the block.
    for (int k = 0; k < 3; ++k)
        v.p[k] = std::lerp(a.p[k], b.p[k], t);
    for (int i = 0; i < 2; ++i)
        v.uv[i] = glm::packHalf1x16(glm::mix(glm::unpackHalf1x16(a.uv[i]), glm::unpackHalf1x16(b.uv[i]), t));
    return v;
}

// Intersect a convex polygon with one half-space. Clamping the two bottom
// vertices alone would distort the windows or erase the shop behind them.
inline Section clip(const Section &polygon, auto distance) {
    Section result;
    if (polygon.empty())
        return result;
    auto prev = polygon.back();
    float a = distance(prev.p);
    for (const auto &v : polygon) {
        float b = distance(v.p);
        if ((a < 0) != (b < 0))
            result.push_back(interpolate(prev, v, a / (a - b)));
        if (b >= 0)
            result.push_back(v);
        prev = v;
        a = b;
    }
    return result;
}
inline void append(Section &out, const Section &poly) {
    for (size_t i = 2; i < poly.size(); ++i) {
        F area = glm::cross(poly[i - 1].p - poly[0].p, poly[i].p - poly[0].p);
        if (glm::dot(area, area) > 1.e-10f)
            out.insert(out.end(), {poly[0], poly[i - 1], poly[i]});
    }
}
inline void open(Section &out, const QuayVertex *v, const Portal &end) {
    if (v->id == 8)
        return; // the original artificial end panel
    Section face(v, v + 3);
    auto back = [&](F p) { return end.depth(p) - Portal::width; };
    append(out, clip(face, back));
    auto front = clip(face, [&](F p) { return -back(p); });
    append(out, clip(front, [&](F p) { return p.y - end.ceiling; }));
}

struct Galleries {
    std::vector<Portal> ends;
    Blocks corrected;
    size_t duplicates = 0;
    void prepare(Blocks blocks) {
        for (const auto &[id, data] : blocks)
            for (size_t i = 0; i < data.size(); i += 3)
                if (Portal::cap(data.data() + i))
                    ends.push_back(Portal::from(data.data() + i));
        if (ends.empty())
            return;
        // A shared corner pier can be emitted twice by neighbouring lots.
        // Match all vertex bytes, including normals, UVs and tint.
        std::set<std::array<unsigned char, 3 * sizeof(QuayVertex)>> seen;
        for (auto &[id, data] : blocks) {
            Section out;
            out.reserve(data.size());
            bool changed = false;
            for (size_t i = 0; i < data.size(); i += 3) {
                auto *v = data.data() + i;
                if (v->id == 8 && across(v->p) > 4.f && across(v->p) < 11.f && v->p.y < 15.f) {
                    std::array<unsigned char, 3 * sizeof(QuayVertex)> key;
                    std::memcpy(key.data(), v, key.size());
                    if (!seen.insert(key).second) {
                        ++duplicates;
                        changed = true;
                        continue;
                    }
                }
                auto hit =
                    std::find_if(ends.begin(), ends.end(), [&](const Portal &p) { return p.crosses(v); });
                if (hit != ends.end()) {
                    open(out, v, *hit);
                    changed = true;
                } else
                    out.insert(out.end(), v, v + 3);
            }
            if (changed)
                corrected.emplace(id, std::move(out));
        }
    }
};
} // namespace ik::rivoli_gallery
