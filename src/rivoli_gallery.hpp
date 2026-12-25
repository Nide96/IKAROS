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

// On the Vulkan copy alone, mark a rectangular plinth or kickboard by
// V=2..3 (bottom to top). Other surfaces retain their existing UVs.
// Both triangles span the full height and width, even on a block boundary.
inline void panelUV(QuayVertex *v, F centre) {
    const F2 tangent(v->n[2], -v->n[0]);
    for (int j = 0; j < 3; ++j) {
        const F d = v[j].p - centre;
        v[j].uv[0] = glm::packHalf1x16(glm::dot(xz(d), tangent) > 0.f ? 1.f : 0.f);
        v[j].uv[1] = glm::packHalf1x16(d.y > 0.f ? 3.f : 2.f);
    }
}
inline void dressPlinths(Section &data) {
    for (size_t i = 0; i < data.size(); i += 3) {
        auto *v = data.data() + i;
        if (v->id != 8 || v->n[1] || v->p.y < 6.f || v->p.y > 7.7f ||
            v->rgb[0] != 210 || v->rgb[1] != 195 || v->rgb[2] != 170)
            continue;
        const F lo = glm::min(v[0].p, glm::min(v[1].p, v[2].p));
        const F hi = glm::max(v[0].p, glm::max(v[1].p, v[2].p));
        const F centre = (lo + hi) * .5f;
        if (std::abs(hi.y - lo.y - .49f) < .003f && across(centre) > 5.f && across(centre) < 7.8f)
            panelUV(v, centre);
    }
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

// street_front() in paris_pack.py emits a pier at both ends of each lot.
// Adjacent lots agree on the front corner, but their bearings and buried
// foundations can differ. The resulting stone faces fight at grazing angles.
struct SharedPiers {
    using Face = const QuayVertex *;
    using Point = std::array<float, 3>;
    std::set<Face> removed;
    std::map<Point, F> seams;

    static Point key(F p) { return {p.x, p.y, p.z}; }
    static bool sameFace(Face a, Face b) {
        for (int i = 0; i < 3; ++i) {
            const auto &u = a[i], &v = b[i];
            // Only the bottom of the shaft is below the pavement. Above
            // it, even a small height difference may be another moulding.
            if ((u.p.y != v.p.y && std::max(u.p.y, v.p.y) >= 6.f) ||
                glm::distance(xz(u.p), xz(v.p)) > .012f || u.params != v.params ||
                u.uv[0] != v.uv[0] || u.uv[1] != v.uv[1])
                return false;
            for (int k = 0; k < 3; ++k)
                if (u.rgb[k] != v.rgb[k] || std::abs(u.n[k] - v.n[k]) > 2)
                    return false;
        }
        return true;
    }

    explicit SharedPiers(const Blocks &blocks) {
        struct Shaft {
            F2 front;
            float bottom;
            std::vector<Face> faces;
            bool shared = false, keepSecond = false;
        };
        std::vector<Shaft> shafts;
        for (const auto &[id, data] : blocks)
            for (size_t i = 0; i < data.size(); i += 3) {
                Face v = data.data() + i;
                if (v->id != 8 || v->n[1] != -127 || v->p.y >= 6.f)
                    continue;
                // First triangle of the 79 x 106 cm shaft's lower face.
                F2 edge = xz(v[1].p - v[0].p);
                if (std::abs(glm::length(edge) - 1.06f) > .001f ||
                    std::abs(glm::distance(v[1].p, v[2].p) - .79f) > .001f)
                    continue;
                F2 front = .5f * (xz(v[0].p) + xz(v[2].p)) - .51f * glm::normalize(edge);
                auto it = std::find_if(shafts.begin(), shafts.end(),
                                       [&](auto &s) { return glm::distance(s.front, front) < .001f; });
                if (it == shafts.end())
                    shafts.push_back({front, v->p.y, {}});
                else {
                    it->shared = true;
                    it->keepSecond = v->p.y < it->bottom;
                }
            }
        std::erase_if(shafts, [](auto &s) { return !s.shared; });
        for (const auto &[id, data] : blocks)
            for (size_t i = 0; i < data.size(); i += 3) {
                Face v = data.data() + i;
                if (v->id != 8 || v->p.y > 15.f)
                    continue;
                for (auto &s : shafts)
                    if (glm::distance(xz(v->p), s.front) < 1.3f)
                        s.faces.push_back(v);
            }
        for (auto &s : shafts) {
            std::vector<Face> pending, drop;
            std::map<Point, F> weld;
            for (Face v : s.faces) {
                auto it = std::find_if(pending.begin(), pending.end(), [&](Face p) { return sameFace(v, p); });
                if (it == pending.end()) {
                    pending.push_back(v);
                    continue;
                }
                Face keep = *it;
                pending.erase(it);
                if (s.keepSecond)
                    std::swap(keep, v);
                drop.push_back(v);
                for (int j = 0; j < 3; ++j)
                    weld[key(v[j].p)] = keep[j].p;
            }
            // Require all five cuboids (shaft, base, two trims and crown),
            // including faces that happen to be stored in another block.
            if (drop.size() == 5 * 12 && weld.size() == 5 * 8) {
                removed.insert(drop.begin(), drop.end());
                seams.insert(weld.begin(), weld.end());
            }
        }
    }
};

struct Galleries {
    std::vector<Portal> ends;
    struct ShopRow {
        F2 start, step;
        int bays;
    };
    std::vector<ShopRow> rows;
    Blocks corrected;
    size_t duplicates = 0;
    // The survey maps each row of recessed windows to [0,bays] in U.
    // Keep this small registration table for the separate 3D fascia boards.
    void rememberShop(const QuayVertex *v) {
        if (v->id != 15 || v->params != 17 || across(v->p) < 8.4f || across(v->p) > 10.8f)
            return;
        for (int i = 0; i < 3; i++) {
            const auto &a = v[i], &b = v[(i + 1) % 3];
            if (a.uv[0] || !b.uv[0] || a.uv[1] != b.uv[1])
                continue;
            int count = int(glm::unpackHalf1x16(b.uv[0]));
            if (count <= 0)
                continue;
            F2 step = (xz(b.p) - xz(a.p)) / float(count);
            if (glm::dot(step, along) > 2.f)
                rows.push_back({xz(a.p), step, count});
        }
    }
    // Match the existing front-facing board by height and frontage. Each
    // triangle carries both extrema even across a 24 m archive boundary.
    // Change only material and UV bytes of the GPU copy, before reordering.
    void dressShops(Section &data) const {
        for (size_t i = 0; i < data.size(); i += 3) {
            auto *v = data.data() + i;
            if (v->id || v->params || v->p.y > 13.f || across(v->p) < 8.35f || across(v->p) > 10.8f)
                continue;
            const unsigned color = (v->rgb[0] << 16) | (v->rgb[1] << 8) | v->rgb[2];
            if (color != 0x2a463e && color != 0x39404e && color != 0x69342d && color != 0x564030)
                continue;
            for (int j = 0; j < 3; j++)
                v[j].params = 251;
            if (glm::dot(F2(v->n[0], v->n[2]), inward) > -124.f)
                continue;
            F lo = glm::min(v[0].p, glm::min(v[1].p, v[2].p));
            F hi = glm::max(v[0].p, glm::max(v[1].p, v[2].p));
            // Three 82 mm rails per bay. Orient the oak along their length
            // without switching grain direction halfway up a vertical stile.
            if (std::abs(hi.y - lo.y - .082f) < .003f) {
                for (int j = 0; j < 3; j++)
                    v[j].uv[1] = glm::packHalf1x16(1.f);
                continue;
            }
            // Same sill as storefront() in tools/paris_architecture.py.
            // Its surveyed elevation varies by more than 80 cm along the street.
            if (std::abs(hi.y - lo.y - 5.33f * .126f) < .003f) {
                panelUV(v, (lo + hi) * .5f);
                continue;
            }
            if (std::abs(hi.y - lo.y - 5.33f * .104f) > .003f)
                continue;
            F2 centre = xz((lo + hi) * .5f);
            for (const auto &row : rows) {
                float pitch = glm::length(row.step);
                F2 axis = row.step / pitch;
                F2 d = centre - row.start;
                float u = glm::dot(d, axis) / pitch;
                if (u < 0.f || u >= row.bays || std::abs(u - std::floor(u) - .5f) > .01f ||
                    std::abs(glm::dot(d, F2(-axis.y, axis.x)) - .184f) > .005f)
                    continue;
                for (int j = 0; j < 3; j++) {
                    v[j].params = uint8_t(252 + (int(u) + 2) % 3);
                    v[j].uv[0] =
                        glm::packHalf1x16(.5f + glm::dot(xz(v[j].p) - centre, axis) / (.914f * pitch));
                    v[j].uv[1] = glm::packHalf1x16((hi.y - v[j].p.y) / (hi.y - lo.y));
                }
                break;
            }
        }
    }
    void prepare(Blocks blocks) {
        for (const auto &[id, data] : blocks)
            for (size_t i = 0; i < data.size(); i += 3) {
                rememberShop(data.data() + i);
                if (Portal::cap(data.data() + i))
                    ends.push_back(Portal::from(data.data() + i));
            }
        if (ends.empty())
            return;
        const SharedPiers piers(blocks);
        // Keep exact matching for the other stone faces.
        std::set<std::array<unsigned char, 3 * sizeof(QuayVertex)>> seen;
        for (auto &[id, data] : blocks) {
            Section out;
            out.reserve(data.size());
            bool changed = false;
            for (size_t i = 0; i < data.size(); i += 3) {
                auto *v = data.data() + i;
                if (v->id == 8 && across(v->p) > 4.f && across(v->p) < 11.f && v->p.y < 15.f) {
                    if (piers.removed.contains(v)) {
                        ++duplicates;
                        changed = true;
                        continue;
                    }
                    // Snap the adjacent arch to the retained crown. No
                    // daylight should leak between the arch and the pier.
                    for (int j = 0; j < 3; ++j)
                        if (auto p = piers.seams.find(SharedPiers::key(v[j].p)); p != piers.seams.end()) {
                            v[j].p = p->second;
                            changed = true;
                        }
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
