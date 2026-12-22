#pragma once
#include "paris_birds.hpp"
#include "paris_walk.hpp"
#include "water_motion.hpp"

namespace ik::perth_life {
struct Stats {
    unsigned walkers = 0, birds = 0, boats = 0, festive = 0;
};

inline constexpr paris_birds::Flock gulls[]{
    {{65, 13, -44}, .15f, 31, 14, 8, 18, 1.1f, 5},
    {{149, 14, -176}, -.44f, 36, 22, 8, 21, .5f, 4},
    {{242, 16, 93}, .27f, 53, 24, 8, 26, 2.8f, 5},
    {{-135, 13, -80}, -.09f, 48, 21, 7, 24, .2f, 4},
};

// Taper at both the waterline and the bow. All models point down local +Z.
inline void hullShell(Mesh &m, F center, float length, float beam, float deck, F paint) {
    auto point = [&](F2 section, float side, float h) {
        return center + F(.5f * beam * side * section.y * (.58f + .42f * h), (deck + .65f) * h - .65f,
                          .5f * length * section.x);
    };
    for (unsigned j = 1; j < std::size(sections); ++j) {
        F2 a = sections[j - 1], b = sections[j];
        m.quad(point(a, 1, 1), point(a, -1, 1), point(b, -1, 1), point(b, 1, 1), ivory);
        for (float sign : {-1.f, 1.f}) {
            m.quad(point(a, sign, 0), point(b, sign, 0), point(b, sign, .78f), point(a, sign, .78f), paint);
            m.quad(point(a, sign, .78f), point(b, sign, .78f), point(b, sign, 1), point(a, sign, 1), ivory);
        }
    }
    for (F2 end : {sections[0], sections[4]})
        m.quad(point(end, 1, 0), point(end, -1, 0), point(end, -1, 1), point(end, 1, 1), paint);
}

// Twin hulls, low green belt, panoramic cabin, pilothouse and roof vents.
inline Mesh shuttle(bool detail) {
    Mesh m;
    F green = fleet[0].paint, glass(.065, .135, .18);
    for (float sign : {-1.f, 1.f})
        hullShell(m, sign * 2.12f * X, 21.f, 1.36f, 1.1f, ink);
    m.box({0, 1.06, -.46}, {5.62, .39, 18.1}, green);
    m.box({0, 1.65, -.41}, {5.06, .84, 15.6}, ivory);
    m.box({0, 2.68, -.41}, {5.01, 1.24, 15.55}, glass, 1);
    m.box({0, 3.34, -.41}, {5.35, .22, 16.3}, green);
    m.box({0, 3.52, -.41}, {5.45, .17, 16.35}, ivory);
    m.box({0, 4.12, 4.8}, {3.55, 1.1, 3.42}, glass, 1);
    m.box({0, 4.75, 4.8}, {3.9, .18, 3.7}, ivory);
    if (!detail)
        return m;
    for (float sign : {-1.f, 1.f}) {
        for (int j = -5; j <= 5; ++j)
            m.box({sign * 2.51f, 2.68, j * 1.53f - .41f}, {.085, 1.21, .095}, ivory);
        for (int j = 0; j < 11; ++j)
            m.tubeBetween({sign * 2.75, 1.25, 8.27 - j * 1.74}, {sign * 2.75, 2.2, 8.27 - j * 1.74}, .035f,
                          chrome, 5);
        m.tubeBetween({sign * 2.75, 2.2, -9.14}, {sign * 2.75, 2.2, 8.28}, .05f, chrome, 5);
        m.box({sign * 1.8, 4.11, 6.46}, {.095, 1.12, .14}, ivory);
        m.box({sign * 1.81, 4.63, 6.48}, {.14, .12, .16}, sign < 0.f ? red : cyan, 8);
        for (float z : {-5.6f, -2.6f, .4f}) {
            m.box({sign * 1.6f, 3.78, z}, {1.09, .38, 1.51}, chrome);
            m.disk({sign * 1.6f, 3.98, z}, .41f, .06f, slate, 10);
        }
        m.band({sign * 2.57, 1.64, -6.73}, U, Z, .20f, .33f, amber, 0, 14);
    }
    m.tubeBetween({0, 4.8, 4.3}, {0, 6.35, 4.3}, .063f, chrome, 6);
    m.box({0, 5.84, 4.3}, {1.57, .15, .16}, ivory);
    m.box({0, 6.35, 4.3}, {.16, .15, .16}, ivory, 8);
    return m;
}

inline Mesh yacht(F paint, bool detail) {
    Mesh m;
    hullShell(m, F(0), 11.f, 3.36f, .78f, paint);
    m.box({0, 1, -.46}, {2.01, .53, 3.75}, ivory);
    m.box({0, 1.21, -.46}, {2.04, .24, 3.27}, ink, 1);
    m.box({0, 1.36, -.46}, {2.1, .12, 3.45}, ivory);
    m.tubeBetween({0, 1.35, .68}, mast, .096f, chrome, 6, 0, .055f);
    m.tubeBetween(base, boom, .06f, chrome, 5);
    // Separate jib and broad mainsail. Camber each panel along its chord.
    for (bool jib : {false, true}) {
        F peak = sailPeak(jib);
        auto edge = [&](float t) { return glm::mix(sailFoot(jib, t), peak, .32f); };
        int n = detail ? 6 : 2;
        for (int j = 0; j < n; ++j) {
            float a = float(j) / n, b = float(j + 1) / n;
            F p = edge(a), q = edge(b);
            m.tri(p, q, peak, jib ? paint : ivory);
            m.quad(peak + (p - peak) / .68f, peak + (q - peak) / .68f, q, p, jib ? ivory : paint);
        }
    }
    if (detail) {
        for (float s : {-1.f, 1.f}) {
            m.tubeBetween({s * 1.43f, .78, -.21}, mast, .017f, slate, 4);
            m.tubeBetween({s * 1.2f, .78, -2.86}, {s * 1.2f, 1.2, -2.86}, .09f, chrome, 6);
        }
        m.tri(mast, mast - U * .42f, mast - Z * 1.1f - U * .14f, paint);
    }
    return m;
}

inline const Mesh &vessel(unsigned i, bool detail) {
    static const auto models = [] {
        std::array<std::array<Mesh, 2>, std::size(fleet)> out;
        for (unsigned j = 0; j < out.size(); ++j)
            for (int k = 0; k < 2; ++k)
                out[j][k] = j == 0 ? shuttle(k) : yacht(fleet[j].paint, k);
        return out;
    }();
    return models[i][detail];
}

inline void gull(Mesh &m, const paris_birds::Pose &pose, bool detail) {
    F p = pose.center, x = pose.right, y = pose.up, z = pose.forward;
    F white(.97, .97, .95), grey(.74, .79, .84);
    F head = p + .171f * z + .053f * y;
    m.tubeBetween(p - .195f * z, p, .025f, white, 5, 0, .063f);
    m.tubeBetween(p, head, .063f, white, 5, 0, .035f);
    if (detail)
        m.tubeBetween(head, head + .065f * z - .012f * y, .015f, red, 4, 0, .003f);
    for (float s : {-1.f, 1.f}) {
        auto wing = [&](float a) { return s * cosf(a) * x + sinf(a) * y; };
        F wrist = p + .252f * wing(pose.shoulder) + .049f * z;
        F outer = wrist + .21f * wing(pose.wrist) - .073f * z;
        m.quad(p + .055f * z, wrist, wrist - .135f * z, p - .123f * z, grey);
        m.quad(wrist, outer, outer - .081f * z, wrist - .135f * z, white);
        m.tri(outer, outer - .081f * z, outer + .11f * wing(pose.wrist) - .107f * z, ink);
        m.tri(p - .095f * z, p - .25f * z + .067f * s * x, p - .275f * z, grey);
    }
}

// A string of gold and turquoise stars fixed to the Swan side of the
// footbridge. Anchor heights follow the IKP1 rail, clear of the race gates.
inline void lights(Mesh &m, double t, int quality) {
    constexpr F posts[]{{56, 6.66, -81.79}, {61, 6.85, -81.37}, {66, 6.99, -81.35}, {71, 7.07, -81.75},
                        {76, 7.11, -82.44}, {81, 7.1, -82.61},  {86, 7.03, -82.38}};
    for (unsigned j = 1; j < std::size(posts); ++j) {
        F a = posts[j - 1], b = posts[j], side = glm::normalize(b - a);
        auto cable = [&](float u) { return glm::mix(a, b, u) - U * (1.45f * u * (1.f - u)); };
        F gold(1, .71, .21);
        int n = quality ? 8 : 4;
        for (int k = 1; k <= n; ++k) {
            F p = cable(float(k - 1) / n), q = cable(float(k) / n);
            m.quad(p, q, q + .043f * U, p + .043f * U, gold, 8);
            if (quality && k != n / 2)
                m.box(q, F(.11f), k % 2 ? ivory : cyan, 8);
        }
        F center = cable(.5f) - .31f * U;
        F lamp = (j % 2 ? gold : cyan) * (1.f + .11f * sinf(float(fmod(t, 6.)) * float(pi / 3.) + j));
        auto tip = [&](int k) {
            float a = float(k * pi / 5.);
            return center + (k % 2 ? .14f : .32f) * (sinf(a) * side + cosf(a) * U);
        };
        for (int k = 0; k < 10; ++k)
            m.tri(center, tip(k), tip(k + 1), lamp, 8);
    }
}

inline unsigned walkers(Mesh &mesh, F eye, F view, double t, F2 sky, int quality,
                        const paris_walk::Aircraft &drone = {}, ActorRange routes = {}) {
    unsigned count = 0;
    float range = walkRange(quality);
    visit(
        eye, t, range,
        [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
            F d = p.point - eye;
            if (d.x * view.x + d.z * view.z > -10.f - .38f * glm::length(d)) {
                paris_walk::drawWalker(mesh, eye, p, range, walk, seed, sky.x > .43f, quality, covered,
                                       drone);
                ++count;
            }
        },
        routes);
    return count;
}

inline Stats waterfront(Mesh &people, std::array<glm::vec4, 4> &wakes, int &wakeCount, F eye, F view,
                        double t, F2 sky, int quality, bool christmas) {
    Stats stats;
    auto visible = [&](F p, float limit, float margin) {
        F d = p - eye;
        float d2 = glm::dot(d, d);
        // The river reflection shares only the horizontal camera cone.
        return d2 < limit * limit && d.x * view.x + d.z * view.z > -margin - .38f * sqrtf(d2);
    };
    float range = 72.f + 39.f * quality;
    for (const auto &site : gulls) {
        if (!visible(site.origin, range + site.length + 6.f, site.length + 17.f))
            continue;
        for (int j = 0; j < site.count; ++j) {
            auto pose = paris_birds::pose(site, j, t, eye);
            if (visible(pose.center, range, 10.f)) {
                gull(people, pose, quality && glm::length(pose.center - eye) < 52.f);
                ++stats.birds;
            }
        }
    }
    for (unsigned i = 0; i < std::size(fleet); ++i) {
        auto [p, pose] = vesselPose(i, t, sky.x);
        F axis = pose[2];
        if (!visible(p, 490.f + 215.f * quality, 85.f))
            continue;
        float dist = glm::length(p - eye);
        const Mesh &model = vessel(i, dist < 75.f + 51.f * quality);
        unsigned first = people.v.size();
        for (auto v : model.v)
            people.add(p + pose * v.p, pose * v.n, v.c, v.mat);
        for (auto index : model.idx)
            people.idx.push_back(first + index);
        if (christmas && i == 0 && dist < 175.f) {
            // Light the ferry's roof edge. The cabin glass and both navigation
            // lights retain their own materials, including during showers.
            auto mark = people.idx.size();
            for (float sign : {-1.f, 1.f}) {
                F a(sign * 2.74f, 3.46f, -8.5f), b(sign * 2.74f, 3.46f, 7.68f);
                F lo = p + pose * a, hi = p + pose * b, stripe = pose[1] * .081f;
                people.quad(lo, hi, hi + stripe, lo + stripe, F(1, .71, .21), 8);
                if (quality && dist < 105.f)
                    for (int j = 0; j < 17; ++j)
                        people.box(glm::mix(lo, hi, j / 16.f), F(.14f), j % 2 ? ivory : cyan, 8, pose);
            }
            stats.festive += unsigned((people.idx.size() - mark) / 3);
        }
        if (dist < 410.f && wakeCount < int(wakes.size()))
            wakes[wakeCount++] = {p.x, p.z, axis.x, axis.z};
        ++stats.boats;
    }
    if (christmas && visible({71, 7, -82}, 151.f + quality * 52.f, 44.f)) {
        auto first = people.idx.size();
        lights(people, t, quality);
        stats.festive += unsigned((people.idx.size() - first) / 3);
    }
    return stats;
}

inline Stats append(Mesh &people, std::array<glm::vec4, 4> &wakes, int &wakeCount, F eye, F view, double t,
                    F2 sky, int quality, bool christmas) {
    unsigned count = walkers(people, eye, view, t, sky, quality);
    auto stats = waterfront(people, wakes, wakeCount, eye, view, t, sky, quality, christmas);
    stats.walkers = count;
    return stats;
}
} // namespace ik::perth_life
