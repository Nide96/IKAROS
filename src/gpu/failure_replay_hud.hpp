#pragma once
#include "gpu/failure_replay.hpp"
#include <cstdio>

namespace ik::gpu {
inline const char *replayKey(bool pad, bool xbox) {
    return !pad   ? tr("Espace", "Space")
           : xbox ? tr("Y / Espace", "Y / Space")
                  : tr("Triangle / Espace", "Triangle / Space");
}

template <class Canvas>
void replayPrompt(Canvas &d, const Incident &info, bool pad, bool xbox, float x, float h) {
    char text[96];
    std::snprintf(text, sizeof text, tr("%s     Revoir en FPV", "%s     Watch again in FPV"), replayKey(pad, xbox));
    // Keep the advice readable even after an incident just after takeoff.
    d.box(x - 260, h - 126, 520, 56);
    d.label(info.advice, x, h - 105, 14, Canvas::white, 1, .5f);
    d.label(text, x, h - 82, 13, Canvas::mint, 1, .5f);
}

template <class Canvas>
void replayHint(Canvas &d, bool held) {
    d.label(review_controls::hint(held), 40, 76, 13, Canvas::white, 1);
}

template <class Canvas>
void replayHud(Canvas &d, const FailureReplay &replay, bool pad, bool xbox, float w, float h) {
    constexpr auto mint = Canvas::mint, white = Canvas::white, pale = Canvas::pale, orange = Canvas::orange;
    constexpr glm::vec4 track{.13f, .22f, .26f, .96f};
    const auto &info = replay.info;
    char text[128];
    std::snprintf(text, sizeof text, tr("%s     Passer", "%s     Skip"), replayKey(pad, xbox));
    d.box(w - 268, 24, 244, 40);
    d.label(text, w - 146, 49, 14, mint, 1, .5f);

    if (replay.pending()) {
        d.box(w * .5f - 215, h - 93, 430, 69);
        d.label(info.reason, w * .5f, h - 65, 18, orange, 1, .5f);
        d.label(tr("Relecture automatique", "Automatic replay"), w * .5f, h - 41, 14, white, 1, .5f);
        return;
    }
    const double remaining = replay.duration() - replay.position();
    const auto &f = replay.shown;
    d.box(24, 24, 342, 67);
    d.box(24, 24, 3, 67, mint);
    d.label(tr("RELECTURE FPV", "FPV REPLAY"), 40, 49, 14, mint, 1);
    replayHint(d, replay.held());
    std::snprintf(text, sizeof text, "-%.1f s    %3.0f km/h", remaining, glm::length(f.a.v) * 3.6);
    d.label(text, 349, 49, 14, white, 0, 1);

    // Keep the gate and the point of contact clear. The advice describes
    // the final contact, while the stick positions and speed follow the clip.
    const float left = w * .5f - 383, top = h - 132;
    d.box(left, top, 766, 108);
    if (info.offset > 0.)
        std::snprintf(text, sizeof text,
                      tr("PORTE %02d   /   ÉCART AU BORD  %.2f m   /   %.0f km/h",
                         "GATE %02d   /   OUTSIDE BY  %.2f m   /   %.0f km/h"),
                      info.gate, info.offset, info.speed);
    else if (info.gate)
        std::snprintf(text, sizeof text, tr("PORTE %02d   /   %.0f km/h", "GATE %02d   /   %.0f km/h"),
                      info.gate, info.speed);
    else
        std::snprintf(text, sizeof text, tr("VOL LIBRE   /   %.0f km/h", "FREE FLIGHT   /   %.0f km/h"),
                      info.speed);
    d.label(text, left + 20, top + 24, 13, orange);
    d.label(info.reason, left + 20, top + 53, 21, white, 1);
    d.label(info.advice, left + 20, top + 83, 15, mint, 1);
    auto stick = [&](float cx, const char *name, double x, double y) {
        const float cy = top + 41;
        d.box(cx - 28, cy - 28, 56, 56, track);
        d.box(cx - 24, cy, 48, 1, pale);
        d.box(cx, cy - 24, 1, 48, pale);
        d.box(cx + 24 * float(clamp(x, -1., 1.)) - 4, cy - 24 * float(clamp(y, -1., 1.)) - 4, 8, 8, mint);
        d.label(name, cx, top + 88, 11, pale, 0, .5f);
    };
    const auto &u = replay.controls;
    stick(left + 604, tr("GAZ / LACET", "THROTTLE / YAW"), u.yaw, u.gas);
    stick(left + 707, tr("ROULIS / TANG.", "ROLL / PITCH"), u.roll, u.pitch);
    d.box(left, top + 104, 766, 4, track);
    d.box(left, top + 104, 766 * float(replay.position() / replay.duration()), 4, mint);
    d.reticle(1);
}
} // namespace ik::gpu
