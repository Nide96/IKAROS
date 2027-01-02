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
    std::snprintf(text, sizeof text, tr("%s     Revoir en FPV", "%s     Watch again in FPV"),
                  replayKey(pad, xbox));
    // Keep the advice readable even after an incident just after takeoff.
    d.box(x - 260, h - 126, 520, 56);
    d.label(info.advice, x, h - 105, 14, Canvas::white, 1, .5f);
    d.label(text, x, h - 82, 13, Canvas::mint, 1, .5f);
}

template <class Canvas> void replayHint(Canvas &d, bool held) {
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
    std::snprintf(text, sizeof text, "%3.0f km/h", glm::length(f.a.v) * 3.6);
    d.label(text, 349, 49, 14, white, 0, 1);

    // Keep the gate and the point of contact clear. The advice describes
    // the final contact, while the stick positions and speed follow the clip.
    // Leave the bottom chevron of gate 3 visible on the held Iéna frame.
    const float left = w * .5f - 383, top = h - 106;
    d.box(left, top - 69, 766, 158);
    const float progress = float(replay.position() / replay.duration());
    const float lastSecond = float(std::max(0., 1. - 1. / replay.duration()));
    const float gx = left + 20, gy = top - 14, gw = 726;
    std::snprintf(text, sizeof text, tr("VITESSE   /   max %.0f km/h", "SPEED   /   max %.0f km/h"),
                  *std::max_element(replay.speeds.begin(), replay.speeds.end()));
    d.label(text, gx, top - 47, 12, pale, 1);
    std::snprintf(text, sizeof text,
                  tr("%.2f s avant la fin   /   %.1f m restants", "%.2f s to go   /   %.1f m left"),
                  remaining, replay.metresLeft());
    if (!english)
        std::replace(text, text + std::char_traits<char>::length(text), '.', ',');
    d.label(text, left + 383, top - 47, 13, white, 1, .5f);
    d.label(replay.duration() > 1. ? tr("Haut    Revoir à -1 s", "Up    Jump to -1 s")
                                   : tr("Haut    Début de l’extrait", "Up    Start of clip"),
            gx + gw, top - 47, 13, orange, 1, 1);
    d.box(gx, gy - 24, gw, 26, track);
    d.box(gx + gw * lastSecond, gy - 24, gw * (1 - lastSecond), 26, {.97f, .61f, .22f, .13f});
    for (int tick = 1; tick * .25 < replay.duration(); ++tick) {
        const float col = gx + gw * float(1. - tick * .25 / replay.duration());
        d.box(col, gy - (tick % 4 ? 3 : 8), 1.f, tick % 4 ? 4 : 9, {.74f, .813f, .86f, .52f});
    }
    auto xy = [&](int k) {
        return F2(gx + gw * k / replay.bins, gy - 21 * replay.speeds[k] / replay.speedScale);
    };
    for (int k = 1; k <= replay.bins; ++k)
        d.line(xy(k - 1), xy(k), 1.9f, k <= progress * replay.bins ? mint : pale);
    d.box(gx + gw * lastSecond - 1, gy - 25, 2, 28, orange);
    d.box(gx + gw * progress - 1, gy - 27, 2, 32, white);
    d.box(gx + gw * progress - 3, gy - 29, 6, 4, white);
    d.box(gx, top - 5, gw, 1, track);
    const double radius = std::hypot(info.gateX, info.gateY);
    const bool miss = radius > 1.;
    if (miss) {
        // Fit the crossing point and aperture on a common scale. Positive Y is up.
        const F2 centre{left + 61, top + 40};
        const float unit = float(39. / radius);
        const F2 hit = centre + unit * F2(float(info.gateX), float(-info.gateY));
        const auto arc = [&](int k) {
            const float a = k * 6.28318531f / 48;
            return centre + unit * F2(std::cos(a), std::sin(a));
        };
        for (int k = 0; k < 48; ++k)
            d.line(arc(k), arc(k + 1), 2.f, pale);
        d.line(hit, centre, 1.5f, orange);
        d.box(centre.x - 2, centre.y - 2, 4, 4, mint);
        d.box(hit.x - 4, hit.y - 4, 8, 8, orange);
    }
    const float messageX = left + (miss ? 118 : 20);
    if (info.offset > 0.)
        std::snprintf(text, sizeof text,
                      tr("PORTE %02d   /   %.2f m AU-DELÀ DU BORD", "GATE %02d   /   %.2f m OUTSIDE"),
                      info.gate, info.offset);
    else if (info.gate)
        std::snprintf(text, sizeof text, tr("PORTE %02d   /   %.0f km/h", "GATE %02d   /   %.0f km/h"),
                      info.gate, info.speed);
    else
        std::snprintf(text, sizeof text, tr("VOL LIBRE   /   %.0f km/h", "FREE FLIGHT   /   %.0f km/h"),
                      info.speed);
    if (!english)
        std::replace(text, text + std::char_traits<char>::length(text), '.', ',');
    d.label(text, messageX, top + 13, 13, orange);
    if (miss) {
        const auto cue = info.gateCue();
        d.label(cue.action, messageX, top + 42, 23, mint, 1);
        d.label(cue.where, messageX, top + 66, 15, white, 1);
    } else {
        d.label(info.advice, messageX, top + 42, info.advice.size() > 44 ? 16 : 18, mint, 1);
        d.label(info.reason, messageX, top + 66, 15, white, 1);
    }
    auto stick = [&](float cx, const char *name, double x, double y) {
        const float cy = top + 29;
        d.box(cx - 28, cy - 28, 56, 56, track);
        d.box(cx - 24, cy, 48, 1, pale);
        d.box(cx, cy - 24, 1, 48, pale);
        d.box(cx + 24 * float(clamp(x, -1., 1.)) - 4, cy - 24 * float(clamp(y, -1., 1.)) - 4, 8, 8, mint);
        d.label(name, cx, top + 74, 11, pale, 0, .5f);
    };
    const auto &u = replay.controls;
    stick(left + 604, tr("GAZ / LACET", "THROTTLE / YAW"), u.yaw, u.gas);
    stick(left + 707, tr("ROULIS / TANG.", "ROLL / PITCH"), u.roll, u.pitch);

    d.reticle(1);
}
} // namespace ik::gpu
