#pragma once
#include "trial_ghost.hpp"

namespace ik::trial {
// The bearing is relative to the airframe. The sight is relative to the
// actual FPV lens (bank, camera pitch, pilot head movement and active FOV).
// Both renderers use positive clip W in front and positive Y upwards.
struct Sight {
    F2 ndc{};
    bool front = false;
    int side = 0;
    explicit Sight(const M &vp, V point) {
        const auto clip = vp * glm::vec4(F(point), 1.f);
        if (!(clip.w > .15f) || !std::isfinite(clip.w))
            return;
        ndc = F2(clip.x, -clip.y) / clip.w;
        front = std::isfinite(ndc.x) && std::isfinite(ndc.y);
        if (front && std::abs(ndc.x) > .045f)
            side = ndc.x > 0.f ? 1 : -1;
    }
    bool visible() const { return front && abs(ndc.x) <= 1.f && abs(ndc.y) <= 1.f; }

    // A gate fills the lens as the drone crosses it. Mute the last few
    // centimetres instead of flashing a contrary direction for a frame.
    static float opacity(const CircuitCue &cue) {
        return cue.waypoint || cue.bend || abs(cue.turn) > 125. ? 1.f : float(sm(.8, 2.4, cue.gap));
    }
    const char *label(const CircuitCue &cue) const {
        // Preserve the pilot's advance warning, even while the next point
        // is on the other side of the glass. It is not a steering arrow.
        if (cue.bend || abs(cue.turn) > 125.)
            return cue.steering();
        if (opacity(cue) == 0.f)
            return "";
        if (!front || (!visible() && !side))
            return tr("Hors champ", "Out of view");
        if (side > 0)
            return cue.waypoint ? tr("Repère à droite", "Point right") : tr("Porte à droite", "Gate right");
        if (side < 0)
            return cue.waypoint ? tr("Repère à gauche", "Point left") : tr("Porte à gauche", "Gate left");
        return cue.crossing() ? tr("Survole la rue", "Cross the street") : tr("Dans l’axe", "On axis");
    }

    // Only the intermediate path points need a symbol. Actual gates already
    // have a rim. Fade the two open brackets clear of panels and the reticle.
    template <class UI>
    void waypoint(UI &ui, F2 size, glm::vec4 color, glm::vec4 shadow) const {
        if (!visible())
            return;
        const F2 half = .5f * size, offset = ndc * half, p = half + offset;
        const float alpha = float(sm(32., 48., glm::length(offset)) *
                                  sm(32., 52., half.x - abs(offset.x)) *
                                  sm(174., 192., half.y - abs(offset.y)));
        if (alpha <= 0.f)
            return;
        for (float border : {1.f, 0.f}) {
            auto tint = border ? shadow : color;
            tint.a *= alpha;
            for (float sign : {-1.f, 1.f}) {
                const float x = p.x + sign * 8.f;
                ui.box(x - 1 - border, p.y - 5 - border, 2 + 2 * border, 10 + 2 * border, tint);
                for (float end : {-1.f, 1.f})
                    ui.box(x - sign * 3 - 2 - border, p.y + end * 4 - 1 - border,
                           4 + 2 * border, 2 + 2 * border, tint);
            }
        }
    }
};
} // namespace ik::trial
