#pragma once
#include "quais_margelles.hpp"
#include "paris_walk.hpp"

namespace ik::quais_margelles {
inline Mesh stones(const Reach &r) {
    Mesh m;
    const float len = r.length();
    auto stone = [&](float l, float h, float depth, float y) { return r.at(l, depth, r.height(l) - h + y); };
    const F joint{.316, .289, .247}, limestone{.604, .559, .476}, algae{.184, .203, .157};
    auto p = [&](float u, float v, float h) { return stone(u, h, v, 0.f); };
    m.quad(p(0, .026, 0), p(len, .026, 0), r.at(len, .026, -.4), r.at(0, .026, -.4), joint);
    m.quad(p(0, r.width, .014), p(len, r.width, .014), p(len, .026, .014), p(0, .026, .014), joint);
    m.quad(p(0, r.width, 0), p(len, r.width, 0), r.at(len, r.width, -.4), r.at(0, r.width, -.4), joint);
    for (float end : {0.f, len})
        m.quad(p(end, 0, 0), p(end, r.width, 0), r.at(end, r.width, -.4), r.at(end, 0, -.4),
               limestone * .83f);
    // Staggered joints and a continuous damp band down to the actual waterline.
    for (int j = 0; j < 5; ++j) {
        float hi = j == 0 ? 0.f : .26f + (j - 1) * .413f, lo = j == 0 ? .26f : hi + .413f;
        float start = 0;
        for (int i = 0; start < len; ++i) {
            unsigned seed = 111 * i + 197 * j;
            float end = std::min(len, start + ((i == 0 && j % 2) ? .56f : 1.17f + .56f * float(unit(seed))));
            if (len - end < .24f)
                end = len;
            float l = start + .006f, k = end - .006f;
            F c = limestone * (.93f + .13f * float(unit(seed + 1)));
            if (!j) {
                // Darker, worn arris at the river and narrower inner stones.
                float strip = r.width * .329f;
                m.quad(p(l, 0, .033), p(k, 0, .033), p(k, .046, 0), p(l, .046, 0), c * .79f, 12);
                m.quad(p(l, .046, 0), p(k, .046, 0), p(k, strip, 0), p(l, strip, 0), c * .931f, 12);
                float mid = strip + (r.width - strip) * .53f;
                m.quad(p(l, strip + .014f, 0), p(k, strip + .014f, 0), p(k, mid, 0), p(l, mid, 0), c * .818f,
                       12);
                m.quad(p(l, mid + .014f, 0), p(k, mid + .014f, 0), p(k, r.width, 0), p(l, r.width, 0),
                       c * .754f, 12);
            }
            float d = j ? .016f : 0;
            auto at = [&](float u, float height) {
                F a = p(u, d, height);
                a.y = std::max(-.20f, a.y);
                return a;
            };
            F q = at(l, lo - .005f), b = at(k, lo - .005f), a = at(l, j ? hi : .033f),
              z = at(k, j ? hi : .033f);
            if (a.y > -.196f && z.y > -.196f) {
                auto first = m.v.size();
                m.quad(q, b, z, a, c, 12);
                for (auto u = first; u < m.v.size(); ++u) {
                    auto &v = m.v[u];
                    v.c = glm::mix(algae, c, glm::smoothstep(.043f, 1.43f, v.p.y));
                }
            }
            start = end;
        }
    }
    m.quad(r.at(0, .021f, -.41), r.at(len, .021f, -.41), r.at(len, .021f, .34), r.at(0, .021f, .34), algae);
    return m;
}
inline void append(Mesh &mesh, F eye) {
    static const auto bank = [] {
        std::array<Mesh, reaches.size()> result;
        for (unsigned i = 0; i < result.size(); ++i)
            result[i] = stones(reaches[i]);
        return result;
    }();
    for (unsigned i = 0; i < bank.size(); ++i) {
        const auto &r = reaches[i];
        if (glm::distance(eye, (r.p + r.q) * .5f) > r.length() * .5f + 199.f)
            continue;
        const Mesh &m = bank[i];
        unsigned base = mesh.v.size();
        mesh.v.insert(mesh.v.end(), m.v.begin(), m.v.end());
        for (unsigned j : m.idx)
            mesh.idx.push_back(base + j);
    }
}
} // namespace ik::quais_margelles
