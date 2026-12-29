#pragma once
#include "passport.hpp"
#include <cstdio>

namespace ik::gpu {
// All four result cards leave a free strip below y = centre + 249.
// Use the same coordinates on the smallest logical canvas (982 × 660).
template <class Canvas>
void rewardHud(Canvas &d, const passport::Reward &r, float w, float h) {
    if (!r.active())
        return;
    using C = glm::vec4;
    constexpr C panel{.018f, .063f, .095f, .97f}, rail{.18f, .285f, .35f, 1},
        white{.975f, .982f, 1, 1}, mint{.35f, .987f, .784f, 1}, gold{1, .81f, .31f, 1};
    const auto rgb = passport::Profile::insignia[r.rank];
    const C badge{(rgb >> 16) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, 1};
    const C accent = r.promoted ? gold : badge;
    const float x = w * .5f - 290, y = h * .5f + 259;
    d.box(x, y, 580, 58, panel);
    d.box(x, y, 3, 58, accent);
    d.label(r.promoted ? "PROMOTION" : tr("PASSEPORT", "PASSPORT"), x + 20, y + 21, 12, accent, 1);
    d.label(r.title(), x + 20, y + 44, 18, white, 1);
    for (int i = 0; i < int(passport::Profile::thresholds.size()); ++i) {
        const float dx = x + 115 + i * 8;
        d.line({dx, y + 22}, {dx + 5, y + 12}, 3, i <= r.rank ? badge : rail);
    }

    char count[64];
    std::snprintf(count, sizeof count, "%d / %d", r.completed, passport::Profile::total);
    d.label(count, x + 193, y + 24, 15, white, 1);
    if (r.rank + 1 == passport::Profile::ace)
        std::snprintf(count, sizeof count, tr("Collection 0.54 · %d restants", "0.54 set · %d left"), r.next - r.completed);
    else if (r.next)
        std::snprintf(count, sizeof count, tr("Prochain grade à %d", "Next rank at %d"), r.next);
    else
        std::snprintf(count, sizeof count, "%s", tr("Grade maximal", "Highest rank"));
    d.label(count, x + 405, y + 24, 13, accent, 1, 1);
    d.box(x + 193, y + 38, 212, 4, rail);
    d.box(x + 193, y + 38, 212.f * r.completed / passport::Profile::total, 4, accent);

    const C tint = r.medal == Medal::Gold   ? gold
                   : r.medal == Medal::Silver ? C{.81f, .88f, .96f, 1}
                   : r.medal == Medal::Bronze ? C{1, .65f, .41f, 1}
                                              : mint;
    d.box(x + 430, y + 12, 1, 34, rail);
    d.label(r.first ? tr("1re RÉUSSITE", "FIRST CLEAR") : tr("CET ESSAI", "THIS RUN"),
            x + 559, y + 21, 12, white, 1, 1);
    d.label(medalName(r.medal), x + 559, y + 44, 18, tint, 1, 1);
}
} // namespace ik::gpu
