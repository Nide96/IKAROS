#pragma once
#include "canvas.hpp"
#include "model.hpp"
#include "chart.hpp"
#include "site_preview.hpp"
#include "radio_view.hpp"

namespace ik::menu {
enum Target {
    FilterSites,
    ChartSector,
    ChartFree,
    Favorite,
    SearchField,
    ClearSearch,
    ChartCity,
    ChartPage,
    ChartTrial,
    ClipArea,
    OpenChart,
    ToggleList,
    ChartArea,
    Marker,
    Zoom,
    RowBody,
    ClearSwitch,
    Decrease,
    Increase,
    SetEngine,
    SetPreset,
    SetPhysics,
    SetTab,
    SetMap,
    SetLang,
    Exit,
    Fly,
    Pick,
    Panel,
    Outside,
    Scale
};
struct Hit {
    Rect rect;
    Target kind;
    int index = 0;
};
struct View {
    const Model &m;
    Canvas &c;
    View(const Model &model, Canvas &canvas) : m(model), c(canvas) {}
    float mouseX = -1, mouseY = -1;
    std::vector<Hit> hits;
    std::string notice;
    const char *previewName = nullptr;
    SitePreview::State clipState = SitePreview::Pending;
    // Shortcut labels follow the last input, the device summary follows SDL.
    bool pad = false, sony = false, controllerConnected = false, dualSense = false;
    const float left = c.margin, top = c.top, right = c.w - left, width = 490;
    bool button(Rect b, Target kind, int index = 0) {
        hits.push_back({b, kind, index});
        return b.contains(mouseX, mouseY);
    }
    const char *confirmKey() const {
        return pad ? (sony ? tr("Croix", "Cross") : "A") : tr("Entrée", "Enter");
    }
    const char *launchKey() const { return pad ? (sony ? "Options" : "Start") : tr("Espace", "Space"); }
    const char *launchLabel() const {
        if (!m.canLaunch())
            return tr("Choisir un moteur", "Select renderer");
        if (m.s.activity == 3 && m.s.trialSector)
            return m.s.trialSector == 1 ? tr("Reprise 2", "Sector 2") : tr("Reprise 3", "Sector 3");
        if (m.s.activity == 1 || m.s.activity == 2)
            return tr("Lancer la démo", "Start demo");
        return m.s.activity ? tr("Démarrer", "Start") : tr("Décoller", "Fly now");
    }
    std::string demoTip() const {
        std::string msg = confirmKey();
        return msg + (m.s.engine ? tr(" en démo   ·   Piloter depuis le point de départ",
                                      " during demo   ·   Fly from the launch site")
                                 : tr(" en démo   ·   Prendre les commandes en vol",
                                      " during demo   ·   Take over in flight"));
    }
    const char *worldTip() const {
        if (!m.s.engine) {
            if (m.s.map == 2 && !canUseGLHigh(m.s))
                return tr("Au lac, choisis le profil Élevé pour activer le soleil.",
                          "At the lake, select High quality for sunlight.");
            return tr("OpenGL · Météo à Paris, éclairage en qualité élevée.",
                      "OpenGL · Weather in Paris, lighting on High.");
        }
        if (!m.s.dynamicWorld())
            return tr("Pour les décorations, sélectionne une qualité supérieure à Éco.",
                      "Select a quality above Eco for Christmas lights.");
        if (m.s.map == 1)
            return tr("À Perth, la pluie remplace la neige.", "Perth gets rain instead of snow.");
        if (!m.s.christmas)
            return tr("F6 en vol pour activer les décorations de Noël.",
                      "Press F6 in flight to enable Christmas lights.");
        return tr("Les illuminations se voient mieux à l’heure bleue.",
                  "Christmas lights look best at blue hour.");
    }
    void header() {
        c.emblem(left + 22, top + 53);
        c.label("IKAROS", left + 62, top + 61, 24, text, Bold, 0, 4);
        float x = left + 194;
        for (int i = 0; i < TabCount; i++) {
            const char *name = tabName(i);
            float len = c.label(name, x, top + 59, 16, m.tab == i ? mint : muted, Bold);
            bool over = button({x - 10, top + 22, len + 20, 69}, SetTab, i);
            if (m.tab == i || over)
                c.box({x, top + 89, len, 3}, m.tab == i ? mint : text);
            x += len + 25;
        }
        c.rule(left, top + 92, right - left, .18);
        for (int i = 0; i < 2; i++) {
            Rect r{right - 150 + i * 44, top + 36, 44, 32};
            bool over = button(r, SetLang, i);
            c.box(r, m.s.language == i ? text : ink, m.s.language == i ? .96f : over ? .9f : .62f, 4);
            c.label(i ? "EN" : "FR", r.x + 22, r.y + 21, 14, m.s.language == i ? ink : text, Bold, .5);
        }
        bool close = button({right - 38, top + 33, 38, 38}, Exit);
        for (int flip : {-1, 1})
            c.line(right - 25, top + 52 - 7 * flip, right - 11, top + 52 + 7 * flip, 2, close ? amber : text);
    }
    void shortcuts(float base) {
        const float gap = 8, span = (right - base - gap) / std::size(presets);
        const char *names[]{tr("Balade", "Explore"), "Sport", "Acro", tr("Démo", "Demo")};
        c.box({base, top + 123, right - base, 112}, ink, .78f, 9);
        c.label(tr("PROFILS DE VOL", "FLIGHT PRESETS"), base + 16, top + 149, 14, mint, Mono, 0, 1.3);
        c.label(pad ? (sony ? tr("Carré   Suivant", "Square   Next") : tr("X   Suivant", "X   Next"))
                    : tr("Touches 1 à 4", "Keys 1 to 4"),
                right - 16, top + 149, 14, text, Mono, 1);
        for (int i = 0; i < int(std::size(presets)); ++i) {
            const auto &p = presets[i];
            Rect b{base + gap + i * span, top + 161, span - gap, 66};
            bool over = button(b, SetPreset, i), chosen = m.presetIndex() == i;
            c.box(b, chosen ? mint : text, chosen ? .97f : over ? .22f : .095f, 6);
            c.label(names[i], b.x + b.w / 2, b.y + 27, 18, chosen ? ink : text, Bold, .5);
            c.label(i == 0 ? "GPS · FPV" : cameraName(p.camera), b.x + b.w / 2, b.y + 49, 14,
                    chosen ? ink : text, Regular, .5);
        }
    }
    const char *physicsTip() const {
        const auto &s = m.s;
        const auto *r = m.row < 0 ? nullptr : &m.rows[m.row];
        if (r && r->action == PrepareAcro)
            return tr("Conserve la carte et le départ. Valide ensuite le décollage.",
                      "Keep map and site. Confirm takeoff separately.");
        if (m.confirmReset)
            return tr("Valide une seconde fois ou reviens en arrière pour annuler.",
                      "Confirm again or go back to cancel.");
        if (r && r->action == ResetExpert)
            return tr("Restaure toutes les rubriques du profil Expert.", "Restore all Expert sections.");
        if (r && (r->field == &Settings::fpvCurve || r->action == Calibration))
            return tr("Tes réglages par axe restent prioritaires sur les courbes TII.",
                      "Your own per-axis settings take priority over TII curves.");
        if (s.fpvProfile == Settings::Original)
            return tr("Origine conserve les réglages actuels du simulateur.",
                      "Original keeps your current simulator settings.");
        if (s.fpvProfile == Settings::Training)
            return tr("Rotations plus douces. En Acro, le drone reste incliné.",
                      "Gentler rotations. In Acro the drone stays tilted.");
        if (s.fpvProfile == Settings::Freestyle)
            return tr("Les moteurs réagissent plus vite pour enchaîner les figures.",
                      "Faster motor response for consecutive tricks.");
        if (s.fpvProfile == Settings::Racing)
            return tr("Courbe TII de circuit et poussée maximale accrue.",
                      "TII circuit curve with higher peak thrust.");
        if (r && r->field == &Settings::fpvMotor)
            return tr("Un temps plus court accélère la réponse des moteurs.",
                      "A shorter time makes the motors respond faster.");
        if (r && r->field == &Settings::fpvWash)
            return tr("Le sillage s’installe peu à peu en descente verticale.",
                      "Propwash builds gradually in a vertical descent.");
        if (r && r->field == &Settings::fpvRoll)
            return tr("Corrige le lacet parasite pendant les tonneaux.",
                      "Counters unwanted yaw during rolls.");
        if (r && r->field == &Settings::fpvAero)
            return tr("Sans le modèle des rotors, le PID 0.20 et TII sont inactifs.",
                      "Switching off the rotor model also disables 0.20 PID and TII.");
        if (r && r->field == &Settings::fpvDrive)
            return tr("Adapte la poussée au flux d’air autour de chaque rotor.",
                      "Adjusts thrust to the airflow at each rotor.");
        if (r && r->field == &Settings::fpvLift)
            return tr("Limite le gain de portance à grande vitesse.",
                      "Limits the extra lift at high speeds.");
        if (s.fpvPage == Settings::Air)
            return tr("La courbe montre le sillage en descente, puis à la sortie.",
                      "The plot shows propwash during and after a descent.");
        if (s.fpvPage == Settings::Gains && r) {
            const auto &gain = Settings::gains[s.fpvAxis];
            if (r->field == gain[0])
                return tr("P corrige l’écart entre rotation demandée et mesurée.",
                          "P corrects the difference between target and actual rates.");
            if (r->field == gain[1])
                return tr("I compense les petits écarts qui persistent.",
                          "I compensates for small persistent errors.");
            if (r->field == gain[2])
                return tr("D amortit les changements brusques de rotation.",
                          "D damps sudden changes in rotation rate.");
        }
        return tr("100 % reprend la valeur de flight.cfg. Ajuste par petits pas.",
                  "100% uses the flight.cfg value. Adjust in small steps.");
    }
    static std::string fpvValue(double number, int precision, bool fixed = true) {
        std::ostringstream out;
        if (fixed)
            out << std::fixed;
        out << std::setprecision(precision) << number;
        auto value = out.str();
        if (!english)
            std::replace(value.begin(), value.end(), '.', ',');
        return value;
    }
    void physicsPanel(float x) {
        const auto &s = m.s;
        const float y = top + 224, w = right - x;
        const bool ready = !s.activity && s.mode == ACRO;
        c.box({x, y, w, 228}, ink, .91f, 9);
        c.label(tr("VOL LIBRE ACRO", "ACRO FREE FLIGHT"), x + 20, y + 30, 14, mint, Mono, 0, 1.4);
        c.label(ready ? tr("Profil actif", "Profile active")
                : pad ? tr("En attente du mode Acro", "Awaiting Acro mode")
                      : tr("3   Préparer Acro / FPV", "3   Set up Acro / FPV"),
                right - 20, y + 30, 15, ready ? mint : amber, Bold, 1);
        c.rule(x + 20, y + 46, w - 40);
        const auto setup = launchFpv(s, m.flightDefaults);
        if (!setup) {
            const char *help[]{tr("Rotations douces", "Gentler rotation"),
                               tr("Figures en chaîne", "Linked tricks"), tr("Circuit TII", "TII circuit"),
                               tr("Réglages fins", "Fine tuning")};
            const float size = (w - 48) / 2;
            for (int i = 0; i < 4; ++i) {
                Rect r{x + 20 + (size + 8) * (i % 2), y + 62 + 79 * (i / 2), size, 70};
                const bool hot = button(r, SetPhysics, i + 1);
                c.box(r, hot ? mint : text, hot ? .17f : .07f, 6);
                c.label(fpvName(i + 1), r.x + 14, r.y + 28, 18, hot ? mint : text, Bold);
                c.label(help[i], r.x + 14, r.y + 51, 15, muted);
                c.chevron(r.x + r.w - 20, r.y + 35, 1, mint);
            }
            return;
        }
        const auto &p = *setup;
        if (s.fpvProfile == Settings::Expert && s.fpvPage == Settings::Gains) {
            const char *axes[]{tr("Roulis", "Roll"), tr("Tangage", "Pitch"), tr("Lacet", "Yaw")};
            const V gains[]{p.kp, p.ki, p.kd};
            const char *names[]{"P", "I", "D"};
            const float col = (w - 160) / 3;
            for (int i = 0; i < 3; ++i)
                c.label(names[i], x + 140 + col * (i + .5f), y + 75, 15, muted, Mono, .5);
            for (int axis = 0; axis < 3; ++axis) {
                const float ty = y + 104 + 34 * axis;
                const Color color = axis == s.fpvAxis ? mint : text;
                if (axis == s.fpvAxis)
                    c.box({x + 14, ty - 22, w - 28, 32}, mint, .1f, 4);
                c.label(axes[axis], x + 24, ty, 16, color, Bold);
                for (int i = 0; i < 3; ++i) {
                    const auto value = fpvValue(gains[i][Settings::fpvComponent[axis]], 7, false);
                    c.label(value, x + 140 + col * (i + .5f), ty, 16, color, Mono, .5, 0, col - 6);
                }
            }
            c.label(tr("Gains de base avant compensation moteur", "Base gains before motor compensation"),
                    x + 20, y + 208, 14, muted);
            return;
        }
        const float gx = x + 22, gy = y + 178, gw = w - 260, gh = 103;
        for (int j = 0; j <= 4; ++j) {
            c.rule(gx, gy - gh * j / 4, gw);
            c.box({gx + gw * j / 4, gy - gh, 1, gh}, text, .10f);
        }
        const bool air = s.fpvProfile == Settings::Expert && s.fpvPage == Settings::Air;
        c.label(air ? tr("Intensité du sillage", "Propwash level") : tr("Régime moteur", "Motor speed"), gx,
                gy - gh - 8, 14, muted);
        c.label("100 %", gx + gw, gy - gh - 8, 13, muted, Mono, 1);
        c.label("0", gx, gy + 23, 13, muted, Mono);
        c.label(air ? "300 ms" : "150 ms", gx + gw, gy + 23, 13, muted, Mono, 1);
        const float key = gx + gw + 32;
        if (air) {
            // 150 ms in a vertical sink, then 150 ms outside the wake.
            c.box({gx, gy - gh, gw / 2, gh}, amber, .09f);
            c.label("150", gx + gw / 2, gy + 23, 13, muted, Mono, .5);
            double level = 0.;
            for (int tick = 0; tick < 144; ++tick) {
                const double target = acro_drive::wakeTarget(tick < 72 ? -5. : 0., 0.);
                const double next = p.acroWash ? acro_drive::wakeStep(level, target, step) : target;
                c.line(gx + gw * tick / 144, gy - gh * level, gx + gw * (tick + 1) / 144, gy - gh * next, 2,
                       mint);
                level = next;
            }
            c.label(tr("Descente à 5 m/s", "5 m/s descent"), key, y + 78, 16, amber, Bold);
            c.label(tr("Puis vol stationnaire", "Then hover"), key, y + 104, 15, text);
            c.label(tr("Sillage", "Propwash"), key, y + 156, 14, muted);
            c.label(p.acroWash ? tr("Progressif", "Progressive") : tr("Instantané", "Instant"), key, y + 185,
                    20, mint, Bold);
            return;
        }
        // Step response of the actual motor model at 480 Hz. A single
        // rising channel has no collective term in acro_drive::advance.
        for (int series = 0; series < (p.acroDrive ? 2 : 1); ++series) {
            const Color color = series ? mint : amber;
            acro_drive::Quad rpm{}, goal{1., 0., 0., 0.};
            if (series)
                goal.fill(1.);
            for (int tick = 0; tick < 72; ++tick) {
                const float before = rpm[0];
                acro_drive::advance(rpm, goal, step, p.motorTau, p.acroDrive);
                c.line(gx + gw * tick / 72, gy - gh * before, gx + gw * (tick + 1) / 72, gy - gh * rpm[0], 2,
                       color);
            }
            const float ty = y + 76 + 26 * series;
            c.box({key, ty - 7, 17, 3}, color);
            c.label(!p.acroDrive ? tr("Tous les moteurs", "All motors")
                    : series     ? tr("Gaz collectifs", "Collective throttle")
                                 : tr("Un moteur", "Single motor"),
                    key + 26, ty, 15, text);
        }
        c.label(fpvValue(p.motorTau * 1000., 1) + " ms", key, y + 144, 21, text, Bold);
        c.label(tr("Temps de réponse", "Response time"), key, y + 164, 14, muted);
        c.label(fpvValue(p.maxN, 2) + " N", key, y + 202, 18, text, Bold);
        c.label(tr("par moteur", "per motor"), right - 20, y + 202, 14, muted, Regular, 1);
    }
    void trialProfile(float x) {
        const auto &track = cityTrials[m.s.trial];
        const float y = top + 250, w = right - x;
        c.box({x, y, w, 199}, ink, .91f, 9);
        c.label(track.name(), x + 17, y + 32, 21, text, Bold, 0, 0, w - 208);
        c.label(
            std::to_string(int(std::lround(track.length(m.s.trialSector)))) +
                (m.s.trialSector ? tr(" m   /   ENTRAÎNEMENT", " m   /   PRACTICE") : " m   /   SPORT FPV"),
            right - 16, y + 31, 15, mint, Mono, 1);
        c.label(tr("Écart par rapport au départ", "Offset from start"), x + 17, y + 55, 14, muted);
        const bool imported = m.s.trialGhost == trial::Imported;
        const double time = imported ? m.importedTime : m.recordTime;
        char rival[96];
        if (time > 0)
            std::snprintf(rival, sizeof rival, "%s   %.3f s", imported ? tr("Importé", "Imported")
                                                                      : tr("Record", "Best"), time);
        c.label(time > 0 ? rival : imported ? tr("Dépose un fichier .ikg", "Drop an .ikg file")
                                              : tr("Aucun record", "No record yet"),
                right - 16, y + 55, 14, mint, Mono, 1, 0, w - 242);
        auto [low, high] =
            std::minmax_element(track.gates.begin(), track.gates.end(), [](V a, V b) { return a.y < b.y; });
        auto node = [&](V gate) {
            double station = track.station(gate) / track.length();
            double drop = (high->y - gate.y) / std::max(1., high->y - low->y);
            if (track.bent()) {
                // Leave room for both labels either side of the turn.
                station = gate == track.gates[1] ? .33 : gate == track.gates[2] ? .67 : station;
            }
            return F2(x + 54 + station * (w - 108), y + 80 + 45 * drop);
        };
        F2 prev = node(track.gates.front());
        c.line(prev.x, prev.y, right - 54, prev.y, 1, quiet);
        for (int i = 1; i < 4; ++i) {
            F2 p = node(track.gates[i]);
            c.line(prev.x, prev.y, p.x, p.y, 2.5f, amber);
            prev = p;
        }
        for (int i = 0; i < 4; ++i) {
            V gate = track.gates[i], delta = gate - track.gates.front();
            F2 p = node(gate);
            for (float row = p.y + 13; row < y + 139; row += 6)
                c.box({p.x - 1, row, 2, 2}, muted, .5f);
            Color tone = i ? amber : mint;
            c.box({p.x - 8, p.y - 8, 16, 16}, tone, 1, 8);
            c.box({p.x - 5, p.y - 5, 10, 10}, ink, 1, 5);
            char level[32];
            std::snprintf(level, sizeof(level), "%+.2f m", delta.y);
            c.label(i ? level : tr("Départ", "Start"), p.x, y + 158, 15, tone, Mono, .5);
            const int cm = int(std::lround(100. * glm::dot(delta, track.right())));
            const auto distance = cm % 100 ? std::to_string(std::abs(cm)) + " cm"
                                           : std::to_string(std::abs(cm) / 100) + " m";
            const std::string direction = cm ? (cm > 0 ? tr("Droite ", "Right ") : tr("Gauche ", "Left ")) + distance
                                             : tr("Dans l’axe", "On axis");
            c.label(track.bent() ? (i == 1 ? tr("Freinage", "Brake") : i == 2 ? tr("Gauche 90°", "Left 90°") : tr("Dans l’axe", "On axis")) : direction, p.x, y + 181, 14, text, Regular, .5);
        }
    }
    void trialMedals(float base, float span) {
        if (m.s.trialSector) {
            c.box({base, top + 467, span, 108}, ink, .91f, 9);
            c.label(std::string(tr("Entraînement   /   Secteur ", "Practice   /   Sector ")) +
                        std::to_string(m.s.trialSector + 1),
                    base + 16, top + 508, 19, amber, Bold, 0, 0, span - 32);
            c.label(tr("Sans record. Chrono complet au départ.", "Unranked. Start for a full timed run."),
                    base + 16, top + 547, 16, text, Regular, 0, 0, span - 32);
            return;
        }
        const float width = (span - 24) / 3;
        const auto &pace = cityTrials[m.s.trial].medals;
        const auto earned = pace.award(m.recordTime);
        const double seconds[] = {pace.bronze, pace.silver, pace.gold};
        const Color tints[] = {0xe2996a, 0xc3d5df, amber};
        for (int i = 0; i < 3; ++i) {
            const auto tier = Medal(i + 1);
            const float x = base + (width + 12) * i;
            c.box({x, top + 467, width, 108}, ink, .91f, 9);
            c.box({x + 16, top + 486, 12, 12}, tints[i], 1, 6);
            if (earned < tier)
                c.box({x + 19, top + 489, 6, 6}, ink, 1, 3);
            c.label(medalName(tier), x + 37, top + 498, 16, tints[i], Bold);
            char limit[32];
            std::snprintf(limit, sizeof limit, "%.1f s", seconds[i]);
            c.label(limit, x + 15, top + 532, 25, text, Mono);
            c.label(earned >= tier ? tr("Décrochée", "Earned") : tr("À battre", "Target"), x + 16, top + 559,
                    14, earned >= tier ? mint : muted);
        }
    }
    void chartThumbnail(Rect card) {
        const int map = m.s.map, focus = m.s.departure();
        const bool race = m.s.activity == 3;
        const bool hot = button(card, OpenChart);
        const auto pads = sites(map);
        c.box({card.x - 2, card.y - 2, card.w + 4, card.h + 4}, mint, hot ? 1.f : .53f, 5);
        if (race) {
            // The profile and medals already fill this column. Fit the actual remaining gates.
            const auto &course = cityTrials[m.s.trial];
            V start = course.startPosition(m.s.trialSector);
            V lo = start, hi = start;
            for (int i = m.s.trialSector; i < 4; ++i) {
                lo = glm::min(lo, course.gates[i]);
                hi = glm::max(hi, course.gates[i]);
            }
            Chart detail(
                card, (lo + hi) * .5,
                std::max({1.8f, float(hi.x - lo.x) / (card.w - 48), float(hi.z - lo.z) / (card.h - 48)}));
            detail.paint(c, map);
            detail.route(c, course, m.s.trialSector);
            beacon(c, detail.project(start), focus, true, true);
        } else {
            // Keep the selected takeoff in view without spreading labels over neighbouring sites.
            Chart overview(card, pads[focus].probe, (map ? 12600.f : 9660.f) / card.w);
            overview.constrain(map);
            overview.paint(c, map);
            for (int i = 0; i < int(pads.size()); ++i) {
                const Rect p = overview.project(pads[i].probe);
                if (i == focus || !overview.shown(p))
                    continue;
                c.box({p.x + 9, p.y + 9, 12, 12}, ink, 1, 6);
                c.box({p.x + 11, p.y + 11, 8, 8}, trialAt(map, i) >= 0 ? amber : 0x80caff, 1, 4);
            }
            beacon(c, overview.project(pads[focus].probe), focus, true, true);
        }
        const float x = card.x + card.w - 29, y = card.y + 28;
        const Color fg = hot ? ink : mint;
        Rect expand = race ? Rect{x - 18, y - 18, 36, 36} : Rect{x - 138, y - 18, 156, 36};
        c.box(expand, hot ? mint : ink, .97f, 7);
        if (!race) {
            c.label(tr("Agrandir", "Expand"), expand.x + 13, y + 6, 16, fg, Bold);
            c.label(pad ? "L3" : "M", x - 33, y + 5, 14, hot ? ink : text, Mono, .5);
        }
        for (int d : {-1, 1}) {
            c.line(x + d * 2, y - d * 2, x + d * 8, y - d * 8, 2, fg);
            c.line(x + d, y - d * 8, x + d * 8, y - d * 8, 2, fg);
            c.line(x + d * 8, y - d, x + d * 8, y - d * 8, 2, fg);
        }
    }
    void siteVideo(int map, Rect panel) {
        const bool available = clipState != SitePreview::Missing;
        bool hot = button(panel, ClipArea);
        c.box({panel.x - 1, panel.y - 1, panel.w + 2, panel.h + 2}, hot && available ? mint : quiet,
              hot ? .86 : .35, 3);
        c.image(map, panel, false);
        c.label(available ? tr("APERÇU FPV", "FPV PREVIEW") : city(map), panel.x, panel.y - 10, 13,
                available ? mint : muted, Bold, 0, 1.1);
        if (!available)
            return;
        const std::string action = clipState == SitePreview::Ended    ? tr("Revoir", "Replay")
                                   : clipState == SitePreview::Paused ? tr("Reprendre", "Resume")
                                                                      : "Pause";
        const auto control =
            clipState == SitePreview::Pending ? "3 s" : std::string(pad ? "R3  " : "P  ") + action;
        c.label(control, panel.x + panel.w, panel.y - 10, 13, hot ? mint : muted, Mono, 1);
    }
    static int trialCount(int map) {
        return int(std::count_if(cityTrials.begin(), cityTrials.end(),
                                 [map](const CityTrial &trial) { return trial.map == map; }));
    }
    void chartToolbar(int map) {
        c.box({0, 0, c.w, 72}, ink);
        for (int i = 0; i < 2; ++i) {
            Rect tab{18 + 86.f * i, 14, 80, 44};
            bool hot = button(tab, ChartCity, i);
            c.box(tab, i == map ? mint : text, i == map ? 1.f : hot ? .17f : .07f, 7);
            c.label(city(i), tab.x + tab.w / 2, tab.y + 28, 17, i == map ? ink : text, Bold, .5);
        }
        const std::string labels[]{
            std::string(tr("Vol libre", "Free flight")) + "   " + std::to_string(sites(map).size()),
            std::string(tr("Défis", "Trials")) + "   " + std::to_string(trialCount(map)),
            tr("Favoris", "Favorites")};
        for (int i = 0; i < 3; i++) {
            Rect b{210.f + 132 * i, 14, 125, 44};
            bool hot = button(b, FilterSites, i);
            const Color tint = i == 1 ? amber : i == 0 ? 0x80caff : mint;
            bool selected = m.filter == i;
            c.box(b, tint, selected ? 1.f : hot ? .23f : .09f, 7);
            c.label(labels[i], b.x + b.w / 2, b.y + 28, 16, selected ? ink : tint, Bold, .5);
        }
        const float zx = (600 + c.w - 449) / 2 - 26;
        c.label(std::to_string(Chart::magnification(map, m.zoom)) + "×", zx - 12, 42, 16, muted, Mono, 1);
        for (int d : {-1, 1}) {
            Rect z{zx + 50.f * (d + 1) / 2, 14, 44, 44};
            bool over = button(z, Zoom, d);
            bool enabled = d < 0 ? m.zoom > 0 : m.zoom < 3;
            auto color = enabled ? mint : quiet;
            c.box(z, color, over && enabled ? .22 : .08, 7);
            c.line(z.x + 14, z.y + 22, z.x + 30, z.y + 22, 2, color);
            if (d > 0)
                c.line(z.x + 22, z.y + 14, z.x + 22, z.y + 30, 2, color);
        }
        Rect list{c.w - 449, 14, 106, 44};
        bool over = button(list, ToggleList);
        const auto tone = m.chartList ? mint : text;
        c.box(list, tone, over ? .28f : m.chartList ? .16f : .07f, 7);
        for (float y : {29, 36, 43}) {
            c.box({list.x + 15, y - 1, 3, 3}, tone);
            c.box({list.x + 22, y - 1, 13, 2}, tone);
        }
        c.label(tr("Liste", "List"), list.x + 46, 42, 16, tone, Bold);
        Rect search{c.w - 333, 14, 261, 44};
        const float sx = search.x;
        bool hot = button(search, SearchField);
        c.box(search, m.typing ? mint : text, m.typing ? .17f : hot ? .12f : .06f, 7);
        c.box({sx + 14, 27, 14, 14}, muted, 1, 7);
        c.box({sx + 16, 29, 10, 10}, ink, 1, 5);
        c.line(sx + 26, 39, sx + 32, 45, 2, muted);
        c.label(m.query.empty() && !m.typing ? tr("Lieu ou défi", "Site or trial")
                                             : m.query + (m.typing ? "|" : ""),
                sx + 43, 42, 16, m.typing || !m.query.empty() ? text : muted, Regular, 0, 0, 175);
        if (!m.query.empty()) {
            button({sx + 219, 14, 42, 44}, ClearSearch);
            for (int sign : {-1, 1})
                c.line(sx + 234, 36 + sign * 6, sx + 246, 36 - sign * 6, 2, muted);
        } else if (!m.typing)
            c.label("Ctrl F", sx + 250, 41, 13, quiet, Mono, 1);
        Rect close{c.w - 62, 14, 44, 44};
        bool closing = button(close, Outside);
        c.box(close, text, closing ? .18 : .06, 8);
        for (int dir : {-1, 1})
            c.line(close.x + 15, close.y + 22 + dir * 7, close.x + 29, close.y + 22 - dir * 7, 2, text);
    }
    void chartResults(float lx, float bottom) {
        const int map = m.chartMap, focus = m.popup, count = int(m.matches.size());
        const auto pads = sites(map);
        const bool timed = m.filter == Model::Timed;
        const int rows = m.chartRows(), page = m.chartIndex() / rows, first = page * rows;
        const int limit = std::min(first + rows, count);
        const Rect preview{lx, bottom - 225, 315, 197};
        const float firstY = 142, rowH = std::min(54.f, (preview.y - 32 - firstY) / rows);
        const Rect panel{lx - 16, 84, 347, count ? bottom - 96 : 76};
        button(panel, Panel);
        c.box(panel, ink, .94, 12);
        c.label(std::to_string(count) + (timed ? tr(" défis", " trials") : tr(" lieux", " sites")), lx + 3,
                121, 19, text, Bold);
        if (m.chartPages() > 1) {
            for (int d : {-1, 1}) {
                Rect nav{lx + 219 + d * 56, 93, 40, 42};
                bool hot = button(nav, ChartPage, d);
                c.box(nav, mint, hot ? .24f : .09f, 7);
                for (int side : {-1, 1})
                    c.line(nav.x + 20 - d * 3, nav.y + 21 + side * 6, nav.x + 20 + d * 3, nav.y + 21, 2,
                           mint);
            }
            c.label(std::to_string(page + 1) + " / " + std::to_string(m.chartPages()), lx + 239, 120, 15,
                    text, Mono, .5);
        }
        for (int at = first; at < limit; ++at) {
            int i = m.matches[at], id = trialAt(map, i);
            const bool highlighted = i == focus;
            const Rect item{lx, firstY + rowH * (at - first), 315, rowH};
            button(item, Pick, i);
            float mid = item.y + rowH / 2;
            if (highlighted)
                c.box(item, timed ? amber : mint, .14f, 5);
            else
                c.rule(lx, mid + rowH / 2, 315);
            Color tone = highlighted ? (timed ? amber : mint) : text;
            c.label((i < 9 ? "0" : "") + std::to_string(i + 1), lx + 10, mid + 5, 15,
                    id >= 0 ? amber : 0x80caff, Mono);
            c.label(timed ? cityTrials[id].name() : siteText(pads[i].name), lx + 45, mid + 5, 16, tone,
                    highlighted ? Bold : Regular, 0, 0, 211);
            if (id >= 0) {
                button({lx + 259, mid - 14, 28, 28}, ChartTrial, i);
                c.box({lx + 266, mid - 7, 14, 14}, amber, 1, 7);
                c.box({lx + 269, mid - 4, 8, 8}, ink, 1, 4);
            }
            if (m.s.starred(map, i))
                c.label("*", lx + 299, mid + 9, 21, mint, Bold, .5);
        }
        if (!count)
            return;
        if (clipState == SitePreview::Missing) {
            const auto &site = pads[focus];
            Chart closeup(preview, site.probe, 1.7f);
            closeup.paint(c, map);
            beacon(c, closeup.project(site.probe), focus, true, false);
            c.label(tr("VUE LOCALE", "LOCAL VIEW"), lx, preview.y - 10, 13, muted, Bold, 0, 1.1);
        } else
            siteVideo(map, preview);
    }
    void launchChart() {
        const int map = m.chartMap, focus = m.popup;
        const auto pads = sites(map);
        const bool timed = m.filter == Model::Timed;
        const int course = m.chartTrial();
        const float lx = c.w - 345, x = 20;
        const Rect area{0, 72, m.chartList ? lx - 24 : c.w, c.h - 144};
        hits.clear();
        button(area, ChartArea);
        Chart chart(area, map, m.chartAnchor, m.zoom, &m);
        chart.paint(c, map, {0, area.y, c.w, area.h});
        if (timed && course >= 0)
            chart.route(c, cityTrials[course], m.sector);
        chartToolbar(map);
        const Rect hints{66, area.y + 11, 408, 32};
        auto overHints = [&](int i) {
            const Rect pin = chart.pins[i];
            return chart.shown(pin) && pin.y < hints.y + hints.h + 6 && pin.x < hints.x + hints.w + 6 &&
                   pin.x + pin.w > hints.x - 6;
        };
        bool showHints = std::none_of(m.matches.begin(), m.matches.end(), overHints);
        if (showHints) {
            c.box(hints, ink, .87, 7);
            c.label(pad ? (sony ? tr("L1 / R1   Ville     Triangle   Filtre     Create   Secteur",
                                     "L1 / R1   City     Triangle   Filter     Create   Sector")
                                : tr("LB / RB   Ville     Y   Filtre     View   Secteur",
                                     "LB / RB   City     Y   Filter     View   Sector"))
                        : tr("C   Ville     Tab   Filtre     S   Secteur     Molette   Zoom",
                             "C   City     Tab   Filter     S   Sector     Wheel   Zoom"),
                    270, area.y + 32, 14, muted, Regular, .5, 0, 388);
        }
        // The game data is credited in full in assets/<city>/NOTICE.txt.
        const float creditWidth = map ? 320 : 130;
        const float corner = area.x + area.w - 10;
        c.box({corner - creditWidth, area.y + area.h - 34, creditWidth, 24}, ink, .8f, 5);
        c.label(map ? "© OpenStreetMap contributors · City of Perth" : "© IGN · BD TOPO", corner - 8,
                area.y + area.h - 17, 13, muted, Regular, 1);
        // North and metric scale stay fixed as the viewport follows a site.
        const float nx = area.x + 29, ny = area.y + 30;
        c.box({nx - 18, ny - 19, 36, 55}, ink, .86, 8);
        c.label("N", nx, ny, 14, text, Bold, .5);
        for (int dir : {-1, 1}) {
            c.line(nx, ny + 7, nx + dir * 7, ny + 24, 2.4, mint);
            c.line(nx, ny + 19, nx + dir * 7, ny + 24, 2.4, mint);
        }
        const float bottom = area.y + area.h;
        int distance = chart.metres > 7 ? 1000 : chart.metres > 3.5 ? 500 : 250;
        float bar = distance / chart.metres;
        c.box({area.x + 10, bottom - 41, bar + 91, 31}, ink, .88, 6);
        c.line(nx - 6, bottom - 23, nx - 6 + bar, bottom - 23, 2, text);
        for (float end : {nx - 6, nx - 6 + bar})
            c.line(end, bottom - 23, end, bottom - 29, 2, text);
        c.label(distance == 1000 ? "1 km" : std::to_string(distance) + " m", nx + 4 + bar, bottom - 20, 14,
                text, Mono);
        if (m.chartList)
            chartResults(lx, bottom);
        for (int i : m.matches) {
            const auto pin = chart.pins[i];
            if (!chart.shown(pin))
                continue;
            button(pin, Marker, i);
            if (i != focus)
                beacon(c, pin, i, false, i == m.chartSite(), trialAt(map, i) >= 0);
        }
        const float foot = bottom + 42;
        if (m.matches.empty()) {
            c.label(m.filter == Model::Stars && m.query.empty() ? tr("Aucun favori", "No favorites")
                                                                : tr("Aucun résultat", "No matches"),
                    x, foot, 20, text, Bold);
            c.label(tr("Change de filtre ou de recherche.", "Try another search or filter."), x + 215, foot,
                    16, muted);
            c.label(tr("Échap   Retour", "Esc   Back"), lx + 315, foot, 16, text, Regular, 1);
            return;
        }
        const auto &site = pads[focus];
        auto pin = chart.pins[focus];
        if (chart.shown(pin)) {
            beacon(c, pin, focus, true, focus == m.chartSite(), timed);
            const float fx = pin.x + 15, fy = pin.y + 15;
            const auto label = siteText(site.name);
            float w = std::clamp(25.f + float(std::string_view(label).size()) * 9, 120.f, 235.f);
            float tx = std::clamp(fx - w / 2, area.x + 5, area.x + area.w - w - 5);
            for (float ty : {fy - 62, fy + 26}) {
                if (ty < area.y + 4 || ty + 35 > bottom - 40 ||
                    (showHints && ty < hints.y + hints.h + 4 && tx < hints.x + hints.w + 4))
                    continue;
                bool clear = true;
                for (int j : m.matches) {
                    auto r = chart.pins[j];
                    if (tx < r.x + 30 && tx + w > r.x && ty < r.y + 30 && ty + 35 > r.y)
                        clear = false;
                }
                if (!clear)
                    continue;
                c.box({tx, ty, w, 35}, ink, .96, 7);
                c.label(label, tx + w / 2, ty + 23, 15, timed ? amber : mint, Bold, .5, 0, w - 14);
                break;
            }
        }
        c.label(siteText(site.name), x, foot, 18, text, Bold, 0, 0, 248);
        auto action = [&](Rect b, Target target, int i, const std::string &name, Color tone,
                          bool chosen = false) {
            bool hot = button(b, target, i);
            c.box(b, tone, hot || chosen ? 1.f : .14f, 7);
            c.label(name, b.x + b.w * .5, foot, 15, hot || chosen ? ink : tone, Bold, .5, 0, b.w - 12);
        };
        bool starred = m.s.starred(map, focus);
        action({x + 267, foot - 28, 115, 42}, Favorite, focus,
               std::string(pad ? "L3  " : "F  ") + (starred ? tr("Retirer", "Remove") : tr("Favori", "Save")),
               mint, starred);
        action({x + 391, foot - 28, 155, 42}, ChartFree, focus,
               (timed ? std::string(pad && sony ? tr("Carré", "Square") : "X") : std::string(confirmKey())) +
                   "  " + tr("Vol libre", "Free flight"),
               0x80caff, !timed);
        if (course >= 0) {
            const std::string key = timed ? confirmKey() : pad && sony ? tr("Carré", "Square") : "X";
            action({x + 555, foot - 28, std::min(320.f, lx - x - 567), 42}, ChartTrial, focus,
                   key + "  " + cityTrials[course].name(), amber, timed);
            const char *names[]{tr("Départ", "Start"), tr("Reprise 2", "Sector 2"),
                                tr("Reprise 3", "Sector 3")};
            for (int i = 0; i < 3; i++)
                action({lx + i * 107, foot - 28, 101, 42}, ChartSector, i, names[i], amber,
                       timed && m.sector == i);
        } else {
            c.label(tr("Orange   Défi disponible", "Orange   Trial available"), x + 564, foot, 15, amber,
                    Regular);
            c.label(pad ? (sony ? tr("Rond   Retour", "Circle   Back") : tr("B   Retour", "B   Back"))
                        : tr("Échap   Retour", "Esc   Back"),
                    lx + 315, foot, 16, text, Regular, 1);
        }
    }
    void places() {
        if (m.tab == RadioTab) {
            const float x = left + width + 43;
            return drawRadioPanel(c, m.radio, {x, top + 124, right - x, 572}, m.switchPage);
        }
        const float base = left + width + 87, block = (right - base - 24) / 3;
        if (m.tab == FlightPlan)
            shortcuts(base);
        else {
            const float y = top + 124;
            c.box({base, y, right - base, 82}, ink, .8f, 9);
            c.label(activity(m.s.activity), base + 18, y + 32, 21, text, Bold);
            const char *modes[]{"GPS", "Altitude", "Angle", "Acro", "Sport"};
            if (!m.s.activity || m.s.activity >= 3)
                c.label(modes[m.s.activity == 3 ? 4 : m.s.mode], right - 18, y + 32, 17, text, Bold, 1);
            c.label(m.s.activity == 3 ? cityTrials[m.s.trial].name()
                                      : siteText(sites(m.s.map)[m.s.departure()].name),
                    base + 18, y + 60, 15, mint, Mono, 0, .7f, right - base - 168);
            c.label(cameraName(m.s.activity == 3 ? 1
                               : m.s.engine      ? m.s.camera
                                                 : m.s.openGLCamera()),
                    right - 18, y + 60, 16, text, Bold, 1);
        }
        if (m.tab == Physics)
            physicsPanel(base);
        if (m.tab == FlightPlan && m.s.activity == 3) {
            trialProfile(base);
            trialMedals(base, right - base - 194);
            chartThumbnail({right - 182, top + 467, 182, 108});
        } else if (m.tab == FlightPlan && m.s.map < 2 && !m.s.activity) {
            chartThumbnail({base, top + 253, right - base, 252});
            c.label(city(m.s.map), base - 2, top + 569, 49, text, Bold, 0, -1.2);
            auto count = [&](float x, Color tint, size_t n, const char *label) {
                c.box({x, top + 549, 10, 10}, tint, 1, 5);
                c.label(std::to_string(n) + " " + label, x + 20, top + 560, 16, text, Bold);
            };
            count(right - 290, 0x80caff, sites(m.s.map).size(), tr("départs", "launch sites"));
            count(right - 118, amber, trialCount(m.s.map), tr("défis", "trials"));
        } else {
            const char *country[] = {"FRANCE", tr("AUSTRALIE", "AUSTRALIA"), tr("ALPES", "ALPS")};
            c.box({base + 2, top + 480, 7, 7}, amber, 1, 3.5);
            std::string meta = country[m.s.map];
            meta += "   /   " + std::to_string(sites(m.s.map).size()) + tr(" DÉPARTS", " LAUNCH SITES");
            if (m.s.map < 2)
                meta += "   /   " + std::to_string(trialCount(m.s.map)) + tr(" DÉFIS", " TRIALS");
            c.label(meta, base + 21, top + 489, 14, text, Mono, 0, 1.8, right - base - 25);
            c.label(city(m.s.map), base - 3, top + 562, 67, text, Bold, 0, -1.7);
        }
        for (int i = 0; i < 3; i++) {
            Rect r{base + i * (block + 12), top + 600, block, 96};
            bool over = button(r, SetMap, i), chosen = m.s.map == i;
            c.box({r.x - 2, r.y - 2, r.w + 4, r.h + 4}, chosen ? mint : text, chosen || over ? 1.f : .19f, 3);
            c.image(i, r, false);
            c.box(r, ink, over || chosen ? .02f : .23f);
            c.label(city(i), r.x + 12, r.y + 79, 16, text, Bold);
            if (chosen) {
                c.box({r.x + r.w - 26, r.y + 9, 17, 17}, mint, 1, 8.5);
                c.line(r.x + r.w - 22, r.y + 17, r.x + r.w - 19, r.y + 20, 1.6f, ink);
                c.line(r.x + r.w - 19, r.y + 20, r.x + r.w - 14, r.y + 14, 1.6f, ink);
            }
        }
    }
    void row(const Row &r, int i, float y, float height) {
        bool selected = i == m.row;
        Rect b{left, y, width, height};
        bool over = r.enabled && button(b, RowBody, i);
        float mid = y + height * .5f;
        if (selected || over) {
            c.box({left - 10, y + 2, width + 20, height - 4}, mint, selected ? .108f : .068f, 5);
            c.box({left - 10, y + 9, 3, height - 18}, mint);
        }
        c.rule(left, y + height, width, .105f);
        c.label(r.title, left + 4, mid + 6, 17,
                !r.enabled ? quiet
                : selected ? mint
                           : text,
                Regular, 0, 0, r.choices.empty() ? width - 60 : 188);
        if (const int which = switchIndex(r.action); which >= 0) {
            const bool listening = m.radio.listening == which, bound = m.radio.bound(which);
            const auto value = listening ? tr("En écoute…", "Listening…") : m.radio.bindingLabel(which);
            c.label(value, left + width - 103, mid + 6, 16,
                    listening    ? amber
                    : !r.enabled ? quiet
                    : bound      ? text
                                 : muted,
                    Bold, 1, 0, width - 307);
            if (r.enabled && bound && !listening) {
                Rect clear{left + width - 83, mid - 17, 83, 34};
                const bool hot = button(clear, ClearSwitch, i);
                c.box(clear, hot ? amber : text, hot ? .96f : .08f, 5);
                c.label(tr("Effacer", "Clear"), clear.x + 41, mid + 5, 14, hot ? ink : muted, Bold, .5f);
            } else if (r.enabled && !listening)
                c.chevron(left + width - 16, mid, 1, mint);
            return;
        }
        if (r.choices.empty()) {
            if (r.action == Listen) {
                if (m.playing)
                    c.box({left + width - 24, mid - 6, 13, 13}, mint, 1, 2);
                else
                    for (int j = 0; j < 12; j++)
                        c.box({left + width - 24 + float(j), mid - 7 + j * .55f, 1.15f, 14 - j * 1.1f},
                              r.enabled ? mint : quiet);
            } else
                c.chevron(left + width - 16, mid, 1, r.enabled ? mint : quiet);
            return;
        }
        const int chosen = r.selected(m.s);
        if (r.field == &Settings::renderer) {
            const float x = left + width - 306, span = 302.f / r.choices.size();
            c.box({x, mid - 20, 306, 40}, 0x192939, 1, 6);
            for (int j = 0; j < int(r.choices.size()); j++) {
                Rect part{x + 2 + span * j, mid - 18, span, 36};
                bool hot = button(part, SetEngine, r.choices[j].value);
                bool missing = r.choices[j].value == Settings::vulkan && !m.available;
                if (chosen == j || hot)
                    c.box(part, chosen == j ? (missing ? amber : mint) : text, chosen == j ? .98f : .09f, 5);
                c.label(r.choices[j].label, part.x + span * .5f, mid + 5, 15, chosen == j ? ink : text, Bold,
                        .5);
            }
            return;
        }
        Color tone = r.enabled ? text : quiet;
        if (r.slider()) {
            Rect rail{left + width - 250, mid - 15, 154, 30};
            float frac = float(m.s.*r.field - r.choices.front().value) /
                         (r.choices.back().value - r.choices.front().value);
            c.box({rail.x, mid - 2, rail.w, 4}, text, .19, 2);
            c.box({rail.x, mid - 2, rail.w * frac, 4}, r.enabled ? mint : quiet, 1, 2);
            c.box({rail.x + rail.w * frac - 6, mid - 6, 12, 12}, tone, 1, 6);
            if (r.enabled)
                button(rail, Scale, i);
            c.label(r.choices[chosen].label, left + width - 5, mid + 6, 16, tone, Mono, 1);
        } else if (r.isToggle) {
            float x = left + width - 49;
            c.box({x, mid - 11, 44, 22}, chosen && r.enabled ? mint : quiet, chosen && r.enabled ? 1.f : .42f,
                  11);
            c.box({x + 3 + 22 * chosen, mid - 8, 16, 16}, chosen && r.enabled ? ink : text,
                  r.enabled ? 1.f : .5f, 8);
        } else {
            for (int j : {-1, 1})
                if (r.enabled) {
                    float x = left + width - 16 + (j < 0 ? -233 : 0);
                    bool hot = button({x - 18, y + 3, 36, height - 6}, j < 0 ? Decrease : Increase, i);
                    c.chevron(x, mid, j, hot || selected ? mint : muted);
                }
            c.label(r.choices[chosen].label, left + width - 132, mid + 6,
                    r.field == &Settings::site ? 15 : 16, tone, r.field == &Settings::site ? Mono : Bold, .5f,
                    0, 195);
        }
    }
    const char *qualityHint() const {
        switch (m.s.vkQuality) {
        case Settings::Eco:
            return tr("Éco réduit les animations et coupe le MSAA.", "Eco reduces animations and disables MSAA.");
        case Settings::Balanced:
            return tr("Équilibré · définition adaptative pour le FPV.",
                      "Balanced · adaptive resolution for FPV.");
        case Settings::Extreme110:
            return tr("Éclairage cinématique, scène et reflets à 110 %.",
                      "Cinematic lighting, scene and reflections at 110%.");
        case Settings::Extreme125:
            return tr("Éclairage cinématique, scène et reflets à 125 %.",
                      "Cinematic lighting, scene and reflections at 125%.");
        case Settings::Extreme150:
            return tr("Éclairage cinématique, scène et reflets à 150 %.",
                      "Cinematic lighting, scene and reflections at 150%.");
        default:
            return tr("Standard conserve la résolution native.", "Standard keeps native resolution.");
        }
    }
    std::string radioHint() const {
        const auto &r = m.radio;
        if (m.switchPage) {
            if (r.listening >= 0)
                return tr("Échap annule l’affectation en cours.", "Esc cancels this assignment.");
            return tr("Choisis une action, puis bascule l’interrupteur.",
                      "Select an action, then flip the switch.");
        }
        if (r.step >= 0)
            return std::string(confirmKey()) + (r.step
                                                    ? tr("   Valider la cible orange, un axe à la fois.",
                                                         "   Confirm the orange target, one axis at a time.")
                                                    : tr("   Valider la position de repos des deux manches.",
                                                         "   Confirm the resting position of both sticks."));
        if (r.index >= 0 && !r.available())
            return tr("Utilise les flèches du périphérique pour choisir Auto.",
                      "Use the device arrows to select Auto.");
        if (r.missing)
            return tr("Les réglages restent enregistrés.", "Your saved settings are preserved.");
        if (r.index < 0)
            return tr("Sur une radio USB, active le mode joystick.",
                      "For a USB radio, enable joystick mode.");
        if (m.row >= 0) {
            switch (m.rows[m.row].action) {
            case RadioLayout:
                return tr("Modes 1 à 4   ·   Vérifie les commandes à droite.",
                          "Modes 1 to 4   ·   Check the assignments on the right.");
            case RadioThrottle:
                return tr("Choisis le repos en bas si les gaz sont sans ressort.",
                          "Choose bottom rest if the throttle has no return spring.");
            case RadioDead:
                return tr("Augmente légèrement la zone morte en cas de dérive.",
                          "If the sticks drift, increase the dead zone slightly.");
            case RadioSwitches:
                return tr("Affecte un bouton ou un axe libre à une commande.",
                          "Assign a button or a free axis to a flight action.");
            default:
                break;
            }
        }
        if (r.mapped && !m.hasSwitches())
            return tr("Aucun bouton ou axe auxiliaire disponible.",
                      "No buttons or auxiliary axes available.");
        return r.mapped ? tr("Bouge les deux manches pour vérifier leur sens.",
                             "Move both sticks to verify their direction.")
                        : tr("Choisis ta disposition avant l’étalonnage.",
                             "Choose your stick layout before calibration.");
    }
    void options() {
        c.label(m.switchPage ? tr("Interrupteurs", "Switches") : heading(m.tab), left, top + 169, 38, text,
                Bold, 0, -.8);
        const float height = std::min(62.f, 350.f / m.rows.size());
        for (unsigned i = 0; i < m.rows.size(); i++)
            row(m.rows[i], int(i), top + 194 + height * i, height);
        std::string info;
        switch (m.tab) {
        case FlightPlan:
            if (!m.canLaunch())
                info = tr("Vulkan indisponible. Choisis Auto ou OpenGL.",
                          "Vulkan unavailable. Select Auto or OpenGL.");
            else if (m.s.map < 2 && !m.s.activity && m.row >= 0 && m.rows[m.row].field == &Settings::site)
                info = tr("Ouvre la carte pour choisir ton lieu de départ.",
                          "Open the map to pick your launch site.");
            else if (!m.available && (m.row == 0 || (m.row < 0 && !m.s.activity)))
                info = tr("OpenGL actif. Vulkan est absent de cette version.",
                          "Using OpenGL. This build has no Vulkan support.");
            else if (m.s.renderer == Settings::automatic && m.s.activity == 4 && m.row == 0)
                info = tr("Auto utilise OpenGL pour cette activité.", "Auto uses OpenGL for this activity.");
            else if (m.row == 0 || (m.row < 0 && !m.s.activity && m.s.mode == 0))
                info = m.s.renderer == Settings::automatic
                           ? tr("Auto privilégie Vulkan et passe à OpenGL si nécessaire.",
                                "Auto tries Vulkan first, then OpenGL if needed.")
                           : tr("Moteur imposé. Choisis Auto pour la bascule de secours.",
                                "Renderer locked. Select Auto to enable fallback.");
            else if (m.row == 1 && m.s.engine)
                info = qualityHint();
            else if (m.s.activity == 3 && m.row >= 0 && m.rows[m.row].field == &Settings::trialGhost)
                info = tr("Dépose un fichier .ikg ici pour courir contre son fantôme.",
                          "Drop an .ikg file here to race its ghost.");
            else if (m.s.activity == 3)
                info = cityTrials[m.s.trial].hint();
            else if (m.s.activity == 4)
                info =
                    tr("Traverse les anneaux du lac dans l’ordre.", "Fly through the lake gates in order.");
            else if (m.s.activity == 1 || m.s.activity == 2)
                info = demoTip();
            else if (m.row >= 0 && m.rows[m.row].field == &Settings::mode) {
                const char *tips[]{
                    tr("GPS · Relâche les sticks pour garder ta position.",
                       "GPS · Release the sticks to hold position."),
                    tr("Altitude · Hauteur assistée, dérive libre.",
                       "Altitude · Holds height but allows drift."),
                    tr("Angle · Retour à plat, gaz manuels.", "Angle · Self-levelling with manual throttle."),
                    tr("Acro · Gaz et rotations sans stabilisation automatique.",
                       "Acro · Manual throttle and rotation without self-levelling."),
                    tr("Sport · Accélérations rapides et freinage assisté.",
                       "Sport · Fast acceleration and assisted braking.")};
                info = tips[m.s.mode];
            } else if (m.s.mode == 3)
                info = std::string(tabName(Physics)) + "   /   " + fpvName(m.s.fpvProfile) +
                       tr("   ·   Sans stabilisation", "   ·   No self-levelling");
            else if (m.s.engine || m.s.map != 2) {
                info = tr("En vol   ·   Caméra   ", "In flight   ·   Camera   ");
                info += pad ? (sony ? "Triangle" : "Y") : "C";
                info += tr("     /     Vue verticale   ", "     /     Top-down   ");
                info += pad ? (sony ? "L1 + Triangle" : "LB + Y") : "V";
            } else
                info = tr("OpenGL · Caméras FPV, poursuite et cinéma.",
                          "OpenGL · FPV, chase and cinema cameras.");
            break;
        case Image:
            if (m.row >= 0 && m.rows[m.row].field == &Settings::maxFps)
                info = !m.s.engine && m.s.vsync
                           ? tr("La synchro verticale peut aussi limiter les FPS.",
                                "Vertical sync can also limit the frame rate.")
                           : tr("Le plafond ne change ni la qualité ni la physique à 480 Hz.",
                                "The cap preserves visual quality and 480 Hz physics.");
            else if (m.s.engine && !m.s.hud)
                info =
                    tr("Le compteur FPS nécessite les instruments.", "The FPS counter needs the flight HUD.");
            else if (m.s.engine)
                info = qualityHint();
            else if (m.s.glQuality == 3)
                info = tr("En mode Auto, la qualité et le TAA dépendent du GPU.",
                          "Auto adjusts quality and TAA to your GPU.");
            else
                info = tr("Le TAA nécessite le profil Élevé en ville, à 85 % ou plus.",
                          "TAA requires High in cities at 85% scale or above.");
            break;
        case World:
            info = worldTip();
            break;
        case Audio:
            if (m.playing && previewName) {
                info = std::string(tr("Extrait de 15 s", "15-second preview")) + "   /   " + previewName;
                break;
            }
            info = m.s.sportMusic() ? tr("Sport et Acro · Quatre titres rythmés.",
                                         "Sport and Acro · Four up-tempo tracks.")
                                    : tr("Survol · Quatre titres pour les vols stabilisés.",
                                         "Cruising · Four tracks for stabilised flight.");
            break;
        case Input:
            if (!dualSense && m.row >= 0 && m.rows[m.row].field == &Settings::adaptive)
                info = tr("Ce réglage s’applique quand une DualSense est connectée.",
                          "This setting takes effect when a DualSense is connected.");
            else if (m.row >= 0 && m.rows[m.row].action == Calibration)
                info = tr("Ajuste les sticks et le profil Acro dans l’outil OpenGL.",
                          "Tune sticks and Acro rates with the OpenGL tool.");
            else
                info = tr("Onglet Radio   ·   Manches et interrupteurs",
                          "Radio tab   ·   Stick layouts and switches");
            break;
        case Physics:
            if (m.s.fpvProfile != Settings::Expert && m.s.fpvProfile != Settings::Original)
                c.label(tr("Les vitesses affichées précèdent tes réglages personnels.",
                           "Shown rates are defaults before your own adjustments."),
                        left + 2, top + 545, 15, muted, Regular, 0, 0, width);
            info = physicsTip();
            break;
        case RadioTab:
            info = radioHint();
            break;
        case Tools:
            info = tr("Ces outils s’ouvrent avec OpenGL.", "These tools open in OpenGL.");
            break;
        }
        if (m.tab == Input) {
            c.label(pad || controllerConnected
                        ? (dualSense ? "DualSense" : tr("Manette connectée", "Controller connected"))
                        : tr("Clavier et souris", "Keyboard and mouse"),
                    left + 4, top + 493, 17, mint, Bold);
            std::string keys =
                tr("Retour aux paramètres   ·   Échap puis B", "Back to settings   ·   Esc then B");
            if (pad || controllerConnected)
                keys += sony ? tr("   /   Options puis Carré", "   /   Options then Square")
                             : tr("   /   Start puis X", "   /   Start then X");
            c.label(keys, left + 4, top + 523, 15, muted, Regular, 0, 0, width - 8);
        }
        if (notice.empty())
            c.label(info, left + 2, top + 582, 15, muted, Regular, 0, 0, width);
        else
            c.label(notice, left + 2, top + 582, 16, amber, Bold, 0, 0, width);
        Rect b{left, top + 623, width, 73};
        if (m.editingRadio()) {
            c.box(b, ink, .85f, 7);
            c.label(m.radio.listening >= 0 ? tr("Affectation en cours", "Assigning switch")
                    : m.radio.step >= 0    ? tr("Étalonnage en cours", "Calibration in progress")
                                           : tr("Réglages en attente", "Pending changes"),
                    left + 20, b.y + 31, 17, amber, Bold);
            c.label(
                tr("Quitter cet onglet annulera les changements.", "Leaving this tab discards your changes."),
                left + 20, b.y + 55, 15, muted, Regular, 0, 0, width - 40);
            return;
        }
        bool over = button(b, Fly);
        c.box(b, over ? 0x9fffe9 : mint, m.row == -1 || over ? 1.f : .83f, 7);
        c.label(launchLabel(), left + 24, b.y + 45, 23, ink, Bold, 0, 0, 210);
        std::string renderer = m.s.engine ? "Vulkan" : "OpenGL";
        renderer += "  ·  ";
        renderer += qualityName(m.s);
        if (m.canLaunch())
            c.label(renderer, left + width - 73, b.y + 42, 16, ink, Bold, 1, 0, 178);
        const float x = left + width - 36, y = b.y + 36;
        c.line(x - 12, y, x + 10, y, 2, ink);
        for (int sign : {-1, 1})
            c.line(x + 10, y, x + 2, y + 8 * sign, 2, ink);
    }
    void footer() {
        c.rule(left, top + 731, right - left);
        float x = left;
        auto pair = [&](const char *key, const char *label) {
            x += c.label(key, x, top + 771, 14, text, Mono) + 10;
            x += c.label(label, x, top + 771, 14, muted) + 36;
        };
        pair(pad ? (sony ? "L1 / R1" : "LB / RB") : "Tab", tr("Onglets", "Tabs"));
        pair(pad ? tr("Croix directionnelle", "D-pad") : "↑ ↓ ← →", tr("Régler", "Adjust"));
        if (m.row < 0 || !m.rows[m.row].slider())
            pair(confirmKey(), tr("Valider", "Select"));
        if (m.switchPage && m.radio.listening < 0)
            pair(pad ? (sony ? tr("Carré", "Square") : "X") : tr("Suppr", "Del"), tr("Effacer", "Clear"));
        else if (!m.editingRadio())
            pair(launchKey(), launchLabel());
        pair(pad ? (sony ? "Triangle" : "Y") : "L", tr("Langue", "Language"));
        if (m.editingRadio() && (!m.switchPage || m.radio.listening >= 0)) {
            c.label(pad ? (sony ? tr("Rond   Annuler", "Circle   Cancel") : tr("B   Annuler", "B   Cancel"))
                        : tr("Échap   Annuler", "Esc   Cancel"),
                    right, top + 771, 14, muted, Regular, 1);
            return;
        }
        c.label(pad ? (m.tab == FlightPlan
                           ? (sony ? tr("Rond   Quitter", "Circle   Quit") : tr("B   Quitter", "B   Quit"))
                           : (sony ? tr("Rond   Retour", "Circle   Back") : tr("B   Retour", "B   Back")))
                    : (m.tab == FlightPlan ? tr("Échap   Quitter", "Esc   Quit")
                                           : tr("Échap   Retour", "Esc   Back")),
                right, top + 771, 14, muted, Regular, 1);
    }
    void dropdown() {
        const auto &r = m.rows[m.row];
        int n = int(r.choices.size()), cols = n > 9 ? 2 : 1, lines = (n + cols - 1) / cols;
        const bool lake = m.previewSite().map == 2;
        float width = cols * 322 + 46, height = lake ? 268.f : lines * 47 + 110;
        const float panelWidth = width + (lake ? 357.f : 0.f);
        float x = (c.w - panelWidth) / 2, y = (c.h - height) / 2;
        c.box({0, 0, c.w, c.h}, 0x030911, .76f);
        hits.clear();
        button({0, 0, c.w, c.h}, Outside);
        button({x, y, panelWidth, height}, Panel);
        c.box({x, y, panelWidth, height}, 0x132331, 1, 12);
        if (lake)
            siteVideo(2, {x + width + 16, y + 46, 315, 197});
        c.label(r.title, x + 36, y + 40, 22, text, Bold);
        std::string confirm = confirmKey();
        confirm += " / ";
        confirm += launchKey();
        confirm += tr("   Valider", "   Select");
        c.label(confirm, x + 36, y + 66, 14, mint, Regular, 0, 0, width - 185);
        const char *cancel =
            pad ? (sony ? tr("Rond   Annuler", "Circle   Cancel") : tr("B   Annuler", "B   Cancel"))
                : tr("Échap   Annuler", "Esc   Cancel");
        c.label(cancel, x + width - 35, y + 66, 14, muted, Regular, 1);
        for (int i = 0; i < n; ++i) {
            Rect b{x + 24 + 322 * (i / lines), y + 84 + 47 * (i % lines), 316, 44};
            bool over = button(b, Pick, i);
            if (m.popup == i || over)
                c.box(b, mint, m.popup == i ? .19f : .07f, 5);
            c.label(r.choices[i].label, b.x + 13, b.y + 28, 16, m.popup == i ? mint : text, Bold, 0, 0, 274);
            if (r.selected(m.s) == i)
                c.box({b.x + 292, b.y + 18, 8, 8}, mint, 1, 4);
        }
    }
    void draw() {
        std::fill(c.pixels.begin(), c.pixels.end(), ink);
        if (m.chartOpen())
            return launchChart();
        c.image(m.s.map, {left + 314, 0, c.w - left - 314, c.h}, true);
        header();
        places();
        options();
        if (m.popup >= 0)
            dropdown();
        else
            footer();
    }
};
} // namespace ik::menu
