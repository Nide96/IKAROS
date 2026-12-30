#pragma once
#include "perth.hpp"
#include <glm/gtc/packing.hpp>

// Geometry for the Paris instancing pass. The original, closed IKS3 volumes
// still serve the 480 Hz flight contacts. Never put leaf cards in the BVH.
namespace ik::canopy {
constexpr F U{0, 1, 0};
constexpr unsigned firstSpray = 32;
// Each form owns its crown and bark, but shares an existing alpha atlas.
// Reuse the lobed, compound and broad leaf families, never the shop layers.
struct Form {
    F leaf, wood;
    unsigned mask;
    float fork, spread, rise, shoulder, lean, drop, plume;
};
constexpr Form forms[]{
    {{107, 141, 72}, {133, 123, 102}, 0, 3.21f, 1.01f, 1.14f, .29f, .31f, .08f, 1.04f}, // plane
    {{81, 118, 63}, {95, 78, 62}, 1, 2.75f, .99f, 1.32f, -.06f, .15f, .42f, 1.04f},     // horse chestnut
    {{126, 150, 71}, {103, 94, 72}, 2, 2.68f, .80f, 1.22f, -.17f, .09f, .13f, .98f},    // lime
    {{112, 140, 64}, {106, 96, 79}, 0, 2.53f, .92f, 1.47f, -.12f, .22f, .05f, 1.01f},   // maple
    {{109, 146, 82}, {95, 89, 75}, 1, 2.88f, 1.08f, 1.51f, .32f, .43f, .57f, .91f},     // pagoda
    {{97, 129, 67}, {103, 72, 61}, 2, 2.14f, 1.03f, 1.71f, .22f, .39f, .34f, .94f},     // Prunus
    {{119, 143, 69}, {139, 129, 109}, 0, 3.39f, .90f, 1.03f, .11f, .47f, .02f, .99f},   // upright plane
};
constexpr unsigned shapes = std::size(forms);
inline unsigned shape(unsigned genus, F root) {
    // Separate plane silhouettes within the long alignments on the Seine.
    // Stable across sessions, culls, shadow passes and district reordering.
    if (genus == 0) {
        uint32_t h = uint32_t(int(root.x * 32.f)) * 0x9e3779b1u;
        h ^= uint32_t(int(root.z * 32.f)) * 0x85ebca6bu;
        if ((h ^ (h >> 16)) & 1u)
            return 6;
    }
    return genus;
}
constexpr unsigned genus(unsigned k) {
    return k == 6 ? 0u : k;
}

// Low towpath on the south side of the Square du Vert-Galant only.
// The opposite row and the higher plane trees of Pont Neuf stay intact.
inline bool vertGalant(F p) {
    if (p.x < 3625.f || p.x > 3720.f || p.y > 3.f)
        return false;
    return std::abs(p.z + 16.f - .8f * (p.x - 3700.f)) < 4.f;
}

struct Branches {
    std::vector<QuayVertex> vertices;
    uint32_t seed;
    unsigned type;
    bool near;
    float unit() {
        seed = 1664525u * seed + 1013904223u;
        return float(seed >> 8) * (1.f / 16777216.f);
    }
    float signedUnit() { return 2.f * unit() - 1.f; }
    static F radial(float a) { return {std::cos(a), 0.f, std::sin(a)}; }
    static QuayVertex vertex(F p, F n, F color, float u, float v, unsigned kind, float radius) {
        QuayVertex q{};
        q.p = p;
        for (int i = 0; i < 3; ++i) {
            q.n[i] = int8_t(std::round(127.f * n[i]));
            q.rgb[i] = uint8_t(clamp(color[i], 0.f, 255.f));
        }
        q.uv[0] = glm::packHalf1x16(u);
        q.uv[1] = glm::packHalf1x16(v);
        q.id = uint8_t(kind);
        q.params = uint8_t(std::round(255.f * radius));
        return q;
    }
    void quad(QuayVertex a, QuayVertex b, QuayVertex c, QuayVertex d) {
        vertices.insert(vertices.end(), {a, b, c, c, b, d});
    }

