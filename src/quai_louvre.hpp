#pragma once
#include <span>

// Included after QuayVertex, before Metro. Only the original survey block
// qualifies. A different survey or a second call leaves the mesh alone.
namespace ik::quai_louvre {
inline bool fit(unsigned block, std::span<QuayVertex> vertices) {
    if (block != 1964 || vertices.size() != 3107 * 3 ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) != 0x83605bdau)
        return false;
    for (auto &v : vertices) {
        const float x = v.p.x - 3690.f;
        if (x <= -7.f || x >= 21.f || v.p.y <= 2.f || v.p.y >= 7.7f)
            continue;
        // Least-squares fit to the two limestone faces above the towpath.
        // Round the corner over 4 m. The derivative gives the same shading
        // normal on the two materials sharing each measured position.
        const float t = x - 1.9f;
        const float r = std::max(2.f - std::abs(t), 0.f);
        const float bend = std::min(t, 0.f) - .125f * r * r;
        const float along = .294f + .223f * glm::clamp(.5f - .25f * t, 0.f, 1.f);
        const float dz = (v.p.z + 188.f) - (.294f * x + .223f * bend - .498f * (v.p.y - 4.f) + .01f);
        const float foot = v.p.y - (2.15f + .016f * x);
        const float cap = (7.49f - .016f * x) - v.p.y;
        if (std::abs(dz) >= .9f || foot <= 0.f || cap <= .1f)
            continue;
        const float span = glm::smoothstep(-7.f, -5.f, x) * (1.f - glm::smoothstep(15.f, 21.f, x));
        const F normal(-along, .498f, 1.f);
        const float inv = 1.f / glm::length(normal);
        const F unit = normal * inv;
        // Move only the inner batter. The road, coping, foot and edges of
        // the block stay fixed. All duplicates use the same displacement.
        const float w = span * (1.f - glm::smoothstep(.28f, .65f, std::abs(dz))) *
                        glm::smoothstep(.605f, .87f, foot) * glm::smoothstep(.52f, .9f, cap);
        v.p -= unit * (w * glm::clamp(.85f * dz * inv, -.099f, .099f));
        if (v.n[1] >= 121 && foot < .25f)
            continue;
        const float shade = span * (1.f - glm::smoothstep(.50f, .90f, std::abs(dz))) *
                            glm::smoothstep(0.f, .28f, foot) * glm::smoothstep(.1f, .45f, cap);
        const F old = F(v.n[0], v.n[1], v.n[2]) / 127.f;
        const F n = glm::normalize(glm::mix(old, unit, shade));
        for (int k = 0; k < 3; ++k)
            v.n[k] = int8_t(std::lround(127.f * n[k]));
    }
    return true;
}

