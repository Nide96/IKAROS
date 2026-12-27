#pragma once
#include "gpu/train_session.hpp"
namespace ik::gpu {
template <class Canvas>
void trainHud(Canvas &d, const Flight &, const TrainSession &session, bool paused, bool pad, bool xbox,
              float w, float h, bool showFps, float fps) {
    using C = glm::vec4;
    constexpr C deep{.019f, .048f, .098f, .94f}, dim{.067f, .124f, .19f, .92f}, ice{.59f, .83f, 1, 1},
        white{.975f, .982f, 1, 1}, mint{.35f, .987f, .784f, 1}, amber{1, .75f, .39f, 1};
    const auto &m = session.mission;
    const auto &s = m.score;
    const float mid = w * .5f, cy = h * .5f;
    const char *retry =
        pad ? (xbox ? tr("X / R    Recommencer", "X / R    Retry") : tr("Carré / R    Recommencer", "Square / R    Retry"))
            : tr("R    Recommencer", "R    Retry");
    const char *exit =
        pad ? (xbox ? tr("B    Lanceur", "B    Launcher") : tr("Rond / B    Lanceur", "Circle / B    Launcher"))
            : tr("B    Lanceur", "B    Launcher");
    char text[120];
    auto tag = [&](const char *name, float x, float y, float pt, C c, float align = 0.f) {
        d.label(name, x, y, pt, c, 1, align);
    };
    if (m.done) {
        const float x = w - 386, y = cy - 202;
        const C accent = m.interrupted() ? C{1.f, .55f, .46f, 1.f} : s.total() >= 90 ? amber : ice;
        d.box(x, y, 362, 404, deep);
        d.box(x, y, 362, 3, accent);
        tag(m.interrupted() ? tr("SCORE PARTIEL    /    SANS MÉDAILLE", "PARTIAL SCORE    /    NO MEDAL")
                            : tr("SUIVI    /    SAINT-LAZARE", "TRACKING    /    SAINT-LAZARE"),
            x + 22, y + 34, 14, accent);
        std::snprintf(text, sizeof text, "%d / 100", s.total());
        d.label(text, x + 22, y + 84, 36, white, 2);
        tag(m.medal(), x + 340, y + 80, 16, accent, 1);
        auto row = [&](int i, const char *label, int score, int max) {
            float top = y + 120 + i * 33;
            tag(label, x + 22, top, 15, white);
            d.box(x + 145, top - 9, 110, 5, dim);
            if (score)
                d.box(x + 145, top - 9, 110.f * score / max, 5, score == max ? mint : ice);
            std::snprintf(text, sizeof text, "%d / %d", score, max);
            tag(text, x + 340, top, 14, white, 1);
        };
        row(0, tr("Suivi", "Tracking"), s.tracking, 40);
        row(1, tr("Cadrage", "Framing"), s.composition, 25);
        row(2, tr("Distance", "Distance"), s.distance, 20);
        row(3, tr("Fluidité", "Smoothness"), s.smoothness, 15);
        std::snprintf(text, sizeof text, tr("Cabine en vue   %.1f / 25 s", "Cab in view   %.1f / 25 s"),
                      m.trackedTenths());
        tag(text, x + 22, y + 260, 15, mint);
        tag(m.feedback(), x + 22, y + 288, 13, ice);
        d.box(x + 22, y + 312, 318, 1, dim);
        tag(retry, x + 22, y + 348, 16, white);
        tag(exit, x + 22, y + 378, 15, white);
        return;
    }
    d.box(24, 24, 270, 69, deep);
    d.box(24, 24, 3, 69, ice);
    tag(tr("PARIS    /    SUIVI EN SPORT", "PARIS    /    SPORT TRACKING"), 39, 48, 12, ice);
    tag(tr("Départ de Saint-Lazare", "Leaving Saint-Lazare"), 39, 78, 20, white);
    if (paused) {
        d.box(mid - 200, cy - 92, 400, 184, deep);
        tag(tr("VOL EN PAUSE", "FLIGHT PAUSED"), mid, cy - 50, 18, ice, .5f);
        tag(pad ? tr("Options / Start / P    Reprendre", "Options / Start / P    Resume")
                : tr("Échap    Reprendre", "Esc    Resume"),
            mid, cy - 9, 16, white, .5f);
        tag(retry, mid, cy + 26, 15, white, .5f);
        tag(exit, mid, cy + 60, 15, white, .5f);
        return;
    }
    const float x = w - 234;
    d.box(x, 24, 210, showFps ? 157 : 127, deep);
    tag(tr("DISTANCE CIBLE    6 m", "TARGET GAP    6 m"), x + 15, 48, 12, ice);
    std::snprintf(text, sizeof text, "%.1f m", m.distance);
    tag(text, x + 15, 80, 23, std::abs(m.distance - train::gap) <= 1.5 ? mint : amber);
    auto speed = [&](float y, const char *label, double value) {
        tag(label, x + 15, y, 14, white);
        std::snprintf(text, sizeof text, "%.1f m/s", value);
        tag(text, x + 195, y, 14, ice, 1);
    };
    speed(108, tr("Train", "Train"), m.speed);
    speed(134, "Drone", m.droneSpeed);
    if (showFps) {
        std::snprintf(text, sizeof text, "%.1f FPS", fps);
        tag(text, x + 15, 164, 14, ice);
    }
    const C tone = m.visible ? mint : amber;
    for (float a : {-1.f, 1.f})
        for (float b : {-1.f, 1.f}) {
            F2 corner(mid + a * h * .23f, cy + b * h * .27f);
            for (F2 v : {F2(-a * 17, 0), F2(0, -b * 17)}) {
                d.line(corner, corner + v, 4, deep);
                d.line(corner, corner + v, 2, tone);
            }
        }
    if (session.waiting) {
        d.box(mid - 248, h - 121, 496, 97, deep);
        tag(tr("Reste à 6 m de la cabine pendant 25 s.", "Stay 6 m behind the cab for 25 s."), mid, h - 95,
            16, white, .5f);
        tag(pad ? tr("Manche droit aux 2/3 en 12 s ou flèche haut par touches.", "Right stick to 2/3 in 12 s or tap the Up key.")
                : tr("Flèche haut par touches. Maj pour affiner.", "Tap Up. Hold Shift for finer control."),
            mid, h - 69, 14, ice, .5f);
        tag(pad ? (xbox ? tr("A / Entrée    Départ", "A / Enter    Start") : tr("Croix / Entrée    Départ", "Cross / Enter    Start"))
                : tr("Entrée    Départ", "Enter    Start"),
            mid, h - 42, 16, mint, .5f);
        return;
    }
    d.box(24, h - 124, 310, 100, deep);
    if (m.elapsed < train::delay) {
        std::snprintf(text, sizeof text, tr("Départ dans %d s", "Leaving in %d s"),
                      int(std::ceil(train::delay - m.elapsed)));
        tag(text, 40, h - 94, 18, amber);
    } else
        tag(m.tip(), 40, h - 94, 17, tone);
    std::snprintf(text, sizeof text, tr("Suivi   %.1f / 25 s", "Tracked   %.1f / 25 s"), m.trackedTenths());
    tag(text, 40, h - 67, 14, white);
    const int left = int(std::ceil(std::min(train::duration - m.elapsed, train::duration - train::delay)));
    std::snprintf(text, sizeof text, tr("Reste %d s", "%d s left"), left);
    tag(text, 318, h - 67, 14, ice, 1);
    const float progress = float(std::clamp(m.elapsed - train::delay, 0., 25.));
    d.box(40, h - 48, 278, 6, dim);
    if (progress > 0)
        d.box(40, h - 48, 278 * progress / 25, 6, amber);
    if (m.tracked > 0)
        d.box(40, h - 48, 278 * float(m.tracked) / 25, 6, mint);
}
} // namespace ik::gpu