    F bark() const { return forms[type].wood; }

    // Buttresses are flutes in the surface of the bole, not separate
    // sticks. The trunk narrows to the reference radius above the flare.
    void trunk(F joint) {
        constexpr int sides = 14;
        auto point = [&](int i, int ring) {
            float u = float(i) / sides;
            float a = u * 6.2831853f;
            F n = radial(a);
            float ridge = .48f + .29f * std::sin(5.f * a + .2f) + .23f * std::cos(3.f * a);
            const F center[] = {F(.01f, -.43f, 0), F(0, .27f, 0), F(-.014f, .66f, .02f),
                                F(.028f, 1.56f, .03f), joint};
            const float radii[] = {.38f + .23f * ridge, .293f + .15f * ridge, .224f + .042f * ridge, .22f,
                                   .184f};
            F p = center[ring] + n * radii[ring];
            // Avoid an abrupt horizontal collar above the roots.
            if (ring == 1 || ring == 2)
                p.y += .18f * (ridge - .48f);
            F color = bark() * ((.86f + .18f * ridge) * (.69f + .31f * clamp(p.y, 0.f, 1.f)));
            return vertex(p, n, color, u, p.y * .41f, genus(type), radii[ring]);
        };
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < sides; ++i)
                quad(point(i, j), point(i + 1, j), point(i, j + 1), point(i + 1, j + 1));
    }

    void join(const QuayVertex *lo, int lower, const QuayVertex *hi, int upper) {
        for (int i = 0, k = 0; i < lower || k < upper;) {
            const auto &a = lo[i], &b = hi[k];
            if ((i + 1) * upper <= (k + 1) * lower)
                vertices.insert(vertices.end(), {a, lo[++i], b});
            else
                vertices.insert(vertices.end(), {b, a, hi[++k]});
        }
    }

    // Paris close mesh. Follow five uneven root ridges from just below the
    // paving to the first fork. The radial normals also drive the measured
    // girth in shapeTree, so bake crevice shading into the wood instead.
    void parisTrunk(F joint) {
        // A wide, rounded shoulder on each side of the root, undercut at the
        // valley. Keep the high angular resolution below knee height.
        constexpr int around[] = {25, 25, 25, 9, 10, 10, 9};
        constexpr float profile[] = {1.f, .60f, .15f, .09f, .53f};
        constexpr int rings = std::size(around);
        const F bow = radial(1.39f + 2.4f * type);
        const F offset(joint.x, 0.f, joint.z);
        QuayVertex grid[rings][26];
        for (int j = 0; j < rings; ++j) {
            for (int i = 0; i <= around[j]; ++i) {
                const int k = i % around[j];
                const float a = 6.2831853f * k / around[j], phase = .79f * type;
                const float wave = std::sin(a * 2.f + phase);
                const float strength = .81f + .19f * std::cos(a * 3.f - phase);
                const float ridge = j < 3 ? profile[k % 5] * strength : .5f + .5f * wave;
                const F center[] = {F(.01f, -.43f, 0),
                                    F(0, .065f + .024f * wave + .084f * ridge, 0),
                                    F(-.01f, .16f + .197f * ridge, .01f),
                                    F(0.f, .74f + .105f * wave, 0.f) + .024f * bow + .079f * offset,
                                    1.30f * U + .054f * bow + .21f * offset,
                                    joint - (.32f + .07f * wave) * U - .23f * offset,
                                    joint + (.081f * wave + .041f * std::cos(3.f * a)) * U};
                const float collar = .5f + .5f * std::cos(3.f * a + phase);
                const float radii[] = {.314f + .481f * ridge * ridge,
                                       .294f + .425f * ridge * ridge,
                                       .265f + .147f * ridge,
                                       .222f + .019f * ridge,
                                       .22f,
                                       .186f + .015f * collar,
                                       .178f + .029f * collar};
                const float flare = clamp(1.f - center[j].y, 0.f, 1.f);
                // The exposed roots turn out from the flutes, then dip
                // into the ground. Vary their run independently of girth.
                const float twist = j < 3 ? (.17f - .065f * j) * std::sin(a + phase) : 0.f;
                const F n = radial(a + .074f * wave + .095f * flare + twist);
                const F p = center[j] + n * radii[j];
                const float shade = .98f + .05f * wave + flare * (.41f * ridge - .38f) -
                                    .21f * clamp(1.f - p.y / .19f, 0.f, 1.f) -
                                    (j >= 5 ? .19f * (1.f - collar) : 0.f);
                grid[j][i] =
                    vertex(p, n, bark() * shade, float(i) / around[j], p.y * .41f, genus(type), radii[j]);
            }
        }
        // Join unequal loops by advancing the next angle in either ring.
        // At the seam position and normal repeat exactly, while u reaches one.
        for (int j = 0; j + 1 < rings; ++j)
            join(grid[j], around[j], grid[j + 1], around[j + 1]);
        // Close the collar underneath the narrower leading stem, visible
        // when diving through the crown. Its centre has no radial offset.
        constexpr int last = rings - 1;
        const auto cap = vertex(joint, U, bark() * .72f, .5f, joint.y * .41f, genus(type), .004f);
        for (int i = 0; i < around[last]; ++i)
            vertices.insert(vertices.end(), {grid[last][i], grid[last][i + 1], cap});
    }

