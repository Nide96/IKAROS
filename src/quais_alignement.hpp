#pragma once
#include "quais_profils.hpp"
#include <span>

// Included after QuayVertex. Fit the original terrain before separating
// landing contacts from the visible surface. Never change the triangle count.
namespace ik::quais_profils {
inline bool fit(unsigned block, std::span<QuayVertex> vertices) {
    // These surveyed reaches end before the Pont Neuf cut and the ramp
    // above Petit-Pont. Never apply the local section to a replacement tile.
    const bool low = block == 2028;
    if (!low && block != 2223 && block != 2224)
        return false;
    const auto expected = low ? 0x1991bacfu : block == 2223 ? 0x707eee74u : 0xa7093daau;
    if (vertices.size() != (low ? 6609u : block == 2223 ? 7608u : 2496u) ||
        crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) != expected)
        return false;
    const auto &bank = low ? galant : petitPont;
    const auto sat = [](float t) { return std::clamp(t, 0.f, 1.f); };
    const F stone = glm::normalize(F(-bank.slope - bank.batter * bank.grade, bank.batter, 1));
    const F paving = glm::normalize(F(-bank.grade - .006f * bank.slope, 1, .006f));

    // The survey cut seven short returns across a metre cell. Projecting
    // these corners directly onto the coping would fold their thin faces.
    // Slide them along the bank, keeping the inside corners on the wall.
    struct Return {
        float x, slide, lift;
    };
    constexpr Return cuts[] = {
        {3636.813f, -.021f, -.65f}, {3655.2122f, .123f, 0.f}, {3661.7732f, -.145f, 0.f},
        {3691.336f, -.080f, .65f}, {3693.7505f, .045f, -.65f},
        {4115.1743f, -.064f, .65f}, {4124.926f, -.123f, 0.f}};
    for (size_t j = 0; j < vertices.size(); j += 3) {
        auto tri = vertices.subspan(j, 3);
        float weights[3]{};
        bool wall = false;
        for (int i = 0; i < 3; ++i) {
            F &p = tri[i].p;
            const float x = p.x;
            if (x <= bank.first || x >= bank.last)
                continue;
            const float r = p.z - bank.rim(x);
            const float longitudinal = sat((x - bank.first) * .2f) * sat((bank.last - x) * .2f) *
                            sat(((low ? 4.f : 6.5f) - r) / 1.5f);
            // Maintain a gentle crossfall behind the low quay where the
            // walk rises to the garden. Leave the nearby root beds fixed.
            const float w = longitudinal * (low ? sat(r + 3.75f) : sat((r + 2.7f) / .70f));
            if (!w)
                continue;
            weights[i] = w;
            const float y = bank.level(x);
            const bool side = low ? p.y < 0.f : r > .41f || p.y < y - .8f;
            wall |= side;
            float target = side ? std::min(p.y, y - .30f) : y - .006f * r;
            float slide = 0;
            if (x != std::floor(x))
                for (auto cut : cuts)
                    if (x == cut.x) {
                        slide = cut.slide;
                        target += cut.lift;
                        break;
                    }
            // Keep 4% transverse spread to retain the winding at the lip.
            // Both Petit-Pont tiles keep their shared edge at x=4096.
            const float across = low ? longitudinal * sat((r + 1.6f) / .4f) : w;
            const float shift = across * ((y - target) * bank.batter - .96f * r);
            float dx = slide - (low ? .49f : .43f) * shift;
            if (!low)
                dx *= sat(std::abs(x - 4096.f) * .5f);
            p += F(dx, w * (target - p.y), shift + bank.slope * dx);
        }
        // Split the lighting normals at the same crease as the two planes.
        // Leave the original finish at the transitions into adjoining streets.
        const bool inside = std::min({weights[0], weights[1], weights[2]}) == 1.f;
        for (int i = 0; i < 3; ++i) {
            if (!weights[i])
                continue;
            auto &v = tri[i];
            const F n(v.n[0], v.n[1], v.n[2]);
            F direction = glm::normalize(glm::mix(n, 127.f * (wall ? stone : paving), weights[i]));
            for (int k = 0; k < 3; ++k)
                v.n[k] = int8_t(std::lround(127.f * direction[k]));
            if (inside)
                v.id = wall ? 20 : 5;
        }
    }
    return true;
}
} // namespace ik::quais_profils
