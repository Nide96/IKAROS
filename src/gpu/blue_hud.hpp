#pragma once
#include "gpu/blue_session.hpp"

namespace ik::gpu {
// Draw only on the preview. The photographed frame bypasses this whole pass.
template <class Canvas>
void photoHud(Canvas &d, const Flight &f, const PhotoSession &session, bool paused, bool pad, bool xbox,
              float w, float h, bool showFps, float fps) {
    using C = glm::vec4;
    constexpr C deep{.019f, .048f, .098f, .94f}, dim{.067f, .124f, .19f, .92f}, ice{.59f, .83f, 1, 1},
        white{.975f, .982f, 1, 1}, mint{.35f, .987f, .784f, 1}, gold{1, .75f, .39f, 1};
    const auto &m = session.mission;
    const auto &s = m.score;
    const auto tone = m.ready() ? mint : ice;
    const float mid = w * .5f;
    char text[144];
    auto tag = [&](const char *name, float x, float y, float pt, C c, float align = 0.f) {
        d.label(name, x, y, pt, c, 1, align);
    };
    if (session.result) {
        const float x = w - 378, y = h * .5f - 222;
        d.box(x, y, 354, 444, deep);
        d.box(x, y, 354, 3, gold);
        tag(tr("PHOTO    /    L’HEURE BLEUE", "PHOTO    /    BLUE HOUR"), x + 22, y + 34, 14, ice);
        std::snprintf(text, sizeof text, "%d / 100", s.total());
        d.label(text, x + 22, y + 84, 36, white, 2);
        tag(session.medal(), x + 330, y + 80, 17, gold, 1);
        auto row = [&](int i, const char *label, int score, int max) {
            float top = y + 122 + i * 34;
            tag(label, x + 22, top, 15, white);
            d.box(x + 145, top - 9, 108, 5, dim);
            d.box(x + 145, top - 9, 108.f * score / max, 5, score == max ? mint : ice);
            std::snprintf(text, sizeof text, "%d / %d", score, max);
            tag(text, x + 330, top, 14, white, 1);
        };
        row(0, tr("Cadrage", "Framing"), s.composition, 35);
        row(1, tr("Stabilité", "Stability"), s.stability, 25);
        row(2, tr("Distance", "Distance"), s.distance, 15);
        row(3, tr("Horizon", "Horizon"), s.horizon, 15);
        row(4, tr("Visibilité", "Visibility"), s.visibility, 10);
        tag(session.feedback(), x + 22, y + 292, 13, ice);
        tag(tr("PNG enregistré dans captures/", "PNG saved to captures/"), x + 22, y + 319, 13, mint);
        d.box(x + 22, y + 338, 310, 1, dim);
        tag(pad ? (xbox ? tr("A / Entrée    Reprendre le vol", "A / Enter    Resume flight")
                        : tr("Croix / Entrée    Reprendre le vol", "Cross / Enter    Resume flight"))
                : tr("Entrée    Reprendre le vol", "Enter    Resume flight"),
            x + 22, y + 365, 15, white);
        tag(pad ? (xbox ? tr("X / R    Recommencer", "X / R    Restart")
                        : tr("Carré / R    Recommencer", "Square / R    Restart"))
                : tr("R    Recommencer", "R    Restart"),
            x + 22, y + 392, 14, white);
        tag(pad ? (xbox ? tr("B    Lanceur", "B    Launcher") : tr("Rond / B    Lanceur", "Circle / B    Launcher"))
                : tr("B    Lanceur", "B    Launcher"),
            x + 22, y + 419, 14, white);
        return;
    }
    d.box(24, 24, 235, 65, deep);
    d.box(24, 24, 3, 65, ice);
    tag(tr("PARIS    /    MISSION PHOTO", "PARIS    /    PHOTO MISSION"), 39, 47, 12, ice);
    tag(tr("L’heure bleue", "Blue hour"), 39, 76, 22, white);
    if (paused) {
        d.box(mid - 202, h / 2 - 91, 404, 182, deep);
        tag(tr("VOL EN PAUSE", "FLIGHT PAUSED"), mid, h / 2 - 50, 18, ice, .5f);
        tag(pad ? tr("Options / Start / P    Reprendre", "Options / Start / P    Resume")
                : tr("Échap    Reprendre", "Esc    Resume"),
            mid, h / 2 - 9, 16, white, .5f);
        tag(pad ? tr("Rond / B    Lanceur", "Circle / B    Launcher") : tr("B    Lanceur", "B    Launcher"),
            mid, h / 2 + 27, 16, white, .5f);
        tag(pad ? (xbox ? tr("X / R    Recommencer", "X / R    Restart") : tr("Carré / R    Recommencer", "Square / R    Restart"))
                : tr("R    Repartir du Trocadéro", "R    Restart at Trocadéro"),
            mid, h / 2 + 62, 14, ice, .5f);
        return;
    }
    const float x = w - 219;
    d.box(x, 24, 195, 100, deep);
    tag(tr("ZONE PHOTO", "PHOTO ZONE"), x + 14, 47, 12, ice);
    std::snprintf(text, sizeof text, tr("Altitude   %.0f / 150 m", "Altitude   %.0f / 150 m"), f.a.p.y);
    tag(text, x + 14, 74, 15, std::abs(m.altitudeError) <= blue::tolerance ? mint : white);
    const V delta = blue::zone - f.a.p, nose = Flight::flatForward(f.a.q);
    const auto angle = std::atan2(glm::dot(delta, glm::cross(nose, up)), glm::dot(delta, nose));
    std::snprintf(text, sizeof text, tr("Centre   %.0f m", "Centre   %.0f m"), m.zoneDistance);
    tag(text, x + 14, 105, 15, m.zoneDistance <= blue::radius ? mint : white);
    const F2 arrow(x + 166, 98), n(std::sin(angle), -std::cos(angle)), side(n.y, -n.x);
    if (m.zoneDistance > 2) {
        d.line(arrow - 10.f * n, arrow + 10.f * n, 2, ice);
        for (float sign : {-1.f, 1.f})
            d.line(arrow + 10.f * n, arrow + n + sign * 6.f * side, 2, ice);
    } else
        d.box(arrow.x - 3, arrow.y - 3, 6, 6, mint);
    if (m.inZone && !m.ready() && std::abs(m.turn) > .045) {
        const float sideX = mid + (m.turn > 0 ? 1.f : -1.f) * (.16f * h + 24);
        for (float a : {-1.f, 1.f}) {
            F2 tail(sideX, .5f * h + a * 8.f), tip(sideX + (m.turn > 0 ? 9.f : -9.f), .5f * h);
            d.line(tail, tip, 5, deep);
            d.line(tail, tip, 2, gold);
        }
    }
    if (showFps) {
        d.box(x, 131, 195, 30, deep);
        std::snprintf(text, sizeof text, "%.1f FPS", fps);
        tag(text, x + 14, 152, 14, white);
    }
    for (float a : {-1.f, 1.f})
        for (float b : {-1.f, 1.f}) {
            F2 corner(mid + a * h * .16f, h * .5f + b * h * .40f);
            for (F2 v : {F2(-a * 22, 0), F2(0, -b * 22)}) {
                d.line(corner, corner + v, 4, deep);
                d.line(corner, corner + v, 2, tone);
            }
        }
    d.box(mid - 6, h * .5f - 1, 12, 2, white);
    d.box(mid - 1, h * .5f - 6, 2, 12, white);
    // Keep tips outside the subject, including at the narrowest viewport.
    d.box(24, h - 126, 256, 102, deep);
    const char *action = pad ? (xbox ? "A / F12" : tr("Croix / F12", "Cross / F12")) : "F12";
    if (session.error)
        tag(tr("Échec d’écriture du PNG", "PNG write failed"), 39, h - 98, 15, gold);
    else
        tag(f.grounded ? tr("Décollage   /   Monte", "Take off   /   Climb") : m.tip(), 39, h - 98, 14, tone);
    std::snprintf(text, sizeof text, tr("Stable   %.1f / 3 s", "Steady   %.1f / 3 s"), std::floor(10. * m.stable) / 10.);
    tag(text, 39, h - 72, 14, white);
    d.box(169, h - 82, 96, 7, dim);
    d.box(169, h - 82, 96.f * float(m.stable / blue::hold), 7, tone);
    std::snprintf(text, sizeof text, tr("%s    Prendre la photo", "%s    Take photo"), action);
    tag(text, 39, h - 43, 15, m.ready() ? mint : ice);
}
} // namespace ik::gpu