    // The width channel lets a single mesh follow the measured girth of
    // individual trees. A continuous UV along the bark avoids sliding in wind.
    void stem(F a, F b, float r0, float r1, int sides) {
        F axis = glm::normalize(b - a);
        F x = glm::normalize(glm::cross(axis, abs(axis.y) > .89f ? F(0, 0, 1) : U));
        F z = glm::cross(x, axis);
        F wood = bark();
        auto ring = [&](int i, F p, float r) {
            float u = float(i) / float(sides);
            F n = x * std::cos(u * 6.2831853f) + z * std::sin(u * 6.2831853f);
            // Old planes have pale patches. Undersides of branches collect
            // more occlusion than the lit bark along their ridges.
            F tint = wood * (.954f + .108f * n.y + .055f * std::cos(18.84956f * u));
            return vertex(p + n * r, n, tint, u, p.y * .41f, genus(type), r);
        };
        for (int i = 0; i < sides; i++)
            quad(ring(i, a, r0), ring(i + 1, a, r0), ring(i, b, r1), ring(i + 1, b, r1));
    }

    // Sweep one continuous tapered limb through the fork. Using three
    // sides on the four fine twigs pays for the extra ring on the bough.
    // The branch carries the same UV seam and frame through both bends.
    void bough(F base, F bend, F end, float t) {
        const F pull = bend - glm::mix(base, end, .48f);
        const F path[] = {base, glm::mix(base, bend, .56f) + .033f * pull, bend, end};
        const float width[] = {.151f - .054f * t, .121f - .04f * t, .091f - .022f * t, .043f};
        constexpr int sides[] = {4, 4, 3, 3};
        F along = glm::normalize(end - base);
        F x = glm::normalize(glm::cross(along, abs(along.y) > .89f ? F(0, 0, 1) : U));
        QuayVertex ring[4][5];
        float v = base.y * .41f;
        for (int j = 0; j < 4; ++j) {
            F axis = glm::normalize(path[std::min(j + 1, 3)] - path[std::max(j - 1, 0)]);
            x = glm::normalize(x - axis * glm::dot(axis, x));
            F z = glm::cross(x, axis);
            if (j)
                v += .54f * glm::length(path[j] - path[j - 1]);
            for (int i = 0; i <= sides[j]; ++i) {
                float u = float(i) / sides[j], a = i == sides[j] ? 0.f : u * 6.2831853f;
                F n = x * std::cos(a) + z * std::sin(a);
                F tint = bark() * ((j ? .962f : .76f) + .135f * n.y);
                ring[j][i] = vertex(path[j] + n * width[j], n, tint, u, v, genus(type), width[j]);
            }
        }
        for (int j = 0; j < 3; ++j)
            join(ring[j], sides[j], ring[j + 1], sides[j + 1]);
    }

