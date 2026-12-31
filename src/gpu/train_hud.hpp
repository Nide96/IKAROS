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
    const char *retry = pad ? (xbox ? tr("X / R    Recommencer", "X / R    Retry")
                                    : tr("Carré / R    Recommencer", "Square / R    Retry"))
                            : tr("R    Recommencer", "R    Retry");
    const char *exit = pad ? (xbox ? tr("B    Lanceur", "B    Launcher")
                                   : tr("Rond / B    Lanceur", "Circle / B    Launcher"))
                           : tr("B    Lanceur", "B    Launcher");
    if (m.elevated && !session.launched)
        exit =
            pad ? (xbox ? tr("B    Quitter", "B    Exit") : tr("Rond / B    Quitter", "Circle / B    Exit"))
                : tr("B    Quitter", "B    Exit");
    char text[120];
    auto tag = [&](const char *name, float x, float y, float pt, C c, float align = 0.f) {
        d.label(name, x, y, pt, c, 1, align);
    };
    const char *replayKey = pad ? (xbox ? "Y" : "Triangle") : tr("Espace", "Space");
    if (session.reviewing) {
        d.box(24, 24, 279, 69, deep);
        d.box(24, 24, 3, 69, mint);
        tag(tr("M2    /    RELECTURE", "M2    /    REPLAY"), 39, 48, 12, mint);
        std::snprintf(text, sizeof text, tr("Record    %d / 100", "Best    %d / 100"), session.best.score);
        tag(text, 39, 78, 20, white);
        const float left = mid - 281;
        d.box(left, h - 113, 562, 89, deep);
        tag(paused ? tr("EN PAUSE", "PAUSED") : tr("Barbès à La Chapelle", "Barbès to La Chapelle"),
            left + 18, h - 87, 15, paused ? amber : white);
        std::snprintf(text, sizeof text, "%.1f / %.1f s", session.cursor, session.duration());
        tag(text, left + 544, h - 87, 14, ice, 1);
        d.box(left + 18, h - 74, 526, 4, dim);
        d.box(left + 18, h - 74, 526 * float(session.cursor / session.duration()), 4, mint);
        tag(pad ? (paused ? tr("Start   Reprendre", "Start   Resume") : "Start   Pause")
                : (paused ? tr("P   Reprendre", "P   Resume") : "P   Pause"), left + 18, h - 44, 14, white);
        tag(tr("Gauche / Droite    5 s", "Left / Right    5 s"), mid, h - 44, 14, ice, .5f);
        std::snprintf(text, sizeof text, tr("%s   Retour", "%s   Back"), replayKey);
        tag(text, left + 544, h - 44, 14, white, 1);
        return;
    }
    auto reviewHint = [&](float x, float y) {
        std::snprintf(text, sizeof text, tr("%s    Revoir le record", "%s    Watch best flight"), replayKey);
        tag(text, x, y, 15, mint);
    };
    if (m.done) {
        const float x = w - 386, y = cy - (m.elevated ? 232 : 202);
        const C accent = m.interrupted() ? C{1.f, .55f, .46f, 1.f} : s.total() >= 90 ? amber : ice;
        d.box(x, y, 362, m.elevated ? 464 : 404, deep);
        d.box(x, y, 362, 3, accent);
        tag(m.interrupted() ? tr("SCORE PARTIEL    /    SANS MÉDAILLE", "PARTIAL SCORE    /    NO MEDAL")
            : m.elevated    ? tr("M2    /    DERNIÈRE RAME", "M2    /    LAST TRAIN")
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
        row(2, m.elevated ? tr("Continuité", "Continuity") : tr("Distance", "Distance"), s.distance, 20);
        row(3, tr("Fluidité", "Smoothness"), s.smoothness, 15);
        if (m.elevated)
            std::snprintf(text, sizeof text,
                          tr("Cabine en vue   %.1f / %.1f s", "Cab in view   %.1f / %.1f s"),
                          m.trackedTenths(), std::floor(m.take() * 10.) / 10.);
        else
            std::snprintf(text, sizeof text, tr("Cabine en vue   %.1f / 25 s", "Cab in view   %.1f / 25 s"),
                          m.trackedTenths());
        tag(text, x + 22, y + 260, 15, mint);
        tag(m.feedback(), x + 22, y + 288, 13, ice);
        d.box(x + 22, y + 312, 318, 1, dim);
        if (m.elevated) {
            if (session.recordError)
                tag(tr("Enregistrement impossible", "Could not save result"), x + 22, y + 342, 15, amber);
            else if (session.reviewable()) {
                std::snprintf(text, sizeof text, session.improved ? tr("Nouveau record    %d / 100", "New best    %d / 100")
                                                                  : tr("Record    %d / 100", "Best    %d / 100"),
                              session.best.score);
                tag(text, x + 22, y + 342, 15, session.improved ? amber : ice);
            } else
                tag(tr("Aucun record", "No best flight yet"), x + 22, y + 342, 15, ice);
            if (session.reviewable())
                reviewHint(x + 22, y + 374);
        }
        tag(retry, x + 22, y + (m.elevated ? 406 : 348), 16, white);
        tag(exit, x + 22, y + (m.elevated ? 438 : 378), 15, white);
        return;
    }
    d.box(24, 24, 270, 69, deep);
    d.box(24, 24, 3, 69, ice);
    tag(m.elevated ? tr("M2    /    SUIVI EN SPORT", "M2    /    SPORT TRACKING")
                   : tr("PARIS    /    SUIVI EN SPORT", "PARIS    /    SPORT TRACKING"),
        39, 48, 12, ice);
    tag(m.elevated ? tr("Dernière rame", "Last train") : tr("Départ de Saint-Lazare", "Leaving Saint-Lazare"),
        39, 78, 20, white);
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
        if (session.reviewable()) {
            d.box(24, 103, 270, 69, deep);
            std::snprintf(text, sizeof text, tr("Record    %d / 100", "Best    %d / 100"), session.best.score);
            tag(text, 39, 128, 15, ice);
            reviewHint(39, 154);
        }
        d.box(mid - 248, h - 121, 496, 97, deep);
        tag(m.elevated ? tr("Barbès à La Chapelle    /    Garde la rame en vue.",
                            "Barbès to La Chapelle    /    Keep the train in sight.")
                       : tr("Reste à 6 m de la cabine pendant 25 s.", "Stay 6 m behind the cab for 25 s."),
            mid, h - 95, 16, white, .5f);
        tag(m.elevated ? tr("Anticipe la courbe et le freinage en station.",
                            "Anticipate the curve and brake before the platform.")
            : pad ? tr("Manche droit aux 2/3 en 12 s ou flèche haut par touches.",
                       "Right stick to 2/3 in 12 s or tap the Up key.")
                  : tr("Flèche haut par touches. Maj pour affiner.", "Tap Up. Hold Shift for finer control."),
            mid, h - 69, 14, ice, .5f);
        tag(pad ? (xbox ? tr("A / Entrée    Départ", "A / Enter    Start")
                        : tr("Croix / Entrée    Départ", "Cross / Enter    Start"))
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
    if (m.elevated)
        std::snprintf(text, sizeof text, tr("Suivi   %.1f s", "Tracked   %.1f s"), m.trackedTenths());
    else
        std::snprintf(text, sizeof text, tr("Suivi   %.1f / 25 s", "Tracked   %.1f / 25 s"),
                      m.trackedTenths());
    tag(text, 40, h - 67, 14, white);
    const int left = int(std::ceil(std::min(m.endTime() - m.elapsed, m.take())));
    std::snprintf(text, sizeof text, tr("Reste %d s", "%d s left"), left);
    tag(text, 318, h - 67, 14, ice, 1);
    const float progress = float(std::clamp(m.elapsed - train::delay, 0., m.take()));
    d.box(40, h - 48, 278, 6, dim);
    if (progress > 0)
        d.box(40, h - 48, 278 * progress / float(m.take()), 6, amber);
    if (m.tracked > 0)
        d.box(40, h - 48, 278 * float(m.tracked) / float(m.take()), 6, mint);
}
} // namespace ik::gpu