// Signed chainage of the lower wall. Negative stations run up the wall,
// positive ones on the pavement. Subdivide across the return, not per
// material, keeping identical intersections on shared edges.
struct Corner {
    QuayVertex v;
    float t;
};
inline float centre(float x) {
    const float d = x - 1.9f, r = std::max(2.f - std::abs(d), 0.f);
    return -188.f + .294f * x + .223f * (std::min(d, 0.f) - .125f * r * r) + .01f + 1.32f -
           1.24f * (1.f - glm::smoothstep(-4.f, .6f, x));
}
inline float ground(float x) {
    return 2.15f + .016f * x;
}
inline float station(F p) {
    const float x = p.x - 3690.f;
    return p.z - centre(x) - .65f * (p.y - ground(x));
}
inline Corner crossCut(Corner a, Corner b, float t) {
    if (a.t > b.t)
        std::swap(a, b);
    const float w = (t - a.t) / (b.t - a.t);
    a.v.p = glm::mix(a.v.p, b.v.p, w);
    for (int k = 0; k < 3; ++k)
        a.v.n[k] = int8_t(std::lround(glm::mix(float(a.v.n[k]), float(b.v.n[k]), w)));
    return {a.v, t};
}
inline QuayVertex dress(Corner a, float band) {
    auto v = a.v;
    const float x = v.p.x - 3690.f;
    const float along = glm::smoothstep(-2.15f, -.3f, x) * (1.f - glm::smoothstep(16.f, 21.f, x));
    const float inside = 1.f - glm::smoothstep(.2f, .75f, std::abs(station(v.p) - a.t));
    const float gain =
        inside * along * glm::smoothstep(-2.8f, -1.34f, a.t) * (1.f - glm::smoothstep(.15f, .7f, a.t));
    if (gain > 0.f) {
        // Splayed stone seat, sloped cap, a narrow chamfer, a vertical
        // five-decimetre plinth and the surveyed footway grade.
        const float h = a.t < -1.32f   ? .8f + (-1.32f - a.t) * .88f
                        : a.t < -.47f  ? .6f + (-.47f - a.t) * (.2f / .85f)
                        : a.t < -.325f ? .5f + (-.325f - a.t) * (.1f / .145f)
                                       : std::max(-a.t / .65f, 0.f);
        v.p.y = glm::mix(v.p.y, ground(x) + h, gain);
        v.p.z = glm::mix(v.p.z, centre(x) + a.t + .65f * h, gain);
    }
    const float zone = inside * glm::smoothstep(-2.15f, -.6f, x) * (1.f - glm::smoothstep(17.f, 21.f, x));
    if (zone > 0.f && band >= -1.32f && band < 2.4f) {
        const float slope = (centre(x + .02f) - centre(x - .02f)) * 25.f;
        const float batter = band < -.47f ? 3.60f : band < -.325f ? .8f : 0.f;
        const F old = F(v.n[0], v.n[1], v.n[2]) / 127.f;
        const F norm = band >= 0.f ? F(-.016f, 1.f, 0.f) : F(-slope - .016f * batter, batter, 1.f);
        const F n = glm::normalize(glm::mix(old, glm::normalize(norm), zone));
        for (int k = 0; k < 3; ++k)
            v.n[k] = int8_t(std::lround(127.f * n[k]));
    }
    return v;
}
inline std::vector<QuayVertex> plinth(std::span<const QuayVertex> mesh) {
    std::vector<QuayVertex> out;
    out.reserve(mesh.size() + 3500);
    using Poly = std::vector<Corner>;
    Poly upper, lower, next;
    for (size_t i = 0; i < mesh.size(); i += 3) {
        const auto f = mesh.subspan(i, 3);
        upper.clear();
        for (auto v : f) {
            const float s = station(v.p);
            const bool inside = v.p.x > 3685.f && v.p.x < 3712.f && s > -7.f && s < 6.f;
            upper.push_back({v, inside ? s : 1.f});
        }
        auto emit = [&](const Poly &poly) {
            for (size_t j = 2; j < poly.size(); ++j) {
                const auto a = poly[0], b = poly[j - 1], c = poly[j];
                const float t = (a.t + b.t + c.t) / 3.f;
                const float x = (a.v.p.x + b.v.p.x + c.v.p.x) / 3.f - 3690.f;
                const auto first = out.size();
                for (auto v : {a, b, c}) {
                    auto q = dress(v, t);
                    if (x > -.98f && x < 18.5f && t >= -1.32f && t < 2.4f &&
                        std::abs(station((a.v.p + b.v.p + c.v.p) / 3.f) - t) < .45f)
                        q.id = t < 0.f ? 20 : 5;
                    out.push_back(q);
                }
                if (out[first].p == out[first + 1].p || out[first + 1].p == out[first + 2].p ||
                    out[first + 2].p == out[first].p)
                    out.resize(first);
            }
        };
        for (float t : {-2.8f, -1.32f, -.47f, -.325f, 0.f, .7f}) {
            lower.clear();
            next.clear();
            if (upper.empty())
                break;
            auto prev = upper.back();
            for (auto v : upper) {
                if ((prev.t < t && v.t > t) || (prev.t > t && v.t < t)) {
                    auto q = crossCut(prev, v, t);
                    lower.push_back(q);
                    next.push_back(q);
                }
                if (v.t <= t)
                    lower.push_back(v);
                if (v.t >= t)
                    next.push_back(v);
                prev = v;
            }
            emit(lower);
            upper.swap(next);
        }
        emit(upper);
    }
    return out;
}
} // namespace ik::quai_louvre
