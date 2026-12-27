#pragma once
#include "gpu/mystery_session.hpp"
#include <cstdio>

namespace ik::gpu {
// Preview only. Neither the reticle nor the solution belongs in the postcard.
template <class Canvas>
void mysteryHud(Canvas &d, const Flight &f, const MysterySession &session, bool paused, bool pad, bool xbox,
                float w, float h, bool showFps, float fps) {
    if (!session.active())
        return;
    using C = glm::vec4;
    constexpr C deep{.019f, .048f, .098f, .94f}, dim{.145f, .205f, .27f, 1}, ice{.67f, .85f, .99f, 1},
        white{.975f, .982f, 1, 1}, mint{.35f, .987f, .784f, 1}, gold{1, .77f, .42f, 1};
    const auto &m = session.mission;
    const auto &p = mystery::places[m.id];
    const int level = m.effectiveLevel();
    const float mid = w * .5f, cy = h * .5f;
    const char *rank = level == 2   ? tr("Photographe", "Photographer")
                       : level == 1 ? tr("Explorateur", "Explorer")
                                    : tr("Touriste", "Tourist");
    // A photographer sees only the image. Keep even the riddle title hidden
    // until the first hint is requested, just like in the launch journal.
    const char *heading = level == 2 ? rank : level == 1 ? p.title() : p.name();
    const char *location =
        level == 2 ? tr("Retrouve la vue sans guidage", "Find the view without guidance") : p.area();
    const char *hint = !pad ? "I" : xbox ? "Y / I" : "Triangle / I";
    const char *shoot = !pad ? tr("Entrée", "Enter") : xbox ? tr("A / Entrée", "A / Enter") : tr("Croix / Entrée", "Cross / Enter");
    const char *reset = !pad ? "R" : xbox ? "X / R" : tr("Carré / R", "Square / R");
    const char *back = !pad || xbox ? "B" : tr("Rond / B", "Circle / B");
    const char *pause = !pad ? tr("Échap", "Esc") : xbox ? "Menu / P" : "Options / P";
    const char *book = !pad ? "M" : xbox ? "LS / M" : "L3 / M";
    const char *next = !pad ? "N" : xbox ? "RB / N" : "R1 / N";
    char text[144], title[80];
    std::snprintf(title, sizeof title, tr("PARIS MYSTÈRE     /     %02d", "PARIS MYSTERY     /     %02d"),
                  m.id + 1);
    auto tag = [&](const char *name, float x, float y, float pt, C c, float align = 0.f) {
        d.label(name, x, y, pt, c, 1, align);
    };
    // These are earned for autonomy alone. Draw the stars as strokes because the
    // fixed Latin HUD atlas has no star glyph.
    auto stars = [&](float right, float y) {
        constexpr F2 points[] = {{0, -7}, {1.8f, -2.4f}, {6.7f, -2.1f}, {2.9f, 1},      {4.1f, 5.7f},
                                 {0, 3},  {-4.1f, 5.7f}, {-2.9f, 1},    {-6.7f, -2.1f}, {-1.8f, -2.4f}};
        for (int i = 0; i < 3; ++i) {
            F2 origin{right - 48.f + 20 * i, y};
            for (int j = 0; j < 10; ++j)
                d.line(origin + points[j], origin + points[(j + 1) % 10], 2, i <= level ? gold : dim);
        }
    };
    auto key = [&](float x, float y, const char *button, const char *action, C tone) {
        d.box(x, y - 18, 126, 25, dim);
        tag(button, x + 63, y, 14, tone, .5f);
        tag(action, x + 138, y, 15, white);
    };
    auto actions = [&](float x, float y) {
        const bool done = session.result;
        key(x, y, done ? shoot : pause,
            done ? tr("Réessayer sur place", "Retry here") : tr("Reprendre le vol", "Resume flight"), mint);
        key(x, y + 34, reset, tr("Repartir du début", "Restart flight"), ice);
        key(x, y + 68, back, tr("Retour au lanceur", "Back to launcher"), ice);
    };
    auto cardTitle = [&](int id) {
        const auto &place = mystery::places[id];
        const int help = session.guidance(id);
        return help == 0 ? place.name() : help == 1 ? place.title()
                                                    : tr("Photographe", "Photographer");
    };
    auto albumCount = [&]() {
        std::snprintf(text, sizeof text, tr("Carnet   %d / %d", "Journal   %d / %d"),
                      session.progress(), session.count);
        return text;
    };
    if (session.browsing()) {
        const int id = session.cursor;
        const auto &place = mystery::places[id];
        const bool current = id == m.id, seen = session.visited[id];
        const float x = mid - 371, y = cy - 205, col = x + 390;
        d.box(0, 0, w, h, {.008f, .023f, .052f, .58f});
        d.box(x, y, 742, 410, deep);
        d.box(x, y, 742, 3, gold);
        tag(tr("PARIS MYSTÈRE     /     CHOISIR UNE CARTE", "PARIS MYSTERY     /     PICK A CARD"),
            x + 28, y + 36, 14, gold);
        tag(albumCount(), x + 714, y + 36, 15, mint, 1);
        for (int i = 0; i < session.count; ++i) {
            const float left = x + 28 + i * 13.75f;
            d.box(left, y + 57, 11, 5, session.visited[i] ? mint : dim);
            if (i == id)
                d.box(left, y + 65, 11, 3, gold);
        }
        if (d.hasPostcards)
            d.postcard(id, x + 32, y + 96);
        else {
            d.box(x + 32, y + 96, 320, 200, dim);
            tag(tr("Aperçu indisponible", "Preview unavailable"), x + 192, y + 200, 15, ice, .5f);
        }
        std::snprintf(text, sizeof text, tr("CARTE   %02d", "CARD   %02d"), id + 1);
        tag(text, col, y + 110, 14, gold);
        tag(current ? tr("En cours", "Current") : seen ? tr("Déjà découvert", "Discovered")
                                                       : tr("À découvrir", "Undiscovered"),
            x + 714, y + 110, 14, seen ? mint : ice, 1);
        tag(cardTitle(id), col, y + 151, 23, white);
        tag(session.guidance(id) == 2 ? tr("Repère le lieu sur l’image", "Identify the scene")
                                     : place.area(), col, y + 180, 15, ice);
        if (session.guidance(id) < 2) {
            std::snprintf(text, sizeof text, tr("Point de vue à %.0f m", "Viewpoint %.0f m away"),
                          glm::distance(f.a.p, place.eye));
            tag(text, col, y + 208, 15, ice);
        }
        if (current) {
            tag(tr("Cette carte est déjà active.", "This card is already active."), col, y + 248, 14, ice);
            key(col, y + 288, back, tr("Retour", "Go back"), mint);
        } else {
            key(col, y + 254, shoot, tr("Activer la carte", "Select card"), mint);
            key(col, y + 288, back, tr("Annuler", "Cancel"), ice);
        }
        d.box(x + 28, y + 326, 686, 1, dim);
        tag(pad ? tr("Pavé ou flèches gauche / droite", "D-pad or left / right arrows")
                : tr("Flèches gauche / droite", "Left / right arrows"), x + 28, y + 361, 15, white);
        tag(tr("Le vol reprend à ta position, dans le même mode.", "Resume here in the same flight mode."),
            x + 28, y + 387, 14, ice);
        tag(f.mode == SPORT ? "SPORT" : "GPS", x + 714, y + 361, 15, gold, 1);
        return;
    }
    if (session.result) {
        const auto &s = m.score;
        const float x = w - 404, y = cy - 249;
        d.box(x, y, 380, 498, deep);
        d.box(x, y, 380, 3, gold);
        // A saved PNG and a completed challenge are separate outcomes.
        const bool counted = session.credited();
        const C accent = counted ? mint : gold;
        const bool offer = counted && session.suggested >= 0;
        const bool complete = counted && session.progress() == session.count;
        const int id = offer ? session.suggested : m.id;
        d.box(24, y, 380, 498, deep);
        d.box(24, y, 380, 3, accent);
        d.line({44, y + 30}, {50, y + 36}, 3, mint);
        d.line({50, y + 36}, {62, y + 23}, 3, mint);
        tag(tr("Photo enregistrée", "Photo saved"), 74, y + 36, 20, white);
        tag(session.recordError ? tr("Carnet non enregistré", "Journal save failed")
              : counted ? tr("Défi validé", "Challenge completed")
                        : tr("Défi non validé", "Challenge not completed"),
            46, y + 66, 15, accent);
        tag(albumCount(), 382, y + 66, 14, ice, 1);
        d.box(46, y + 81, 336, 1, dim);
        tag(offer ? tr("PROCHAINE ÉNIGME", "NEXT PUZZLE")
            : complete ? tr("CARNET COMPLET", "JOURNAL COMPLETE")
                       : tr("VUE DE RÉFÉRENCE", "REFERENCE VIEW"), 46, y + 108, 13, gold);
        std::snprintf(text, sizeof text, tr("Carte %02d", "Card %02d"), id + 1);
        tag(text, 382, y + 108, 14, ice, 1);
        if (d.hasPostcards)
            d.postcard(id, 54, y + 129);
        else
            tag(tr("Aperçu indisponible", "Preview unavailable"), 214, y + 234, 15, ice, .5f);
        tag(complete ? tr("Les 50 lieux découverts !", "All 50 places found!") : cardTitle(id),
            46, y + 363, 20, white);
        d.box(46, y + 376, 336, 1, dim);
        if (offer)
            key(46, y + 408, next, tr("Énigme suivante", "Next puzzle"), mint);
        else
            tag(complete ? tr("Choisis un lieu à revisiter.", "Choose a place to revisit.")
                         : tr("Reprends la photo ou change de carte.", "Retry or pick a different card."),
                46, y + 408, 15, ice);
        key(46, y + 442, book, tr("Choisir une carte", "Pick a card"), ice);
        tag(tr("Position et mode conservés", "Position and mode preserved"), 46, y + 476, 14, ice);
        tag(title, x + 22, y + 32, 13, gold);
        tag(counted ? p.name() : heading, x + 22, y + 65, 23, white);
        if (!m.ready()) {
            tag(tr("Photo hors défi", "Unscored photo"), x + 22, y + 103, 20, gold);
            tag(!m.inZone ? tr("Hors de la zone photo", "Outside the photo area")
                          : !m.framed ? tr("Sujet hors champ", "Subject outside the frame")
                                      : tr("Sujet masqué", "Subject obscured"),
                x + 22, y + 150, 18, white);
            tag(m.tip(), x + 22, y + 181, 16, ice);
            tag(tr("Tu peux réessayer depuis cette position.", "Try again from this position."),
                x + 22, y + 228, 15, white);
            tag(tr("Le carnet reste inchangé.", "Your journal is unchanged."), x + 22, y + 256, 15, ice);
            tag(tr("Photo conservée dans captures/", "Photo kept in captures/"),
                x + 22, y + 359, 14, mint);
            d.box(x + 22, y + 376, 336, 1, dim);
            actions(x + 22, y + 408);
            return;
        }
        tag(tr("Autonomie", "Independence"), x + 22, y + 93, 14, ice);
        tag(rank, x + 288, y + 93, 14, white, 1);
        stars(x + 358, y + 88);
        d.box(x + 22, y + 109, 336, 1, dim);
        std::snprintf(text, sizeof text, "%d / 100", s.total());
        d.label(text, x + 22, y + 152, 32, white, 2);
        if (session.improved && counted)
            tag(tr("NOUVEAU RECORD", "NEW BEST"), x + 358, y + 149, 13, mint, 1);
        auto row = [&](int i, const char *label, int score, int max) {
            const float top = y + 184 + i * 30;
            tag(label, x + 22, top, 15, white);
            d.box(x + 153, top - 8, 120, 5, dim);
            if (score > 0)
                d.box(x + 153, top - 8, 120.f * score / max, 5, score == max ? mint : ice);
            std::snprintf(text, sizeof text, "%d / %d", score, max);
            tag(text, x + 358, top, 14, white, 1);
        };
        row(0, tr("Cadrage", "Framing"), s.composition, 30);
        row(1, tr("Point de vue", "Viewpoint"), s.angle, 25);
        row(2, tr("Stabilité", "Stability"), s.stability, 20);
        row(3, tr("Visibilité", "Visibility"), s.visibility, 15);
        row(4, tr("Horizon", "Horizon"), s.horizon, 10);
        tag(m.entrance ? tr("Entrée de la galerie", "Passage entrance") : p.area(), x + 22, y + 335, 14, ice);
        tag(session.recordError
                ? tr("Échec de la sauvegarde du score", "Score not saved")
                : tr("Photo enregistrée dans captures/", "Photo saved in captures/"),
            x + 22, y + 359, 14, session.recordError ? gold : mint);
        d.box(x + 22, y + 376, 336, 1, dim);
        actions(x + 22, y + 408);
        return;
    }
    if (paused) {
        d.box(0, 0, w, h, {.008f, .023f, .052f, .45f});
        const float x = mid - 235, y = cy - (d.hasPostcards ? 270.f : 164.f);
        d.box(x, y, 470, 2 * (cy - y), deep);
        d.box(x, y, 470, 3, gold);
        tag(title, x + 24, y + 31, 13, gold);
        tag(tr("VOL EN PAUSE", "FLIGHT PAUSED"), x + 446, y + 31, 13, ice, 1);
        tag(heading, x + 24, y + 65, 22, white);
        stars(x + 446, y + 58);
        tag(level == 1 || !d.hasPostcards ? p.clue() : location, x + 24, y + 94, 14, ice);
        if (d.hasPostcards)
            d.postcard(m.id, mid - 160, y + 112);
        const float bottom = 2 * cy - y;
        tag(tr("Déclenche à tout moment. Vise et stabilise pour marquer.",
               "Shoot any time. Aim and hold steady for more points."),
            mid, bottom - 181, 14, white, .5f);
        d.box(x + 24, bottom - 160, 422, 1, dim);
        key(x + 24, bottom - 130, book, tr("Choisir une carte", "Pick a card"), gold);
        actions(x + 24, bottom - 96);
        return;
    }
    const bool approaching = !f.grounded && m.proximityVisible();
    const bool near = approaching && (m.inZone || m.gap <= 25.);
    const bool sport = f.mode == SPORT;
    const bool suggestGps = sport && near;
    const char *changeMode = !pad ? "B" : xbox ? tr("B ou LB + Haut", "B or LB + Up")
                                              : tr("B ou L1 + Haut", "B or L1 + Up");
    const C tone = m.ready() ? mint : near ? gold : ice;
    d.box(24, 24, 320, 99, deep);
    d.box(24, 24, 3, 99, gold);
    tag(title, 40, 49, 12, gold);
    stars(328, 44);
    tag(heading, 40, 78, 20, white);
    tag(location, 40, 105, 14, ice);
    const float x = w - 264;
    const bool guided = level == 0;
    const float height = level == 2 ? 48.f : 88.f;
    d.box(x, 24, 240, height, deep);
    if (level < 2) {
        const V delta = p.eye - f.a.p;
        std::snprintf(text, sizeof text, m.entrance ? tr("Vue intérieure   %.0f m", "Indoor view   %.0f m")
                                                       : tr("Vue idéale    %.0f m", "Ideal view    %.0f m"),
                      glm::length(delta));
        tag(text, x + 14, 55, 15, m.inZone ? tone : white);
        const V bearing = f.grounded ? delta : m.waypoint - f.a.p;
        if (guided && !m.inZone && horiz(bearing) > 1.) {
            const V nose = Flight::flatForward(f.a.q);
            const auto theta = std::atan2(glm::dot(bearing, glm::cross(nose, up)), glm::dot(bearing, nose));
            const F2 centre(x + 214, 49), n(std::sin(theta), -std::cos(theta)), side(n.y, -n.x);
            d.line(centre - 11.f * n, centre + 11.f * n, 2, gold);
            for (float sign : {-1.f, 1.f})
                d.line(centre + 11.f * n, centre + 2.f * n + sign * 7.f * side, 2, gold);
        }
    }
    if (guided)
        std::snprintf(text, sizeof text, tr("Altitude   %.0f / %.0f m", "Altitude   %.0f / %.0f m"), f.a.p.y,
                      p.eye.y);
    else
        std::snprintf(text, sizeof text, tr("Altitude   %.0f m", "Altitude   %.0f m"), f.a.p.y);
    tag(text, x + 14, 24 + height - 18, 15, ice);
    tag(sport ? "SPORT" : "GPS", x + 226, 24 + height - 18, 14, sport ? gold : mint, 1.f);
    if (showFps) {
        d.box(w - 130, 30 + height, 106, 30, deep);
        std::snprintf(text, sizeof text, "%.1f FPS", fps);
        tag(text, w - 77, 50 + height, 14, white, .5f);
    }

    // A compact ring fills over the last 100 m. Only green means the
    // current view earns credit. Never disclose range on the unaided level.
    if (approaching) {
        constexpr int segments = 48;
        static const auto ring = [] {
            std::array<F2, segments + 1> points{};
            for (int i = 0; i <= segments; ++i) {
                const float a = float(i) * (glm::radians(360.f) / segments);
                points[i] = 26.f * F2(std::sin(a), -std::cos(a));
            }
            return points;
        }();
        const F2 centre(mid, cy);
        const float fill = float(m.proximity()) * segments;
        for (int i = 0; i < segments; ++i)
            d.line(centre + ring[i], centre + ring[i + 1], 5.f, deep);
        for (int i = 0; i < segments && float(i) < fill; ++i)
            d.line(centre + ring[i], centre + glm::mix(ring[i], ring[i + 1], std::min(1.f, fill - i)),
                   2.8f, tone);
        if (!m.inZone)
            std::snprintf(text, sizeof text, tr("Zone photo   %d m", "Photo area   %d m"),
                          std::max(1, int(std::ceil(m.gap))));
        const char *status = !m.inZone ? text : m.ready() ? tr("Photo prête", "Ready to shoot")
                                                          : tr("Zone atteinte", "In photo area");
        const float half = m.inZone ? 70.f : 83.f;
        d.box(mid - half, cy + 38, half * 2, 28, deep);
        d.box(mid - half, cy + 38, 3, 28, tone);
        tag(status, mid, cy + 57, 14, tone, .5f);
        if (suggestGps) {
            std::snprintf(text, sizeof text, tr("GPS conseillé    %s", "GPS suggested    %s"), changeMode);
            const float width = pad ? 244.f : 150.f;
            d.box(mid - width / 2, cy + 69, width, 27, deep);
            tag(text, mid, cy + 87, 14, gold, .5f);
        }
    }
    // Framing brackets are a guide, not a crop of the saved image.
    if (m.inZone)
        for (float a : {-1.f, 1.f})
            for (float b : {-1.f, 1.f}) {
                const F2 corner(mid + a * h * .25f, cy + b * h * .25f);
                for (F2 v : {F2(-a * 20, 0), F2(0, -b * 20)}) {
                    d.line(corner, corner + v, 4, deep);
                    d.line(corner, corner + v, 2, m.framed ? tone : gold);
                }
            }
    for (F2 v : {F2(6, 0), F2(0, 6)}) {
        d.line(F2(mid, cy) - v, F2(mid, cy) + v, 4, deep);
        d.line(F2(mid, cy) - v, F2(mid, cy) + v, 2, tone);
    }
    d.box(24, h - 126, 300, 102, deep);
    tag(session.error ? tr("Échec d’écriture de la photo", "Photo write failed")
        : f.grounded  ? tr("Décolle pour explorer", "Take off to explore")
        : m.ready()   ? tr("Cliché valable pour le défi", "Shot counts for this challenge")
                      : m.tip(),
        40, h - 98, 16, session.error ? gold : tone);
    std::snprintf(text, sizeof text, tr("Stabilité   %d / 20", "Stability   %d / 20"), m.score.stability);
    tag(text, 40, h - 71, 14, white);
    d.box(180, h - 81, 128, 6, dim);
    if (m.score.stability > 0)
        d.box(180, h - 81, 128.f * m.score.stability / 20.f, 6, tone);
    std::snprintf(text, sizeof text, m.ready() || f.grounded ? tr("%s    Prendre la photo", "%s    Take photo")
                                                           : tr("%s    Photo hors défi", "%s    Unscored photo"),
                  pad ? shoot : tr("F12 / Entrée", "F12 / Enter"));
    tag(text, 40, h - 43, 15, tone);

    const float controls = (level ? 103.f : 74.f) + (suggestGps ? 0.f : 29.f);
    d.box(w - 314, h - 24 - controls, 290, controls, deep);
    tag(book, w - 298, h - controls + 3, 14, mint);
    tag(albumCount(), w - 40, h - controls + 3, 14, mint, 1);
    if (!suggestGps) {
        std::snprintf(text, sizeof text, sport ? tr("%s    Passer en GPS", "%s    Switch to GPS")
                                              : tr("%s    Passer en Sport", "%s    Switch to Sport"),
                      changeMode);
        tag(text, w - 298, h - controls + 32, 14, white);
    }
    if (level) {
        std::snprintf(text, sizeof text, tr("%s    Indice  (-1 étoile)", "%s    Hint  (-1 star)"), hint);
        tag(text, w - 298, h - 71, 14, gold);
    }
    std::snprintf(text, sizeof text, tr("%s    Revoir l’énigme", "%s    Review riddle"), pause);
    tag(text, w - 298, h - 42, 14, white);
}
} // namespace ik::gpu
