#pragma once
#include "quais_margelles.hpp"
#include "quais_profils.hpp"
#include "paris_walk.hpp"

namespace ik::quais_margelles {
inline void ironwork(Mesh &m, const Fittings &f) {
    const auto &r = reaches[f.bank];
    auto place = [&](F p) { return r.at(p.x, p.z, p.y); };
    const F oxide{.289, .176, .099}, iron{.164, .157, .139}, steel{.364, .373, .352};
    ladder(f, [&](F a, F b, float radius, Iron part) {
        F tint = part == Iron::Plate ? oxide : part == Iron::Rung ? steel : iron;
        // The lowest rungs are stained below the splash line.
        if (part == Iron::Rung)
            tint = glm::mix(iron, steel, glm::smoothstep(.06f, .82f, a.y));
        m.tubeBetween(place(a), place(b), radius, tint, part == Iron::Plate ? 10 : 8, 4);
    });
    const F along = -r.sign * r.axis(), out = -r.inward();
    for (float station : {f.left, f.right}) {
        F centre = place(ringCentre(r, station)), pin = centre + ringRadius * U;
        // Taper both edges of the collar. The worn chamfer catches the
        // skylight even when the wall faces away from the setting sun.
        m.tubeBetween(pin - .085f * out, pin - .05f * out, .079f, oxide, 18, 0, .075f);
        m.tubeBetween(pin - .05f * out, pin - .042f * out, .075f, iron * 1.24f, 18, 0, .062f);
        m.tubeBetween(pin - .048f * out, pin + .029f * out, .035f, iron, 14, 4);
        m.tubeBetween(pin + .029f * out, pin + .035f * out, .036f, oxide * 1.18f, 12, 0, .029f);
        m.tubeBetween(pin + .035f * out, pin + .038f * out, .022f, iron * 1.32f, 6, 4, .019f);
        // A round section on both sides of the eye, even from the water.
        constexpr unsigned sides = 8, segments = 32;
        unsigned start = m.v.size();
        for (unsigned i = 0; i < segments; ++i) {
            float t = float(2 * pi * i / segments);
            F radial = cosf(t) * along + sinf(t) * U;
            F hub = centre + ringRadius * radial;
            for (unsigned j = 0; j < sides; ++j) {
                float a = float(2 * pi * j / sides);
                F normal = cosf(a) * radial + sinf(a) * out;
                // Rubbed on the outside, oxidised beneath the hinge.
                float wear = .5f + .5f * cosf(a + .31f);
                F tint = glm::mix(iron, oxide, .23f + .28f * sinf(3.f*t) * cosf(4.f*t));
                tint *= (.79f + .41f * wear) * (1.f - .34f * glm::smoothstep(.72f, 1.f, sinf(t)));
                m.add(hub + ringBar * normal, normal, tint, 4);
                unsigned x = start + sides * i, y = start + sides * ((i + 1) % segments);
                unsigned k = (j + 1) % sides;
                m.face(x + j, y + j, y + k);
                m.face(x + j, y + k, x + k);
            }
        }
    }
}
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
            F c = limestone * (.91f + .17f * float(unit(seed + 1)));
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
                    // A broad water mark breaks over wetter blocks. Keep
                    // the physical joints and the outer top course dry.
                    const float rise = .94f + .43f * float(noise(.24 * v.p.x, .24 * v.p.z)) +
                                       .26f * (float(unit(seed + 3)) - .5f);
                    v.c = glm::mix(algae, c, glm::smoothstep(.043f, rise, v.p.y));
                }
            }
            start = end;
        }
    }
    m.quad(r.at(0, .021f, -.41), r.at(len, .021f, -.41), r.at(len, .021f, .34), r.at(0, .021f, .34), algae);
    for (const auto &f : fittings)
        if (&r == &reaches[f.bank])
            ironwork(m, f);
    return m;
}
// Small tufts use the horizontal mortar beds of quayStone (43.6 cm).
// Start below the stone surface so that no free blade floats over a joint.
// The tips and the darker folded bases share vertices, including in the mirror.
inline Mesh herbs(const quais_profils::Bank &bank) {
    Mesh result;
    const bool low = !bank.grade;
    const F along = glm::normalize(F(1, 0, bank.slope));
    const F out = glm::cross(along, U);
    unsigned seed = unsigned(bank.origin.x);
    auto pick = [&] { return float(unit(++seed)); };
    for (float x = bank.first + 7.f; x < bank.last - 6.f; x += 1.1f + 2.4f * pick()) {
        const float level = bank.level(x);
        const bool crest = pick() < .34f;
        const int row = 2 + int(pick() * (low ? 3 : 15));
        const float y = crest ? level - .034f : .436f * row;
        // The narrow residual of the height field grows with depth.
        float z = crest ? bank.rim(x) - .18f : bank.face(x, y) + .014f * (level - y) - .048f;
        F root(x, y, z);
        const bool broad = !crest && pick() < .32f;
        const float scale = .11f + .13f * pick();
        const int count = 5 + int(5.f * pick());
        const F green = glm::mix(F(.158f,.254f,.115f), F(.368f,.41f,.145f), pick());
        for (int k = 0; k < count; ++k) {
            float lean = 2.f * pick() - 1.f;
            const F base = root + along * (.088f * lean);
            const float size = scale * (.65f + .6f * pick());
            const F bow = out * (crest ? .021f : .103f) + size * (.29f * lean * along + .37f * U);
            const float reach = .41f + .3f * pick(), rise = broad ? -.46f : .49f + .31f * pick();
            const F tip = base + bow + size * (lean * .57f * along + reach * out + rise * U);
            const float width = .008f + .009f * pick();
            const F across = width * (along + (.5f - pick()) * out);
            const F n = glm::normalize(out + .72f * lean * along + (.3f + pick()) * U);
            const F tint = green * (.78f + .37f * pick());
            const F blade = across * (broad ? 1.72f : .52f);
            unsigned i = result.add(base - across, n, .34f * tint);
            result.add(base + across, n, .34f * tint);
            result.add(base + bow - blade, n, .89f * tint);
            result.add(base + bow + blade, n, tint);
            result.add(tip, n, 1.24f * tint);
            result.face(i, i + 1, i + 2);
            result.face(i + 2, i + 1, i + 3);
            result.face(i + 2, i + 3, i + 4);
        }
    }
    return result;
}
inline void append(Mesh &mesh, F eye) {
    static const auto bank = [] {
        std::array<Mesh, reaches.size()> result;
        for (unsigned i = 0; i < result.size(); ++i)
            result[i] = stones(reaches[i]);
        return result;
    }();
    auto copy = [&](const Mesh &m) {
        unsigned base = mesh.v.size();
        mesh.v.insert(mesh.v.end(), m.v.begin(), m.v.end());
        for (unsigned j : m.idx)
            mesh.idx.push_back(base + j);
    };
    for (unsigned i = 0; i < bank.size(); ++i) {
        const auto &r = reaches[i];
        if (glm::distance(eye, (r.p + r.q) * .5f) > r.length() * .5f + 199.f)
            continue;
        copy(bank[i]);
    }
    // Both patches are immutable and small. Outside the local reach
    // there is no geometry to stream or include in the moving shadow map.
    if (glm::distance(eye, quais_profils::galant.origin) < 121.f) {
        static const Mesh low = herbs(quais_profils::galant);
        copy(low);
    }
    if (glm::distance(eye, quais_profils::petitPont.origin) < 121.f) {
        static const Mesh high = herbs(quais_profils::petitPont);
        copy(high);
    }
}
} // namespace ik::quais_margelles
