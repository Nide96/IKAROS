#pragma once
#include "mesh.hpp"

namespace ik::paris_birds {
// Local metric coordinates. The entire flight envelope including the escape
// climb is checked against the Paris chart offline, never in the worker.
struct Flock {
    F origin;
    float heading, length, width, dive, period, start;
    int count;
};
inline constexpr Flock sites[]{
    {{147, 18, -319}, -.78f, 35, 21, 7, 17, 1.1f, 5},  // Pont d'Iéna
    {{2815, 23, -870}, .463f, 31, 15, 5, 16, 2.2f, 4}, // Tuileries, rue de Rivoli
    {{2950, 49, -842}, .463f, 33, 18, 5, 18, .4f, 3},  // Toits de Rivoli
    {{3497, 17, -150}, .35f, 34, 20, 6, 16, 3.8f, 5},  // Pont des Arts
    {{4270, 22, 410}, .463f, 30, 18, 5, 15, 5.2f, 4},  // Parvis de Notre-Dame
    {{-205, 28, 78}, -.63f, 36, 20, 6, 18, 2.6f, 3},   // Bir-Hakeim
    {{3310, 18, -458}, .36f, 30, 17, 5, 16, 1.8f, 4},  // Cour Napoléon
    {{2555, 18, -530}, .46f, 36, 22, 7, 17, 4.7f, 5},  // Passerelle Léopold-Sédar-Senghor
    {{3076, 48, -1555}, .46f, 32, 18, 6, 16, .9f, 3},  // Toits de l'Opéra
    {{4007, 60, 1207}, .32f, 28, 17, 5, 14, 3.1f, 4},  // Place du Panthéon
};

struct Pose {
    F center, forward, right, up;
    float shoulder, wrist;
};

inline Pose pose(const Flock &site, int i, double t, F eye) {
    // Stagger the birds along a shared ellipse. The two shallow dives per lap
    // are at the ends, well away from the crown of the bridge.
    const F axis = radial(site.heading), side(-axis.z, 0, axis.x);
    float phase = float(fmod(t * (2 * pi / site.period), 2 * pi)) + site.start - .164f * i;
    float c = cosf(phase), s = sinf(phase);
    float lane = (i % 2 ? 1.f : -1.f) * (.44f * i);
    float a = site.length + lane, b = site.width + lane;
    F p = site.origin + axis * (a * c) + side * (b * s);
    p.y += .44f * sinf(phase + 2.3f * i) - site.dive * c * c;
    F tangent = side * (b * c) - axis * (a * s);
    tangent.y = 2.f * site.dive * c * s + .44f * cosf(phase + 2.3f * i);

    // Reproducible proximity response without storing per-frame state.
    F delta = p - eye;
    float distance = glm::length(delta);
    float u = clamp((20.f - distance) / 17.f, 0.f, 1.f);
    float flee = u * u * (3.f - 2.f * u);
    F escape = U * (2.6f + .28f * i) + .1f * F(delta.x, 0, delta.z);
    p += flee * escape;
    // Differentiate the offset at a fixed eye position so the bird pitches
    // into the climb and levels out gradually even on a paused replay.
    float slope = -6.f * u * (1.f - u) * glm::dot(delta, tangent) / (17.f * max(.1f, distance));
    tangent += slope * escape + (.1f * flee) * F(tangent.x, 0, tangent.z);
    F front = glm::normalize(tangent);
    F right = glm::normalize(glm::cross(U, front)), top = glm::cross(front, right);
    float bank = atan2f(a * b * sq(2 * pi / site.period), gravity * glm::length(tangent));
    F tilted = right * cosf(bank) + top * sinf(bank);

    // Glide downhill, resume the power stroke as the flock levels out.
    float flap = float(fmod(t * (6.1 + .21 * i) * 2 * pi, 2 * pi)) + 1.53f * i;
    float power = float(sm(-.27, .08, front.y)) * (1.f - flee) + flee;
    return {p,
            front,
            tilted,
            glm::cross(front, tilted),
            .09f + power * (.13f + .78f * sinf(flap)),
            .03f + power * (1.07f * sinf(flap - .57f) - .1f)};
}

// Metres. A small tapered body with a green collar, slate flight feathers,
// two dark wing bars and an articulated wrist. Both views use this same mesh.
inline void pigeon(Mesh &m, const Pose &bird, float shade, bool detail) {
    const F gray = F(.49, .54, .60) * shade, dark = gray * .38f, neck(.12, .29, .29);
    const F p = bird.center, x = bird.right, y = bird.up, z = bird.forward;
    const F breast = p + .083f * z + .01f * y;
    const F rump = p - .098f * z;
    if (detail) {
        F crown = breast + .043f * y + .05f * z;
        m.tubeBetween(rump, p, .021f, gray, 6, 0, .051f);
        m.tubeBetween(p, breast, .051f, gray * .81f, 6, 0, .039f);
        m.tubeBetween(breast, crown, .037f, neck, 6, 0, .027f);
        m.tubeBetween(crown - z * .019f, crown + z * .025f, .028f, dark, 6, 0, .019f);
        m.tubeBetween(crown + z * .025f, crown + z * .047f - y * .005f, .009f, ivory, 4, 0, .002f);
    } else {
        F top = p + .05f * y, bottom = p - .05f * y, head = breast + .073f * z + .033f * y;
        for (float sign : {-1.f, 1.f}) {
            F flank = p + (.047f * sign) * x;
            m.tri(flank, top, head, dark);
            m.tri(flank, bottom, head, gray);
            m.tri(flank, top, rump, gray);
            m.tri(flank, bottom, rump, gray);
        }
    }
    F tail = p - z * .19f;
    if (detail) {
        F band = tail + .023f * z;
        m.quad(rump - .021f * x, rump + .021f * x, band + .04f * x, band - .04f * x, gray * .72f);
        m.quad(band - .04f * x, band + .04f * x, tail + .045f * x, tail - .045f * x, dark);
    } else
        m.quad(rump - .021f * x, rump + .021f * x, tail + .045f * x, tail - .045f * x, dark);
    for (float sign : {-1.f, 1.f}) {
        F lateral = x * sign;
        auto arm = [&](float angle) { return lateral * cosf(angle) + y * sinf(angle); };
        F elbow = p + arm(bird.shoulder) * .155f;
        F tip = elbow + arm(bird.wrist) * .186f;
        F a = p + .061f * z, b = p - .08f * z;
        F c = elbow + .074f * z, d = elbow - .06f * z;
        if (detail) {
            F prevA = a, prevB = b;
            bool bar = false;
            for (float u : {.51f, .60f, .78f, .87f, 1.f}) {
                F nextA = glm::mix(a, c, u), nextB = glm::mix(b, d, u);
                m.quad(prevA, nextA, nextB, prevB, bar ? dark : gray);
                prevA = nextA;
                prevB = nextB;
                bar = !bar;
            }
            F outer = arm(bird.wrist);
            F mid = elbow + .124f * outer;
            m.quad(c, mid + .048f * z, mid - .052f * z, d, dark * 1.24f);
            for (int j = 0; j < 4; ++j) {
                F root = mid + (.048f - .025f * j) * z;
                F end = tip + (.032f - .019f * j) * z - (.006f * j) * outer;
                m.quad(root, end, end - .015f * z, root - .025f * z, dark);
            }
        } else {
            m.quad(a, c, d, b, gray);
            m.quad(c, tip + .021f * z, tip - .027f * z, d, dark);
        }
    }
}

inline void append(Mesh &mesh, F eye, double t, int quality) {
    float limit = quality == 0 ? 72.f : quality == 1 ? 118.f : 168.f;
    for (auto &site : sites) {
        if (glm::length(site.origin - eye) > limit + site.length + 6.f)
            continue;
        for (int i = 0; i < site.count; ++i) {
            auto bird = pose(site, i, t, eye);
            float distance = glm::length(bird.center - eye);
            // Taper the silhouette on both clipping boundaries. Scale the
            // finished mesh so tiny feathers never generate zero normals.
            float scale = float(sm(2.5, 5., distance) * sm(limit, limit - 16.f, distance));
            if (scale < .015f)
                continue;
            size_t first = mesh.v.size();
            pigeon(mesh, bird, .85f + .31f * float(unit(748 + i)), distance < 22.f + 7.f * quality);
            if (scale < 1.f)
                for (size_t j = first; j < mesh.v.size(); ++j)
                    mesh.v[j].p = bird.center + scale * (mesh.v[j].p - bird.center);
        }
    }
}
} // namespace ik::paris_birds