    // Anchor each spray at the actual end of a twig. Its normals describe
    // the crown volume, never the plane of the cutout. The silhouettes stay
    // fixed in object space, including in the Seine and in the shadow pass.
    void spray(F origin, F out, F side, float spread, float length, F green, float roll = 0.f,
               float phase = 0.f) {
        F tip = origin + out * length;
        F across = side * spread;
        auto point = [&](float u, float v) {
            F p = glm::mix(origin, tip, v) + across * (u * 2.f - 1.f);
            F n = glm::normalize(p - F(0, 6.17f, 0) + out * .85f);
            float light = .63f + .31f * v + .048f * (p.y - 5.f);
            if (roll != 0.f) {
                // Cup the outer pair of corners around the shoot. The
                // midpoint of the lower edge stays attached to its twig.
                float edge = (2.f * u - 1.f) * roll;
                p += glm::cross(out, across) * (edge * v);
                F lobe = glm::normalize(p - origin + .57f * out);
                n = glm::normalize(n + .68f * lobe);
                light *= .96f + .11f * edge;
            }
            return vertex(p, n, green * light, u, v, firstSpray + forms[type].mask, phase);
        };
        quad(point(0, 0), point(1, 0), point(0, 1), point(1, 1));
    }

    void grow() {
        const Form &form = forms[type];
        const float width = form.spread, fork = form.fork;
        const F drift = radial(.71f + 1.44f * type) * form.lean;
        const F joint = fork * U + .46f * drift + .063f * radial(1.8f * type);
        const F leader = F(-.13f, 5.6f, .06f) + .58f * drift;
        if (near)
            parisTrunk(joint);
        else
            stem(F(0, -.43f, 0), joint, .25f, .186f, 5);
        // Tuck the leader beneath the uneven collar instead of butting
        // two bright horizontal edges against each other at the fork.
        stem(joint - .158f * U, leader, .184f, .09f, near ? 7 : 4);
        const int count = 10;
        for (int j = 0; j < count; ++j) {
            float a = 2.399963f * j + signedUnit() * .26f;
            F d = radial(a), side(-d.z, 0, d.x);
            bool top = j == count - 1;
            float t = float(j) / (count - 1);
            F base = glm::mix(joint, leader, .5f * (t + t * t)) - (.104f * (1.f - t)) * U;
            // The broad trees carry heavier lateral boughs and lower tips.
            // Alternate short and long sweeps to break up the helical outline.
            float profile = std::sqrt(1.f - t * t);
            if (type == 2 || type == 6)
                profile *= 1.f - .24f * t;
            if (type == 1 || type == 5)
                profile *= .88f + .29f * std::sin(t * 3.1f);
            // The same side of each branch fan grows into the light.
            // Retain a high central shoot on limes and upright planes.
            const float fan = std::cos(2.f * a + 1.21f * type);
            const float extension = type == 2 || type == 6 ? .08f : .19f;
            float reach =
                top ? .20f : width * (1.90f + .37f * signedUnit()) * profile * (1.f + extension * fan);
            float height =
                top ? 7.89f : glm::mix(fork + form.rise, 7.44f, t) + .37f * signedUnit() + .26f * fan;
            F end = d * reach + height * U + drift * (.4f + .7f * t);
            F bend = glm::mix(base, end, .48f) + side * (.325f * signedUnit()) + d * (.76f * form.shoulder) +
                     U * (.196f * std::sin(a * 3.4f) + form.drop * (1.f - t) * .35f);
            if (near)
                bough(base, bend, end, t);
            else {
                stem(base, bend, .142f - .05f * t, .089f - .022f * t, 3);
                stem(bend, end, .092f - .022f * t, .043f, 3);
            }
            // Both levels use the same origins, colours and axes. No card
            // pops and no change of random sequence when the wood simplifies.
            for (int k = 0; k < 4; ++k) {
                float turn = (k - 1.5f) * .98f + signedUnit() * .36f;
                F lateral = radial(a + turn);
                F anchor = k == 3 ? bend : end;
                float rise = top ? .90f : (k == 3 ? .74f : k == 0 ? .25f : k == 1 ? .38f : 1.04f) + .40f * t;
                if (!top && k < 2)
                    rise -= form.drop * (1.f - t);
                F direction =
                    glm::normalize(lateral * (top ? .63f : width) + U * (rise + .21f * signedUnit()));
                F start = anchor + direction * (top ? .34f : .42f + .29f * unit());
                if (near)
                    stem(anchor, start, .051f, .022f, 3);
                else {
                    // A triangular rib is enough at subpixel diameters.
                    F r = glm::normalize(glm::cross(direction, side)) * .051f;
                    F wood(105, 92, 76);
                    F n = glm::normalize(r);
                    vertices.push_back(vertex(anchor - r, -n, wood, 0, 0, genus(type), .051f));
                    vertices.push_back(vertex(anchor + r, n, wood, 1, 0, genus(type), .051f));
                    vertices.push_back(vertex(start, n, wood, .5f, 1, genus(type), .02f));
                }
                float tilt = signedUnit() * 1.45f;
                F x = glm::normalize(glm::cross(direction, U)), y = glm::cross(direction, x);
                float size = top ? 1.90f + .15f * signedUnit() : form.plume * (1.68f + .29f * signedUnit());
                const float flush = clamp((t - .35f) + .47f * signedUnit(), 0.f, 1.f);
                F tint = form.leaf * (.91f + .12f * t + .145f * signedUnit()) + flush * F(14, 7, -4);
                // Keep neighbouring sprays in a coherent colour family. Cool
                // the inner twigs and warm the exposed rim, identical at both LODs.
                const float exposure =
                    clamp((reach - .8f) * .52f + .7f * t - (k == 3 ? .68f : 0.f), 0.f, 1.f);
                tint += glm::mix(F(-13, -5, 6), F(11, 5, -4), exposure);
                // Uneven lobes leave skylights between neighbouring fans.
                // Balance their projected area without adding leaf cards.
                const float roll = .31f * std::cos(2.4f * j + .77f * k + type);
                tint = glm::mix(tint, F(104, 127, 79), .12f);
                F crossbar = x * std::cos(tilt) + y * std::sin(tilt);
                // The radius byte is free on leaves. Interleave phases by
                // a step coprime to 255, identical at both LODs.
                const int index = 2 * (j * 4 + k);
                auto phase = [](int i) { return float((i * 157 + 47) % 255) / 255.f; };
                spray(start, direction, crossbar, size * .62f, size, tint, roll, phase(index));
                F axis = glm::normalize(direction + (k % 2 == 0 ? .42f : -.42f) * x + (.30f + .16f * t) * U);
                F across = glm::normalize(glm::cross(axis, crossbar));
                spray(start, axis, across, size * .55f, size * (.89f - .23f * roll), tint * 1.04f, -roll,
                      phase(index + 1));
            }
        }
    }
};
inline std::vector<QuayVertex> tree(unsigned type, bool detailed) {
    Branches model{{}, 29357u + type * 337u, type, detailed};
    model.grow();
    // One affine rescale above the girth ring. Never split the lower
    // edge of a spray across the breakpoint, as that pulls the midpoint
    // away from its twig, especially on nearly vertical fans.
    float top = 0.f;
    for (const auto &v : model.vertices)
        top = max(top, v.p.y);
    constexpr float ring = 1.30f;
    const float stretch = (10.f - ring) / (top - ring);
    for (auto &v : model.vertices)
        if (v.p.y > ring)
            v.p.y = ring + (v.p.y - ring) * stretch;
    return std::move(model.vertices);
}
} // namespace ik::canopy
