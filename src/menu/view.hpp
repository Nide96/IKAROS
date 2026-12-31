#pragma once
#include "canvas.hpp"
#include "perth_materials.hpp"
#include "model.hpp"
#include "chart.hpp"
#include "blue_hour.hpp"
#include "train_follow.hpp"
#include "site_preview.hpp"
#include "radio_view.hpp"
#include "radio_monitor_view.hpp"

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
    TogglePhoto,
    ToggleTrain,
    PassportTab,
    PassportItem,
    PhotoTile,
    MysteryKey,
    MysteryPlace,
    MysteryLevel,
    OpenStreet,
    StreetPoint,
    StreetAdjust,
    OpenDestination,
    DestinationRow,
    DestinationFavorite,
    DestinationFilter,
    DestinationSet,
    DestinationCancel,
    DestinationRemove,
    DestinationReset,
    ToggleList,
    ChartArea,
    ChartStreet,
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
        return !pad ? tr("Entrée", "Enter") : sony ? tr("Croix/Entrée", "Cross/Enter") : tr("A/Entrée", "A/Enter");
    }
    const char *launchKey() const {
        return !pad ? tr("Espace", "Space") : sony ? tr("Options/Espace", "Options/Space") : tr("Start/Espace", "Start/Space");
    }
    const char *backKey() const {
        return !pad ? tr("Échap", "Esc") : sony ? tr("Rond/Échap", "Circle/Esc") : tr("B/Échap", "B/Esc");
    }
    const char *mapKey() const { return pad ? "L3/M" : "M"; }
    const char *shutterKey() const {
        return !pad ? tr("Entrée/F12", "Enter/F12")
                    : sony ? tr("Croix/Entrée/F12", "Cross/Enter/F12") : tr("A/Entrée/F12", "A/Enter/F12");
    }
    const char *launchLabel() const {
        if (!m.canLaunch())
            return m.s.mission() || m.s.streetLaunch() ? tr("Vulkan requis", "Needs Vulkan")
                                                      : tr("Choisir un moteur", "Select renderer");
        if (Settings::railMission(m.s.activity))
            return tr("Suivre la rame", "Follow train");
        if (m.s.activity == Settings::blueHour)
            return tr("Mission photo", "Photo mission");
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
        if (!m.s.forFlight().dynamicWorld())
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
        c.label(pad ? (sony ? tr("Carré/X   Suivant   ·   1 à 4", "Square/X   Next   ·   1 to 4")
                            : tr("X   Suivant   ·   1 à 4", "X   Next   ·   1 to 4"))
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
    void circuitMarks(const CityTrial &track, float x, float y, float w) {
        const int rows = (track.markCount() + 1) / 2;
        const int first = track.markForGate(m.s.trialSector);
        const float col = w / 2;
        const float spacing = std::min(29.f, 92.f / (rows - 1));
        const float radius = rows > 4 ? 8.f : 10.f;
        c.line(x + col, y + 71, x + col, y + 182, 1, quiet);
        for (int i = 0; i < track.markCount(); ++i) {
            const float left = x + col * (i / rows), cy = y + 84 + spacing * (i % rows);
            const bool timed = track.timedGate(i) >= 0;
            const Color tint = i < first ? quiet : i == first ? mint : timed ? amber : muted;
            c.box({left + 27 - radius, cy - radius, 2 * radius, 2 * radius}, tint, timed ? 1.f : .18f, radius);
            c.label(std::to_string(i + 1), left + 27, cy + 5, i < 9 ? 14 : 12, timed ? ink : tint, Mono, .5);
            c.label(track.markName(i), left + 46, cy + 5, 15, i < first ? muted : text,
                    timed ? Bold : Regular, 0, 0, col - 120);
            const auto distance = std::lround(track.station(track.mark(i)));
            c.label(std::to_string(distance) + " m", left + col - 17, cy + 5, 14, tint, Mono, 1);
        }
    }
    void circuitSectors(const CityTrial &track, float base, float span) {
        const float width = (span - 24) / 3;
        for (int i = 0; i < 3; ++i) {
            const float x = base + (width + 12) * i;
            const Color tint = i < m.s.trialSector ? muted : i == m.s.trialSector ? mint : amber;
            c.box({x, top + 467, width, 108}, ink, .91f, 9);
            c.label(std::string(tr("SECTEUR ", "SECTOR ")) + std::to_string(i + 1),
                    x + 12, top + 496, 13, tint, Bold, 0, .8f);
            c.label(track.markName(track.markForGate(i)), x + 12, top + 529, 17,
                    i < m.s.trialSector ? muted : text, Bold, 0, 0, width - 24);
            const auto length = std::lround(track.length(i) - track.length(i + 1));
            c.label(std::to_string(length) + " m", x + 12, top + 556, 16, tint, Mono);
        }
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
        const char *detail = m.s.trialSector == 2 ? tr("1 secteur   /   3 balises", "1 sector   /   3 gates")
                           : m.s.trialSector == 1 ? tr("2 secteurs   /   6 balises", "2 sectors   /   6 gates")
                                                 : tr("3 secteurs   /   8 balises", "3 sectors   /   8 gates");
        char goals[100];
        const bool medals = track.circuit() && !m.s.trialSector && track.medals.bronze > 0.;
        if (medals)
            std::snprintf(goals, sizeof goals, tr("Bronze %.1f   Argent %.1f   Or %.1f s",
                                                   "Bronze %.1f   Silver %.1f   Gold %.1f s"),
                          track.medals.bronze, track.medals.silver, track.medals.gold);
        c.label(medals ? goals : track.circuit() ? detail : tr("Écart par rapport au départ", "Offset from start"),
                x + 17, y + 55, 14, medals ? amber : muted, Regular, 0, 0, w - 188);
        const bool imported = m.s.trialGhost == trial::Imported;
        const double time = imported ? m.importedTime : m.recordTime;
        char rival[96];
        if (time > 0)
            std::snprintf(rival, sizeof rival, "%s   %.3f s", imported ? tr("Importé", "Imported")
                                                                      : tr("Record", "Best"), time);
        c.label(track.circuit() && m.s.trialSector ? tr("Sans record", "Unranked")
                : time > 0 ? rival : imported ? tr("Dépose un fichier .ikg", "Drop an .ikg file")
                                              : tr("Aucun record", "No record yet"),
                right - 16, y + 55, 14, mint, Mono, 1, 0, medals ? 154 : w - 242);
        if (track.circuit())
            return circuitMarks(track, x, y, w);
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
    void streetShortcut(Rect b) {
        const bool hot = button(b, OpenStreet);
        c.box(b, hot ? mint : ink, .97f, 7);
        c.label(pad ? (sony ? "L3›Options›L3 / U" : "L3›Start›L3 / U") : "U", b.x + 12, b.y + b.h / 2 + 5, 14,
                hot ? ink : mint, Mono, 0, 0, b.w - 118);
        c.label(tr("Ma rue", "My street"), b.x + b.w - 12, b.y + b.h / 2 + 5, 16, hot ? ink : text, Bold, 1);
    }
    // The launcher overview resolves 4 m per pixel. At street scales sample the
    // existing 50 cm IGN tiles instead, including one neighbour texel for the
    // bilinear filter at tile seams. Retain only the current screen in the draft.
    bool streetOrtho(const Chart &chart) {
        const auto &r = chart.frame;
        const int w = c.px(r.w), top = c.px(r.y), h = c.px(r.y + r.h) - top;
        auto &cache = m.street.ortho;
        if (cache.width != c.width || cache.height != c.height || cache.zoom != m.street.zoom ||
            cache.x != chart.x || cache.z != chart.z) {
            cache = {};
            cache.width = c.width;
            cache.height = c.height;
            cache.zoom = m.street.zoom;
            cache.x = chart.x;
            cache.z = chart.z;
            // Bound temporary memory even on extreme aspect ratios.
            if (w <= 0 || h <= 0 || size_t(w) * h > 16'777'216)
                return false;
            const float stride = chart.metres * 2.f / c.scale;
            const float u = (chart.x + 2048) * 2.f + (.5f - r.w * c.scale * .5f) * stride - .5f;
            const float v = (chart.z + 4096) * 2.f + (top + .5f - (r.y + r.h * .5f) * c.scale) * stride - .5f;
            constexpr int side = AerialMap::side;
            const int west = int(std::floor(u / side)), north = int(std::floor(v / side));
            const int east = int(std::floor((u + (w - 1) * stride + 1) / side));
            const int south = int(std::floor((v + (h - 1) * stride + 1) / side));
            if ((east - west + 1) * (south - north + 1) > 40)
                return false;
            const int pitch = side * (east - west + 1), rows = side * (south - north + 1);
            std::vector<Color> tiles(pitch * rows, 0x182a3b);
            try {
                AerialMap source;
                if (south >= 0)
                    source.open("assets/paris/ortho.ikt");
                for (int z = north; z <= south; ++z)
                    for (int x = west; x <= east; ++x) {
                        if (z < 0) {
                            // Pixel centres in the aerial cache are 0.5 m apart.
                            const int col = x * (side / 2) - 2048 - NeyChart::x0;
                            const int line = z * (side / 2) - 4096 - NeyChart::z0;
                            if (col < 0 || col >= NeyChart::width || line < 0 || line >= NeyChart::height)
                                continue;
                            const auto &plan = NeyChart::get().plan;
                            if (plan.rgb.empty())
                                return false;
                            for (int j = 0; j < side; ++j) {
                                auto *row = tiles.data() + ((z - north) * side + j) * pitch + (x - west) * side;
                                const float nz = std::max(0.f, line + .5f * j - .25f);
                                for (int i = 0; i < side; ++i) {
                                    const float nx = std::max(0.f, col + .5f * i - .25f);
                                    row[i] = NeyChart::sample(plan, nx, nz);
                                }
                            }
                            continue;
                        }
                        if (!cityTile(x, z, true))
                            continue;
                        const auto *rgb = source.read(x, z);
                        for (int j = 0; j < side; ++j) {
                            auto *row = tiles.data() + ((z - north) * side + j) * pitch + (x - west) * side;
                            for (int i = 0; i < side; ++i, rgb += 3)
                                row[i] = blend(ink, Color(rgb[0] << 16 | rgb[1] << 8 | rgb[2]), 100);
                        }
                    }
            } catch (const std::runtime_error &) {
                return false; // The offline overview and road vectors are still usable.
            }
            cache.image.resize(w * h);
            for (int j = 0; j < h; ++j) {
                const float y = v + j * stride - north * side;
                const auto *row = tiles.data() + std::clamp(int(y), 0, rows - 2) * pitch;
                const unsigned fy = unsigned((y - int(y)) * 256);
                for (int i = 0; i < w; ++i) {
                    const float x = u + i * stride - west * side;
                    const auto *at = row + std::clamp(int(x), 0, pitch - 2);
                    const unsigned fx = unsigned((x - int(x)) * 256);
                    const Color upper = blend(at[1], at[0], fx);
                    const Color lower = blend(at[pitch + 1], at[pitch], fx);
                    cache.image[j * w + i] = blend(lower, upper, fy);
                }
            }
        }
        if (cache.image.empty())
            return false;
        for (int j = 0; j < h; ++j)
            std::copy_n(cache.image.data() + j * w, w, c.pixels.data() + (j + top) * c.width);
        return true;
    }
    void streetChart() {
        const auto &draft = m.street;
        const auto &p = draft.point;
        const auto &status = draft.validation;
        const auto name = nav::places()[draft.id].name;
        const Color tone = status.ok ? mint : amber;
        const float side = c.w - 392, x = side + 24;
        const Rect map{0, 76, side, c.h - 154};
        Chart chart(map, V(draft.centreX, 0, draft.centreZ), draft.scale());
        const bool aerial = draft.zoom && streetOrtho(chart);
        if (!aerial) {
            chart.paint(c, 0);
            c.box(map, ink, .38);
        }
        hits.clear();
        button(map, StreetPoint);
        // Keep vector roads and the cursor crisp at metre scale, independently of the raster atlas.
        const auto pin = chart.project(V(p.x, 0, p.z));
        const float px = pin.x + 15, py = pin.y + 15;
        const auto radius = .5 * std::hypot(map.w, map.h) * chart.metres;
        std::vector<std::pair<int, Rect>> labels;
        struct Segment { float x, y, u, v; };
        std::vector<Segment> axis, neighbours;
        const auto road = [&](const auto &edge, double) {
            const bool focus = edge.id == draft.id;
            const auto a = chart.project(V(edge.a.x, 0, edge.a.z)), b = chart.project(V(edge.b.x, 0, edge.b.z));
            const float dx = b.x - a.x, dy = b.y - a.y;
            // Small strokes avoid the quadratic cost of long diagonals on the CPU canvas.
            const int n = std::max(1, int(std::ceil(std::max(std::abs(dx), std::abs(dy)) / 24.f)));
            for (int i = 0; i < n; ++i) {
                const float ax = a.x + 15 + i * dx / n, ay = a.y + 15 + i * dy / n;
                if (ax < -64 || ay < map.y - 64 || ax > side + 64 || ay > map.y + map.h + 64)
                    continue;
                (focus ? axis : neighbours).push_back({ax, ay, ax + dx / n, ay + dy / n});
            }
            if (focus || labels.size() >= 7)
                return;
            Rect label{(a.x + b.x) / 2 + 15, (a.y + b.y) / 2 + 15, 0, 0};
            if (label.x < 116 || label.x > side - 116 || label.y < 165 || label.y > c.h - 167 ||
                (std::abs(label.x - px) < 169 && std::abs(label.y - py) < 91))
                return;
            for (const auto &[id, past] : labels)
                if (id == edge.id || (std::abs(past.x - label.x) < 217 && std::abs(past.y - label.y) < 49))
                    return;
            labels.emplace_back(edge.id, label);
        };
        nav::detail::atlas().visit(chart.x, chart.z, radius + 6., road);
        // Draw the same six-metre radius as nearStreet. The translucent strip
        // indicates lateral reach only. Geometry and traffic still decide launch.
        const float reach = 12.f / chart.metres;
        for (const auto &s : axis)
            c.line(s.x, s.y, s.u, s.v, reach, aerial ? 0x24bba1 : 0x246e70);
        if (aerial)
            for (int j = c.px(map.y); j < c.px(map.y + map.h); ++j) {
                auto *row = c.pixels.data() + j * c.width;
                const int width = c.px(side);
                const auto *bg = draft.ortho.image.data() + (j - c.px(map.y)) * width;
                for (int i = 0; i < width; ++i)
                    row[i] = blend(row[i], bg[i], 81);
            }
        for (const auto &s : neighbours)
            c.line(s.x, s.y, s.u, s.v, 2.f, aerial ? 0x7994a8 : 0x7291a5);
        for (const auto &s : axis)
            c.line(s.x, s.y, s.u, s.v, 8, 0x103e49);
        for (const auto &s : axis)
            c.line(s.x, s.y, s.u, s.v, 4.f, mint);
        chart.border(c);
        for (const auto &[id, at] : labels) {
            c.box({at.x - 101, at.y - 14, 202, 28}, ink, .84f, 6);
            c.label(nav::places()[id].name, at.x, at.y + 5, 14, muted, Regular, .5f, 0, 187);
        }
        const bool alternative = draft.nearby.street >= 0 && m.s.activity != Settings::parisMystery;
        if (alternative) {
            const auto &q = draft.nearby.point;
            const auto next = chart.project(V(q.x, 0, q.z));
            const float nx = next.x + 15, ny = next.y + 15;
            if (nx > 19 && nx < side - 19 && ny > 154 && ny < c.h - 101 &&
                std::hypot(nx - px, ny - py) > 47) {
                c.line(px, py, nx, ny, 5, ink);
                c.line(px, py, nx, ny, 2, mint);
                c.box({nx - 14, ny - 14, 28, 28}, ink, 1, 14);
                c.box({nx - 10, ny - 10, 20, 20}, mint, 1, 10);
                c.box({nx - 5, ny - 5, 10, 10}, ink, 1, 5);
            }
        }
        // The needle points in the chosen takeoff direction, north at the top.
        const float rad = float(glm::radians(p.heading)), dx = std::sin(rad), dy = -std::cos(rad);
        c.box({px - 24, py - 24, 48, 48}, ink, .94, 24);
        for (float sign : {-1.f, 1.f}) {
            c.line(px + 38 * dx, py + 38 * dy, px + 18 * dx - sign * 11 * dy, py + 18 * dy + sign * 11 * dx, 9, ink);
            c.line(px + 38 * dx, py + 38 * dy, px + 18 * dx - sign * 11 * dy, py + 18 * dy + sign * 11 * dx, 4, tone);
        }
        c.line(px, py, px + 36 * dx, py + 36 * dy, 4, tone);
        c.box({px - 10, py - 10, 20, 20}, tone, 1, 10);
        c.box({px - 4, py - 4, 8, 8}, ink, 1, 4);
        c.box({0, 0, side, 76}, ink);
        c.label("PARIS", 24, 47, 16, mint, Bold, 0, 1.4);
        c.label(tr("Décoller depuis ma rue", "Take off from my street"), 110, 49, 26, text, Bold);
        c.label(tr("NORD EN HAUT", "NORTH UP"), side - 24, 46, 14, muted, Mono, 1);
        c.box({0, c.h - 78, side, 78}, ink);
        c.label(pad ? tr("Croix ou flèches   ·   Déplacer le point de 1 m", "D-pad or arrows   ·   Move the point by 1 m")
                    : tr("Clique sur la rue ou utilise les flèches pour affiner le point.", "Click the street or use the arrow keys to fine-tune the point."),
                24, c.h - 47, 17, text, Bold, 0, 0, side - 244);
        const auto halfH = map.h * chart.metres * .5;
        const bool relief = draft.centreX + side * chart.metres * .5 > 6144 &&
                            (draft.centreZ - halfH < -1024 || draft.centreZ + halfH > 2048);
        const bool ney = draft.centreZ - halfH < -4096;
        const char *credit = ney && (!aerial || draft.centreZ + halfH <= -4096)
                             ? "© Ville de Paris   /   © OpenStreetMap contributors"
                           : ney ? "© IGN   /   © Ville de Paris   /   © OpenStreetMap contributors"
                           : !aerial ? "© IGN · BD TOPO    /    © OpenStreetMap contributors"
                           : relief ? "© IGN · LiDAR HD + BD ORTHO®   /   © OpenStreetMap contributors"
                                    : "© IGN · BD ORTHO®    /    © OpenStreetMap contributors";
        const int metres = draft.zoom == 0 ? 50 : draft.zoom == 1 ? 20 : 10;
        const float bar = metres / chart.metres;
        c.label(credit, 24, c.h - 19, 13, muted, Regular, 0, 0, side - 110 - bar);
        c.line(side - 46 - bar, c.h - 28, side - 46, c.h - 28, 3, mint);
        c.label(std::to_string(metres) + " m", side - 46 - bar / 2, c.h - 44, 15, mint, Mono, .5);
        auto action = [&](Rect r, SDL_Keycode key, const std::string &title, Color color, bool primary = false) {
            bool over = button(r, StreetAdjust, int(key));
            c.box(r, color, primary || over ? 1.f : .1f, 8);
            c.label(title, r.x + r.w * .5f, r.y + r.h * .5f + 6, 16, primary || over ? ink : color,
                    Bold, .5, 0, r.w - 16);
        };
        c.box({22, 98, 46, 44}, ink, .96f, 8);
        c.box({75, 98, 46, 44}, ink, .96f, 8);
        action({22, 98, 46, 44}, SDLK_MINUS, "−", text);
        action({75, 98, 46, 44}, SDLK_PLUS, "+", text);
        const auto foot = street_launch::snap(draft.id, p.x, p.z);
        const double distance = std::hypot(foot.x - p.x, foot.z - p.z);
        char gap[64];
        // Avoid displaying 6.0 m for a position rejected just outside the corridor.
        const double shown = distance > 6. ? std::ceil(distance * 10.) / 10. : distance;
        std::snprintf(gap, sizeof gap, tr("Écart à l’axe   %.1f / 6 m", "From centre   %.1f / 6 m"), shown);
        if (!english)
            std::replace(std::begin(gap), std::begin(gap) + std::strlen(gap), '.', ',');
        c.box({side - 259, 98, 237, 44}, ink, .93f, 8);
        c.label(gap, side - 140, 125, 15, distance > 6. ? amber : mint, Mono, .5f, 0, 219);
        c.box({side, 0, 392, c.h}, 0x112131);
        c.label(m.s.activity == Settings::parisMystery ? activity(m.s.activity) :
                     tr("VOL LIBRE    /    GPS", "FREE FLIGHT    /    GPS"), x, 45, 14, mint, Bold, 0, 1.3);
        c.label(name, x, 88, 24, text, Bold, 0, 0, 344);
        action({x, 110, 344, 46}, SDLK_N, pad ? tr("L3/N   Rechercher une rue", "L3/N   Find a street") : tr("N   Rechercher une rue", "N   Find a street"), 0x80caff);
        auto adjust = [&](float y, const char *label, std::string value, const char *keys, SDL_Keycode less, SDL_Keycode more) {
            c.label(label, x, y, 16, text, Bold);
            c.label(keys, x + 344, y, 14, muted, Regular, 1, 0, 187);
            action({x, y + 15, 54, 46}, less, "-", text);
            action({x + 290, y + 15, 54, 46}, more, "+", text);
            c.label(value, x + 172, y + 45, 23, mint, Mono, .5);
        };
        adjust(198, tr("Hauteur de départ", "Above ground"), std::to_string(int(p.height)) + " m",
               pad ? (sony ? tr("Carré/Triangle · Pg bas/haut", "Square/Triangle · PgDn/Up")
                           : tr("X/Y · Pg bas/haut", "X/Y · PgDn/Up"))
                   : tr("Page bas / haut", "Page Down / Up"),
               SDLK_PAGEDOWN, SDLK_PAGEUP);
        adjust(300, tr("Cap du drone", "Heading"), std::to_string(int(p.heading)) + "°",
               pad ? (sony ? "L1/R1 · Q/E" : "LB/RB · Q/E") : "Q / E", SDLK_Q, SDLK_E);
        c.box({x, 394, 344, 100}, tone, .085, 8);
        c.box({x, 394, 3, 100}, tone);
        c.label(status.reason(), x + 16, 427, 18, tone, Bold, 0, 0, 308);
        c.label(status.ok ? tr("Le drone démarre en stationnaire.", "The drone will start in a hover.")
                          : tr("Déplace le point ou change la hauteur.", "Move the point or change the height."),
                x + 16, 454, 15, text, Regular, 0, 0, 308);
        c.label(status.ok ? tr("En vol, R relance au même endroit.", "In flight, R restarts at this spot.")
                          : tr("Reste à moins de 6 m de la voie.", "Stay within 6 m of the street."),
                x + 16, 477, 14, muted, Regular, 0, 0, 308);
        action({x, 511, 344, 44}, SDLK_R, std::string(pad ? (sony ? "Create/R" : "View/R") : "R") +
               tr("   Réinitialiser le point", "   Reset launch point"), text);
        if (!notice.empty())
            c.label(notice, x, 590, 14, amber, Regular, 0, 0, 344);
        action({x, c.h - 198, 344, 43}, SDLK_ESCAPE,
               std::string(backKey()) + tr("   Annuler", "   Cancel"), text);
        if (status.ok) {
            action({x, c.h - 145, 344, 43}, SDLK_RETURN, std::string(confirmKey()) + tr("   Préparer le vol", "   Set launch point"), mint);
            action({x, c.h - 92, 344, 62}, SDLK_SPACE, std::string(launchKey()) + tr("   Décoller", "   Take off"), mint, true);
        } else if (m.s.activity == Settings::parisMystery) {
            action({x, c.h - 100, 344, 63}, SDLK_F,
                   std::string(pad ? "R3/F" : "F") + tr("   Départ de la mission", "   Mission start"), amber);
        } else if (alternative || std::isfinite(draft.siteDistance())) {
            const double gapMetres = alternative ? draft.nearby.metres : draft.siteDistance();
            const auto candidate = alternative ? std::string(nav::places()[draft.nearby.street].name)
                                               : std::string(siteText(parisSites[status.fallback].name));
            const std::string caption = alternative ? tr("Voir le départ voisin", "Preview nearby takeoff")
                                                    : tr("Choisir ce site", "Select this site");
            c.label(caption + "   ·   " + std::to_string(std::lround(gapMetres)) + " m",
                    x, c.h - 122, 15, mint, Bold, 0, 0, 344);
            action({x, c.h - 100, 344, 63}, SDLK_F,
                   std::string(pad ? "R3/F" : "F") + "   " + candidate, mint);
        } else {
            c.label(tr("Aucun départ de repli disponible", "No alternative takeoff available"),
                    x, c.h - 112, 16, amber, Bold, 0, 0, 344);
        }
    }
    void destinationButton(Rect box) {
        const auto *selected = m.destination(m.s.destination);
        const bool hot = button(box, OpenDestination);
        c.box(box, hot ? mint : m.chartOpen() ? 0x203f47 : ink, .97f, 7);
        const bool start = pad && m.chartOpen();
        c.label(start ? (sony ? "Options/N" : "Start/N") : "N", box.x + 9, box.y + box.h * .5f + 6,
                start ? 13 : 16, hot ? ink : mint, Mono);
        const float gap = start ? 87 : 37;
        c.label(start ? tr("Cible", "Target")
                      : selected && box.w > 160 ? selected->name : std::string_view("Destination"),
                box.x + gap, box.y + box.h * .5f + 6, 16, hot ? ink : text, Bold, 0, 0, box.w - gap - 6);
    }
    void destinationChart() {
        // The estimate is a horizontal bearing, not a path through obstacles.
        const auto &site = parisSites[m.s.site];
        const auto *selected = m.proposed();
        const bool street = m.street.open();
        const auto start = street ? V(m.street.point.x, 0., m.street.point.z)
                           : m.s.streetLaunch() ? V(.1 * m.s.streetX, 0., .1 * m.s.streetZ)
                                                : site.probe;
        const auto target = selected ? V(selected->x, start.y, selected->z) : start;
        const auto d = target - start;
        const auto metres = std::lround(glm::length(d));
        const int bearing = (int(std::lround(glm::degrees(std::atan2(d.x, -d.z)))) + 360) % 360;
        const float side = c.w - 389, x = side + 22;
        const Rect map{0, 72, side, c.h - 154};
        const float scale = std::max({selected ? 1.5f : 10.f, float(std::abs(d.x)) / (map.w - 156),
                                      float(std::abs(d.z)) / (map.h - 168)});
        Chart chart(map, (start + target) * .5, scale);
        chart.constrain(0);
        chart.paint(c, 0);
        chart.border(c);
        hits.clear();
        c.box({0, 0, c.w, 72}, ink);
        c.label("PARIS", 24, 43, 16, mint, Bold, 0, 1.4);
        c.label(street ? tr("Choisir une rue", "Choose a street") : tr("Destination en vol libre", "Free-flight destination"), 116, 46, 26, text, Bold);
        c.label(tr("Cap direct    /    Nord en haut", "Direct bearing    /    North up"), side - 22, 43, 15,
                muted, Regular, 1);
        auto a = chart.project(start), b = chart.project(target);
        auto dot = [&](Rect pin, Color color, float r) {
            float px = pin.x + 15, py = pin.y + 15;
            c.box({px - r - 3, py - r - 3, 2 * r + 6, 2 * r + 6}, ink, 1, r + 3);
            c.box({px - r, py - r, 2 * r, 2 * r}, color, 1, r);
        };
        if (selected) {
            c.line(a.x + 15, a.y + 15, b.x + 15, b.y + 15, 5, ink);
            c.line(a.x + 15, a.y + 15, b.x + 15, b.y + 15, 2, mint);
        }
        dot(a, 0x80caff, 9);
        if (selected) {
            dot(b, mint, 12);
            dot(b, mint, 3);
            // Keep the marker visible when the map stops against a survey edge.
            float bx = std::clamp(b.x + 15, 164.f, side - 164);
            float by = std::clamp(b.y > a.y ? b.y + 44 : b.y - 52, map.y + 6, map.y + map.h - 44);
            if (by < b.y + 38 && by + 38 > b.y - 8) {
                bx = std::clamp(b.x + 15 + (b.x + 15 < side * .5f ? 181.f : -181.f), 164.f, side - 164);
                by = std::clamp(b.y - 4, map.y + 6, map.y + map.h - 44);
            }
            c.box({bx - 154, by, 308, 38}, ink, .97, 8);
            c.label(selected->name, bx, by + 25, 16, mint, Bold, .5, 0, 286);
        }
        // Keep the attribution on the opposite side of the destination label.
        const float creditX = selected && b.x < side / 2 ? side - 354 : 14;
        c.box({creditX, c.h - 122, 340, 28}, ink, .9, 6);
        c.label("© IGN · BD TOPO   /   © OpenStreetMap contributors", creditX + 11, c.h - 103, 13, muted,
                Regular, 0, 0, 318);

        auto action = [&](Rect rect, Target kind, std::string_view label, Color tone, bool primary = false) {
            bool hot = button(rect, kind);
            c.box(rect, tone, primary || hot ? 1.f : .12f, 8);
            c.label(label, rect.x + rect.w * .5f, rect.y + rect.h * .5f + 6, 16, primary || hot ? ink : tone,
                    Bold, .5f, 0, rect.w - 18);
        };
        c.box({side, 0, 389, c.h}, 0x112131);
        c.label(street ? tr("RUE DE DÉPART", "LAUNCH STREET") : tr("RUE OU MONUMENT", "STREET OR LANDMARK"), x, 43, 15, mint, Bold, 0, 1.1);
        const Rect input{x, 66, 345, 50};
        c.box(input, mint, .14, 8);
        c.label(m.destinationQuery.empty() ? tr("Saisir un nom…", "Type a name…") : m.destinationQuery + "|",
                x + 14, 97, 18, m.destinationQuery.empty() ? muted : text, Regular, 0, 0, 279);
        if (!m.destinationQuery.empty()) {
            Rect clear{x + 300, 68, 44, 44};
            bool over = button(clear, DestinationReset);
            for (float dir : {-1.f, 1.f})
                c.line(x + 315, 90 + 7 * dir, x + 329, 90 - 7 * dir, 2, over ? mint : muted);
        }
        const char *filterKey = pad ? (sony ? tr("Carré/Tab", "Square/Tab") : "X/Tab") : "Tab";
        const char *favKey = pad ? (sony ? "Triangle/F2" : "Y/F2") : "F2";
        const char *removeKey = pad ? tr("R3/Suppr", "R3/Del") : tr("Suppr", "Del");
        const char *cancelKey = backKey();
        const std::string title = m.favoritesOnly ? tr("Favoris", "Favorites")
                                 : m.destinationQuery.empty() ? tr("Suggestions", "Suggestions")
                                                              : tr("Résultats", "Results");
        std::string counter = m.suggestions.empty() ? "" : "  " + std::to_string(m.suggestion + 1) +
                                                             "/" + std::to_string(m.suggestions.size());
        c.label(title + counter, x, 151, 15, muted, Bold, 0, 0, 168);
        action({x + 171, 122, 174, 40}, DestinationFilter,
               std::string(filterKey) + (m.favoritesOnly ? tr("  Tout", "  All") : tr("  Favoris", "  Favorites")),
               m.favoritesOnly ? mint : text);
        if (m.suggestions.empty()) {
            c.label(m.favoritesOnly && m.destinationQuery.empty() ? tr("Aucun favori", "No favorites")
                                                               : tr("Aucun résultat", "No matches"),
                    x, 194, 17, text, Bold);
            c.label(m.favoritesOnly ? tr("Reviens à la liste pour ajouter un lieu.", "Return to the list to add a place.")
                                    : tr("Essaie « Montorgueil ».", "Try “Montorgueil”."),
                    x, 222, 15, muted, Regular, 0, 0, 345);
        }
        const int first = m.suggestion / 7 * 7;
        for (int i = first; i < std::min(first + 7, int(m.suggestions.size())); ++i) {
            auto *place = m.destination(m.suggestions[i]);
            if (!place)
                continue;
            const Rect row{x, 168 + 51.f * (i - first), 345, 46};
            bool hot = button(row, DestinationRow, i);
            const bool focus = i == m.suggestion;
            c.box(row, focus ? mint : text, focus ? .16f : hot ? .10f : .03f, 7);
            const bool saved = m.favorites.contains(m.suggestions[i]);
            if (saved)
                c.box({x + 12, row.y + 19, 8, 8}, amber, 1, 4);
            c.label(place->name, x + (saved ? 28 : 13), row.y + 29, 17, focus ? mint : text,
                    focus ? Bold : Regular, 0, 0, saved ? 284 : 299);
            if (focus)
                c.chevron(x + 323, row.y + 22, 1, mint);
        }
        if (m.favoriteError) {
            c.box({x, 12, 345, 44}, 0x112131);
            c.label(tr("Favoris indisponibles. Vérifie le dossier local.", "Favorites unavailable. Check the local folder."),
                    x, 40, 14, amber, Regular, 0, 0, 345);
        }
        if (selected) {
            const bool saved = m.favorites.contains(m.suggestions[m.suggestion]);
            action({x, c.h - 262, 345, 44}, DestinationFavorite,
                   std::string(favKey) + (saved ? tr("    Retirer des favoris", "    Remove from favorites")
                                                : tr("    Ajouter aux favoris", "    Add to favorites")),
                   saved ? amber : mint);
        }
        if (!street && m.destination(m.s.destination))
            action({x, c.h - 203, 345, 44}, DestinationRemove,
                   std::string(removeKey) + tr("    Retirer la destination", "    Clear destination"), amber);
        action({x, c.h - 147, 345, 44}, DestinationCancel, std::string(cancelKey) + tr("    Annuler", "    Cancel"), text);
        if (selected)
            action({x, c.h - 86, 345, 56}, DestinationSet,
                   std::string(confirmKey()) + (street ? tr("    Choisir la rue", "    Select street") : tr("    Choisir la destination", "    Set destination")), mint,
                   true);
        c.label(street ? tr("POINT ACTUEL", "CURRENT POINT") : tr("DÉPART CONSERVÉ", "LAUNCH SITE"), 24, c.h - 51, 13, 0x80caff, Bold, 0, 1);
        c.label(street ? nav::places()[m.street.id].name : m.s.streetLaunch() ? nav::places()[m.s.streetId].name : std::string_view(siteText(site.name)), 24, c.h - 21, 20, text, Bold, 0, 0, side - 575);
        if (!street && m.canPlanStreet() && selected && street_launch::validStreet(m.suggestions[m.suggestion]))
            action({side - 525, c.h - 63, 209, 44}, OpenStreet, pad ? tr("Clic stick G   Départ ici", "Click LS   Start here")
                                                                  : tr("Partir de cette rue", "Start on this street"), mint);
        if (selected) {
            c.label(tr("À VOL D’OISEAU", "STRAIGHT LINE"), side - 24, c.h - 51, 13, mint, Bold, 1, 1);
            const std::string heading = metres ? std::to_string(bearing) + "°    /    " : "";
            c.label(heading + std::to_string(metres) + " m", side - 24, c.h - 21, 21, text, Mono, 1);
        }
    }
    void missionShortcut(Rect b, int id, bool exit = false) {
        const bool rail = Settings::railMission(id);
        const bool hot = button(b, rail ? ToggleTrain : TogglePhoto);
        const auto key = rail ? (pad ? "R3/T" : "T") : pad && exit ? (sony ? "Create/H" : "View/H") : "H";
        const auto action = exit ? tr("Vol libre", "Free flight") : rail ? "Train · Saint-Lazare" : activity(id);
        c.box(b, hot ? amber : ink, .97f, 6);
        c.label(std::string(key) + "   " + action, b.x + b.w / 2, b.y + b.h / 2 + 5, 15, hot ? ink : amber,
                Bold, .5f, 0, b.w - 16);
    }
    // Project the same tail that the pilot actually follows. The bends over
    // the railway yard and the braking distance cannot be inferred from a
    // straight segment joining the names of the two stations.
    void metroChart(Rect frame, bool large, bool passport = false) {
        const auto &service = train::line(true);
        const auto motion = [&](double t) { return service.motion(service.dwell - service.phase + t); };
        const auto cab = [&](double t) { return train::tail(motion(t), true); };
        const auto origin = cab(0.), finish = cab(service.run);
        const float span = std::max(float(std::abs(finish.x - origin.x)) / (frame.w - 88),
                                    float(std::abs(finish.z - origin.z)) / (frame.h - 105));
        Chart map(frame, (origin + finish) * .5, span);
        if (!passport) {
            const bool hot = button(frame, OpenChart);
            c.box({frame.x - 2, frame.y - 2, frame.w + 4, frame.h + 4}, mint, hot ? 1.f : .53f, 5);
        }
        map.paint(c, 0);
        c.box(frame, ink, large ? .56f : .35f);
        if (large) {
            // Trace the named streets on top of the four-metre raster. Clip
            // each stroke inside the map before touching the title or footer.
            const SDL_FRect area{frame.x + 2, frame.y + 2, frame.w - 4, frame.h - 4};
            const double radius = .5 * span * std::hypot(frame.w, frame.h);
            nav::detail::atlas().visit(map.x, map.z, radius, [&](const auto &edge, double) {
                const auto a = map.project(V(edge.a.x, 0, edge.a.z)), b = map.project(V(edge.b.x, 0, edge.b.z));
                float x = a.x + 15, y = a.y + 15, u = b.x + 15, v = b.y + 15;
                if (SDL_GetRectAndLineIntersectionFloat(&area, &x, &y, &u, &v))
                    c.line(x, y, u, v, 1.65f, 0x375369);
            });
        }
        const auto start = map.project(origin), end = map.project(finish);
        const Color route = 0x84b9ff;
        // The three colours follow the actual traction, cruise and brake phases.
        const auto phase = [&](double t) {
            return t < service.ramp ? mint : t < service.run - service.ramp ? route : amber;
        };
        std::array<Rect, 65> line;
        const double step = service.run / (line.size() - 1);
        for (size_t i = 0; i < line.size(); ++i)
            line[i] = map.project(cab(step * i));
        for (const float stroke : {8.f, 4.f})
            for (size_t i = 1; i < line.size(); ++i) {
                const Rect a = line[i - 1], b = line[i];
                c.line(a.x + 15, a.y + 15, b.x + 15, b.y + 15, stroke,
                       stroke > 4 ? ink : phase(step * (i - .5)));
            }
        const auto place = [&](Rect pin, const std::string &name, Color tone, float side) {
            const float x = pin.x + 15, y = pin.y + 15;
            const float label = std::clamp(x, frame.x + 76, frame.x + frame.w - 76);
            c.line(x, y, x, y + side * 23, 3, tone);
            c.box({x - 9, y - 9, 18, 18}, ink, 1, 9);
            c.box({x - 6, y - 6, 12, 12}, tone, 1, 6);
            c.box({label - 67, y + side * 36 - 15, 134, 30}, ink, .97f, 5);
            c.label(name, label, y + side * 36 + 5, 15, tone, Bold, .5f, 0, 122);
        };
        place(start, "Barbès", mint, -1);
        place(end, "La Chapelle", amber, -1);
        if (large) {
            for (const int seconds : {20, 40, 60}) {
                const auto p = map.project(cab(seconds));
                place(p, std::to_string(seconds) + " s · " +
                         std::to_string(int(std::lround(motion(seconds).start))) + " m", text, 1);
            }
        }
        // Repeat the travel direction even at thumbnail size.
        for (const int i : {20, 44}) {
            const Rect a = line[i - 1], b = line[i];
            const auto v = glm::normalize(F2(b.x - a.x, b.y - a.y));
            for (float side : {-1.f, 1.f}) {
                const F2 tip = -v * 10.f + F2(-v.y, v.x) * (side * 6.f);
                for (const float width : {6.f, 3.f})
                    c.line(b.x + 15, b.y + 15, b.x + 15 + tip.x, b.y + 15 + tip.y, width,
                           width > 3 ? ink : mint);
            }
        }
        const auto y = frame.y + frame.h - 40;
        const float badgeY = large ? frame.y + 12 : y;
        c.box({frame.x + 10, badgeY, 134, 30}, ink, .97f, 5);
        c.label("M2   /   " + std::to_string(std::lround(service.travel())) + " m",
                frame.x + 77, badgeY + 20, 15, route, Mono, .5f);
        if (large || passport) {
            c.box({frame.x + frame.w - 153, y, 143, 30}, ink, .9f, 5);
            c.label("© IGN · BD TOPO", frame.x + frame.w - 82, y + 20, 14, muted, Regular, .5f);
        }
        if (large) {
            // Time starts when the train moves. The three-second platform
            // dwell is announced separately in the briefing and the HUD.
            const float bottom = y - 45, left = frame.x + 46, width = frame.w - 92;
            c.box({left - 30, bottom - 99, width + 60, 137}, ink, .91f, 10);
            const auto timeX = [&](double t) { return left + width * float(t / service.run); };
            const auto speedY = [&](double t) { return bottom - 49 * float(motion(t).speed / service.cruise); };
            c.line(left, bottom, left + width, bottom, 1, muted);
            for (double t : {0., service.ramp, service.run - service.ramp, service.run}) {
                const float x = timeX(t);
                c.line(x, bottom, x, speedY(t), 1, muted);
                c.label(std::to_string(std::lround(t)) + " s", x, bottom + 24, 15, text, Mono, .5f);
            }
            // One uninterrupted stroke for the plateau avoids antialiased
            // seams at high DPI. Only sample the two non-linear ramps.
            for (double from : {0., service.run - service.ramp})
                for (int i = 0; i < 16; ++i) {
                    const double a = from + service.ramp * i / 16., b = a + service.ramp / 16.;
                    c.line(timeX(a), speedY(a), timeX(b), speedY(b), 4, phase(.5 * (a + b)));
                }
            const float topSpeed = speedY(service.ramp);
            c.line(timeX(service.ramp), topSpeed, timeX(service.run - service.ramp), topSpeed, 4, route);
            c.label(tr("Accélération", "Acceleration"), left, bottom - 69, 18, mint, Bold);
            c.label(tr("Freinage", "Braking"), left + width, bottom - 69, 18, amber, Bold, 1);
            c.label(tr("Vitesse de croisière", "Cruising speed") + std::string("   /   ") +
                    fpvValue(service.cruise, 1) + " m/s", left + width / 2, bottom - 69, 18, route, Bold, .5f);
        }
        if (!large && !passport) {
            c.box({frame.x + frame.w - 123, y, 113, 30}, ink, .97f, 5);
            c.label(std::string(mapKey()) + tr("   Agrandir", "   Expand"), frame.x + frame.w - 66,
                    y + 20, 14, mint, Bold, .5f, 0, 103);
        }
    }
    void missionChart(Rect frame, bool large) {
        if (m.s.activity == Settings::lastTrain)
            return metroChart(frame, large);
        const bool rail = Settings::railMission(m.s.activity);
        auto cab = [](double t) { return train::tail(train::line().motion(t)); };
        const V launch = rail ? cab(0.) : parisSites[1].probe;
        const V finish = rail ? cab(train::duration) : eiffel;
        const float span = std::max(float(std::abs(finish.x - launch.x)) / (frame.w - 300),
                                    float(std::abs(finish.z - launch.z)) / (frame.h - 58));
        Chart map(frame, (launch + finish) * .5, span);
        const bool hot = button(frame, OpenChart);
        c.box({frame.x - 2, frame.y - 2, frame.w + 4, frame.h + 4}, mint, hot ? 1.f : .53f, 5);
        map.paint(c, 0);
        const auto a = map.project(launch), dest = map.project(finish);
        auto line = [&](Rect p, Rect q, Color tone) {
            for (float weight : {5.f, 2.f})
                c.line(p.x + 15, p.y + 15, q.x + 15, q.y + 15, weight, weight > 2 ? ink : tone);
        };
        auto tag = [&](Rect p, const char *name, Color tone, float dx) {
            c.box({p.x + 8, p.y + 8, 14, 14}, ink, 1, 7);
            c.box({p.x + 11, p.y + 11, 8, 8}, tone, 1, 4);
            const float x = p.x + 15 + dx;
            c.box({x - 63, p.y, 126, 30}, ink, .94f, 5);
            c.label(name, x, p.y + 20, 15, tone, Bold, .5f, 0, 115);
        };
        if (rail) {
            line(a, dest, mint);
            // The corridor is straight but the rake accelerates out of the station.
            if (large)
                for (int t = 5; t < int(train::duration - train::delay); t += 5) {
                    const V position = cab(train::delay + t);
                    const int metres = int(std::lround(glm::distance(launch, position)));
                    const auto label = std::to_string(t) + " s · " + std::to_string(metres) + " m";
                    tag(map.project(position), label.c_str(), text, 83);
                }
            const auto middle = map.project(.5 * (launch + finish));
            const F2 direction = glm::normalize(F2(dest.x - a.x, dest.y - a.y));
            for (float side : {-1.f, 1.f}) {
                const F2 wing = -direction * 12.f + F2(-direction.y, direction.x) * (7.f * side);
                for (float weight : {6.f, 3.f})
                    c.line(middle.x + 15, middle.y + 15, middle.x + 15 + wing.x, middle.y + 15 + wing.y,
                           weight, weight > 3 ? ink : mint);
            }
            tag(a, "Saint-Lazare", mint, -83);
            tag(dest, tr("Fin · 25 s", "End · 25 s"), amber, -83);
        } else {
            const auto b = map.project(blue::zone);
            line(a, b, mint);
            line(b, dest, amber);
            const float r = float(blue::radius) / span;
            c.box({b.x + 15 - r, b.y + 15 - r, 2 * r, 2 * r}, mint, .36f, r);
            for (int i = 0; i < 48; ++i) {
                const float theta = i * glm::two_pi<float>() / 48, end = (i + 1) * glm::two_pi<float>() / 48;
                c.line(b.x + 15 + r * cosf(theta), b.y + 15 + r * sinf(theta),
                       b.x + 15 + r * cosf(end), b.y + 15 + r * sinf(end), 2.f, mint);
            }
            tag(a, "Trocadéro", text, -83);
            tag(b, tr("Zone photo", "Photo zone"), mint, r + 76);
            tag(dest, tr("Tour Eiffel", "Eiffel Tower"), amber, -83);
        }
        if (!large) {
            c.box({frame.x + frame.w - 123, frame.y + frame.h - 40, 113, 30}, ink, .97f, 5);
            c.label(std::string(mapKey()) + tr("   Agrandir", "   Expand"),
                    frame.x + frame.w - 66, frame.y + frame.h - 20, 14, mint, Bold, .5, 0, 103);
        }
    }
    // The full journal and compact plan both use the same spoiler rules.
    std::string mysteryNumber(int id) const {
        return std::string(id < 9 ? "0" : "") + std::to_string(id + 1);
    }
    std::string mysteryTitle(int id) const {
        const auto &p = mystery::places[id];
        if (!m.s.mysteryLevel)
            return p.name();
        if (m.s.mysteryLevel == 1)
            return p.title();
        return std::string(tr("Cliché ", "Photograph ")) + mysteryNumber(id);
    }
    void mysteryButton(Rect r, SDL_Keycode key, const std::string &title, Color tint, bool primary = false) {
        bool hot = button(r, MysteryKey, int(key));
        c.box(r, ink, .95f, 7);
        c.box(r, tint, hot || primary ? 1.f : .12f, 7);
        c.label(title, r.x + r.w * .5f, r.y + r.h * .5f + 6, 16, hot || primary ? ink : tint, Bold, .5f, 0,
                r.w - 20);
    }
    void badges(float x, float y, int count) {
        for (int i = 0; i < 3; ++i) {
            const Color tint = i < count ? amber : 0x3e536b;
            const float cx = x + i * 19;
            for (int j = 0; j < 5; ++j) {
                const float a = j * 1.256637f;
                c.line(cx, y, cx + 7 * std::sin(a), y - 7 * std::cos(a), 2.8f, tint);
            }
            c.box({cx - 4, y - 4, 8, 8}, tint, 1, 3);
        }
    }
    void printShot(Rect r, bool personal = false, int thumb = -1, bool cover = false, const std::string *file = nullptr) {
        const int id = thumb < 0 ? m.s.mysteryId : thumb;
        const auto &p = mystery::places[id];
        const auto &pic = file ? c.art.shot(*file) : personal ? c.art.shot(m.journal().scores[id][m.s.mysteryLevel].file)
                                   : c.art.referenceSheet();
        c.box(r, 0x11283a);
        const int width = personal ? pic.w : 480, height = personal ? pic.h : 300;
        if (pic.rgb.empty() || (!personal && (pic.w != width * 5 || pic.h != height * 10))) {
            if (thumb >= 0)
                return;
            c.label(personal ? tr("Photo introuvable", "Photo unavailable") : tr("INDICE", "CLUE"),
                    r.x + r.w * .5f, r.y + r.h * .5f - 15, 16, amber, Mono, .5f);
            if (!personal)
                c.label(p.clue(), r.x + r.w * .5f, r.y + r.h * .5f + 20, 20, text, Bold, .5f, 0, r.w - 30);
            return;
        }
        // Crop only decorative thumbnails in the challenge picker, never a clue.
        const float k = cover ? std::max(r.w / width, r.h / height) : std::min(r.w / width, r.h / height);
        const float x = r.x + (r.w - k * width) / 2, y = r.y + (r.h - k * height) / 2;
        const int x0 = c.px(x), y0 = c.px(y), x1 = c.px(x + k * width), y1 = c.px(y + k * height);
        const int u = personal ? 0 : width * (id % 5), v = personal ? 0 : height * (id / 5);
        const int endX = std::min(x1, c.px(r.x + r.w)), endY = std::min(y1, c.px(r.y + r.h));
        for (int j = std::max(y0, c.px(r.y)); j < endY; ++j)
            for (int i = std::max(x0, c.px(r.x)); i < endX; ++i)
                c.point(i, j, pic.at(u + (i - x0) * width / (x1 - x0), v + (j - y0) * height / (y1 - y0)));
    }
    void passportView(const PassportPage &page);
    void firstFlight() {
        const float y = top, span = right - left;
        const bool bridge = m.intro == Settings::Iena, sprint = m.intro == Settings::Sprint;
        const auto tone = sprint ? amber : mint;
        const bool vk = m.preferVulkan();
        c.emblem(left + 22, y + 56);
        c.label("IKAROS    /    PARIS", left + 62, y + 63, 20, text, Bold, 0, 2);
        mysteryButton({right - 246, y + 30, 246, 50}, SDLK_ESCAPE,
                      std::string(backKey()) + tr("   Retour", "   Back"), text);
        c.image(bridge ? 3 : sprint ? 5 : 4, {left, y + 105, span, 275}, false);
        c.label(bridge ? "Pont d’Iéna" : tr("Tunnel des Tuileries", "Tuileries Tunnel"),
                left + 34, y + 345, 43, text, Bold, 0, -.8f, span - 300);
        c.label(bridge ? "GPS   /   FPV" : "860 M   /   FPV", right - 34, y + 343, 18, tone, Mono, 1);
        auto option = [&](int i, const char *name, const char *details) {
            const float w = (span - 20) / 2, x = left + i * (w + 20);
            const bool on = bridge || sprint == bool(i);
            const auto color = i && !bridge ? amber : mint;
            bool hot = !bridge && button({x, y + 402, w, 130}, MysteryKey, i ? SDLK_S : SDLK_G);
            if (bridge) {
                c.box({x, y + 418, 48, 48}, mint, .14f, 24);
                c.label(i ? "02" : "01", x + 24, y + 449, 20, mint, Mono, .5f);
                if (!i)
                    c.rule(x + w * .67f, y + 442, w * .30f);
            } else {
                c.box({x, y + 402, w, 130}, color, on ? 1.f : .18f, 9);
                c.box({x + 2, y + 404, w - 4, 126}, on || hot ? 0x173147 : 0x102033, 1, 8);
                if (!pad) {
                    c.box({x + 22, y + 424, 36, 36}, color, on ? 1.f : .13f, 5);
                    c.label(i ? "S" : "G", x + 40, y + 449, 19, on ? ink : color, Mono, .5f);
                }
            }
            const float dx = bridge ? 64 : pad ? 24 : 74;
            c.label(name, x + dx, y + 451, 25, text, Bold, 0, -.2f, w - dx - 24);
            c.label(details, x + (bridge ? 0 : 24), y + 498, 20, bridge ? text : muted, Regular, 0, 0, w - 48);
            if (on && !bridge)
                c.box({x + 24, y + 524, 52, 4}, color, 1, 2);
        };
        if (bridge) {
            option(0, tr("Décoller en GPS", "Take off in GPS"),
                   pad ? tr("Stick gauche en haut. Relâche à 2 m.", "Left stick up. Release at 2 m.")
                       : tr("Maintiens Espace. Relâche à 2 m.", "Hold Space. Release at 2 m."));
            option(1, tr("Passer sous une arche", "Fly under an arch"),
                   pad ? tr("Stick droit à gauche, puis vers l’avant.", "Right stick left, then forward.")
                       : tr("Flèche gauche, puis haut face à l’arche.", "Move left, then use Up to fly through."));
        } else {
            option(0, tr("Vol libre animé", "Free flight with traffic"),
                   tr("GPS   /   Croise les vélos et les joggeurs.", "GPS   /   Fly past cyclists and runners."));
            option(1, tr("Chrono dégagé", "Clear time trial"),
                   tr("Sport   /   8 portes, sans vélos ni joggeurs.", "Sport   /   8 gates, no cyclists or runners."));
        }
        const auto shortcut = !pad ? "F4" : sony ? tr("L1 + Carré", "L1 + Square") : "LB + X";
        std::string tip = bridge ? tr("Vise le centre de l’arche de gauche. Reste entre 2 et 3 m au-dessus de l’eau.",
                                      "Aim for the centre of the left arch. Stay 2 to 3 m above the water.")
                        : sprint ? tr("Départ lancé. Passe la première porte pour démarrer le chrono.",
                                      "Flying start. Cross the first gate to start the clock.")
                                 : tr("À 34 m de l’entrée. Suis la pente jusqu’à la première fresque.",
                                      "34 m from the entrance. Follow the slope to the first mural.");
        c.label(tip, left, y + 589, 21, text, Bold, 0, 0, span);
        const std::string detail = bridge ?
                tr("Après l’arche, continue en GPS ou lance le chrono avec ", "After the arch, keep flying in GPS or start the trial with ") +
                std::string(shortcut) + "."
            : !vk ?
                tr("OpenGL   /   Tes réglages seront conservés.", "OpenGL   /   Your settings will be kept.")
            : !bridge && !sprint && m.s.vkQuality == Settings::Eco ?
                tr("Profil Équilibré activé pour ce vol uniquement.", "Balanced graphics for this flight only.")
            : tr("Tes réglages et ton plan de vol seront conservés.", "Your settings and flight plan will be kept.");
        c.label(detail, left, y + 630, 19, muted, Regular, 0, 0, span);
        c.rule(left, y + 663, span);
        c.label(bridge ? tr("GPS   /   Jour   /   Sans vent", "GPS   /   Daytime   /   No wind")
                       : pad ? tr("Croix directionnelle    Changer de vol", "D-pad    Switch flight")
                             : tr("Flèches    Changer de vol", "Arrows    Switch flight"),
                left, y + 727, 17, muted, Bold);
        const Rect go{right - 425, y + 687, 425, 66};
        const bool hot = button(go, MysteryKey, SDLK_RETURN);
        c.box(go, hot ? text : tone, 1, 8);
        c.label(std::string(confirmKey()) +
                    (sprint ? tr("    Lancer le chrono", "    Start time trial") : tr("    Décoller", "    Take off")),
                go.x + go.w / 2, y + 728, 21, ink, Bold, .5f, 0, go.w - 24);
    }
    void welcome() {
        if (m.intro != Settings::None)
            return firstFlight();
        const float span = right - left, wide = span * .48f, rx = left + wide + 32, rw = right - rx;
        const float y = top;
        c.emblem(left + 22, y + 56);
        c.label("IKAROS", left + 62, y + 65, 26, text, Bold, 0, 4);
        c.label("0.70.0-rc.1", left + 213, y + 62, 15, muted, Mono);
        const auto pill=[&](float x,float width,SDL_Keycode key,const std::string& msg,Color color){
            Rect r{x,y+34,width,42};
            bool hot=button(r,MysteryKey,key);
            c.box(r,color,hot?.23f:.07f,7);
            c.label(msg,x+width/2,y+61,16,hot?text:color,Bold,.5f,0,width-16);
        };
        float group=left+span*.5f-172;
        pill(group,205,SDLK_F7,(pad?(sony?"L1   ":"LB   "):"F7   ")+std::string(tr("Revoir le film","Replay film")),mint);
        pill(group+215,222,SDLK_F8,(pad?(sony?"R1   ":"RB   "):"F8   ")+std::string(m.autoplay?tr("Film au début   Oui","Autoplay   On"):tr("Film au début   Non","Autoplay   Off")),m.autoplay?text:muted);
        for (int i = 0; i < 2; ++i) {
            Rect r{right - 150 + i * 44, y + 38, 44, 34};
            const bool hot = button(r, SetLang, i);
            c.box(r, text, m.s.language == i ? 1.f : hot ? .28f : .07f, 5);
            c.label(i ? "EN" : "FR", r.x + 22, r.y + 22, 14, m.s.language == i ? ink : text, Bold, .5f);
        }
        const bool close = button({right - 42, y + 34, 42, 42}, Exit);
        for (int sign : {-1, 1})
            c.line(right - 29, y + 55 - 8 * sign, right - 13, y + 55 + 8 * sign, 2, close ? amber : text);
        c.rule(left, y + 103, span);
        c.label(tr("Décoller", "Take off"), left, y + 171, 37, text, Bold, 0, -.7f);
        c.label(tr("Défis", "Challenges"), rx, y + 171, 37, text, Bold, 0, -.7f);
        const auto active = [&](Rect r, int index, SDL_Keycode key) {
            const bool over = button(r, MysteryKey, key);
            return over || m.home == index;
        };
        const bool glChoice = m.openGLAlternative || !m.available;
        const auto flight = [&](int row, int id, int photo, const char *title, const std::string &sub, Color tone) {
            const float cy = y + 266 + row * 146;
            const Rect r{left, cy - 65, wide, 129};
            const bool on = active(r, id, Model::homeKeys[id]);
            c.box(r, tone, on ? 1.f : .22f, 10);
            c.box({left + 2, cy - 63, wide - 4, 125}, on ? 0x173147 : 0x102033, 1, 9);
            c.image(photo, {left + 10, cy - 55, 134, 109}, false, false);
            const float x = left + 163;
            const auto key = id == Model::Discover ? (!pad ? "I" : sony ? tr("Carré/I", "Square/I") : "X/I")
                           : id == Model::Tunnel ? "U" : pad ? "R3/V" : "V";
            const float keyWidth = !pad || id == Model::Tunnel ? 36 : id == Model::Discover && sony ? 93 : 55;
            c.label(title, x, cy - 6, 24, text, Bold, 0, -.3f, wide - 201 - keyWidth);
            c.label(sub, x, cy + 28, 18, muted, Regular, 0, 0, wide - 181);
            c.box({left + wide - 20 - keyWidth, cy - 31, keyWidth, 32}, tone, on ? 1.f : .12f, 5);
            c.label(key, left + wide - 20 - keyWidth / 2, cy - 10, 16, on ? ink : tone, Mono, .5f);
            if (on)
                c.box({x, cy + 56, 48, 4}, tone, 1, 2);
        };
        flight(0, Model::Discover, 3, tr("Apprendre à Iéna", "Learn at Iéna"),
               tr("Premier vol   ·   GPS guidé sous le pont", "First flight   ·   GPS bridge guide"), mint);
        flight(1, Model::Tunnel, 4, tr("Entrer dans le tunnel", "Enter the tunnel"),
               tr("Tuileries   ·   Libre ou chrono", "Tuileries   ·   Free or timed"), amber);
        flight(2, Model::Free, m.s.map, tr("Vol libre", "Free flight"),
               std::string(city(m.s.map)) + tr("   ·   Choisis ton départ", "   ·   Pick your takeoff"), 0x92c9ff);
        auto challenge = [&](int row, int i, const char *name, const std::string &sub, Color tone) {
            const float cy = y + 248 + row * 109;
            const Rect r{rx, cy - 47, rw, 94};
            const bool on = active(r, i, Model::homeKeys[i]);
            c.box(r, tone, on ? 1.f : .22f, 10);
            c.box({rx + 2, cy - 45, rw - 4, 90}, on ? 0x173147 : 0x102033, 1, 9);
            const float x = rx + 58;
            c.box({x - 34, cy - 34, 68, 68}, tone, .12f, 34);
            auto line = [&](float a, float b, float u, float v) { c.line(x+a, cy+b, x+u, cy+v, 3, tone); };
            if (i == Model::LastTrain) {
                c.box({x - 24, cy - 24, 48, 48}, 0x2454a8, 1, 24);
                c.label("2", x, cy + 10, 30, text, Bold, .5f);
            } else if (i == Model::TimedRuns) {
                c.box({x-14,cy-11,28,28}, tone, 1, 14);
                c.box({x-11,cy-8,22,22}, 0x13283c, 1, 11);
                line(-5,-17,5,-17); line(0,-17,0,-12); line(0,3,6,-3); line(10,-8,14,-12);
            } else if (i == Model::Photos) {
                c.box({x-18,cy-10,36,24},tone,1,5);
                c.box({x-8,cy-15,16,8},tone,1,3);
                c.box({x-8,cy-7,16,16},0x13283c,1,8);
                c.box({x-5,cy-4,10,10},tone,1,5);
            } else {
                c.box({x-13,cy-17,26,29},tone,1,6);
                c.box({x-10,cy-12,20,11},0x13283c,1,3);
                for (int t : {-1, 1}) {
                    c.box({x+t*7-2,cy+4,4,4},0x13283c,1,2);
                    line(t*7,11,t*13,18);
                }
            }
            c.label(name, rx + 115, cy - 6, 24, text, Bold, 0, 0, rw - 200);
            c.label(sub, rx + 115, cy + 28, 16, muted, Regular, 0, 0, rw - 143);
            const bool quick = i == Model::LastTrain && pad;
            const float keyWidth = quick ? 55 : 36;
            const auto key = i == Model::LastTrain ? mapKey()
                           : i == Model::TimedRuns ? "C" : i == Model::Photos ? "D" : "T";
            c.box({right - 24 - keyWidth, cy - 31, keyWidth, 32}, tone, on ? 1.f : .12f, 5);
            c.label(key, right - 24 - keyWidth / 2, cy - 10, 16, on ? ink : tone, Mono, .5f);
        };
        const auto metro = tr("Barbès à La Chapelle", "Barbès to La Chapelle");
        challenge(0, Model::LastTrain, tr("Suivre la ligne 2", "Follow line 2"),
                  !m.available ? tr("Vulkan requis   ·   Indisponible", "Needs Vulkan   ·   Unavailable")
                               : std::string(metro) + "   ·   " +
                                 (m.lastTrainBest >= 0 ? std::string(tr("Record ", "Best ")) +
                                                         std::to_string(m.lastTrainBest) + " / 100"
                                                       : tr("Dernière rame", "Last train")), 0x91c1ff);
        challenge(1, Model::TimedRuns, tr("Contre-la-montre", "Time trials"),
                  glChoice ? tr("OpenGL   ·   Chronos à Paris et Perth", "OpenGL   ·   Paris and Perth trials")
                           : tr("Circuits, médailles et records à Paris et Perth", "Circuits, medals and records in Paris and Perth"), amber);
        challenge(2, Model::Photos, tr("Défis photo", "Photo challenges"),
                  !m.available ? tr("Vulkan requis   ·   Aperçu disponible", "Needs Vulkan   ·   Preview available")
                               : tr("Paris Mystère et L’heure bleue   ·   Vulkan", "Paris Mystery and Blue Hour   ·   Vulkan"), 0x92c9ff);
        challenge(3, Model::Train, tr("Suivi de train", "Train tracking"),
                  !m.available ? tr("Vulkan requis   ·   Indisponible", "Needs Vulkan   ·   Unavailable")
                               : tr("Gare Saint-Lazare   ·   Vulkan", "Saint-Lazare station   ·   Vulkan"), mint);
        const Rect book{left, y + 652, wide, 61};
        const bool selected = active(book, Model::Passport, SDLK_K);
        c.box(book, amber, selected ? .29f : .11f, 7);
        c.label(tr("Passeport du pilote", "Pilot passport"), left + 22, y + 689, 19, text, Bold);
        c.label(pad ? (sony ? "Triangle / K" : "Y / K") : "K", left + wide - 22, y + 689, 17, amber, Mono, 1);
        const Rect plan{rx, y + 652, rw, 61};
        const bool highlighted = active(plan, Model::Plan, SDLK_P);
        c.box(plan, mint, highlighted ? .26f : .08f, 7);
        c.label(tr("Plan de vol et réglages", "Flight plan and settings"), rx + 22, y + 689, 19, text, Bold);
        c.label(pad ? (sony ? "Create / P" : "View / P") : "P", right - 22, y + 689, 17, mint, Mono, 1);
        c.label(!notice.empty() ? notice : (pad ? tr("Croix directionnelle    Naviguer", "D-pad    Navigate") : tr("Flèches    Naviguer", "Arrow keys    Navigate")),
                left, y + 760, 16, notice.empty() ? muted : amber, Bold, 0, 0, span - 368);
        c.label(std::string(confirmKey()) + tr("    Valider", "    Select"), right, y + 760, 17, mint, Bold, 1);
    }
    void photoShortcut(Rect r, bool gamepad) {
        const bool hot = button(r, MysteryKey, SDLK_D);
        const auto tone = hot ? text : amber;
        c.box(r, tone, 1, 8);
        const float x = r.x + 14, y = r.y + r.h * .5f;
        c.box({x, y - 8, 24, 17}, ink, 1, 3);
        c.box({x + 6, y - 11, 12, 6}, ink, 1, 2);
        c.box({x + 7, y - 5, 10, 10}, tone, 1, 5);
        c.box({x + 9, y - 3, 6, 6}, ink, 1, 3);
        const char *key = pad && gamepad ? (sony ? "Create/D" : "View/D") : "D";
        const float keys = pad && gamepad ? 75 : 32;
        c.label(tr("Défis photo", "Photo challenges"), x + 36, y + 6, 18, ink, Bold, 0, 0, r.w - keys - 66);
        c.box({r.x + r.w - keys - 9, y - 14, keys, 28}, ink, .91f, 5);
        c.label(key, r.x + r.w - keys / 2 - 9, y + 5, 14, tone, Mono, .5f, 0, keys - 7);
    }
    void photoChallenges() {
        const float y = top, span = right - left, wide = span * .605f, panel = left + wide + 32, bw = right - panel;
        const auto &album = m.journal();
        const bool blue = m.photoMenu == 1;
        c.emblem(left + 21, y + 51);
        c.label(tr("Défis photo", "Photo challenges"), left + 62, y + 63, 35, text, Bold);
        c.label("PARIS    /    VULKAN", right - 244, y + 57, 16, mint, Mono, 1);
        mysteryButton({right - 212, y + 26, 212, 46}, SDLK_ESCAPE,
                      std::string(backKey()) + tr("   Retour", "   Back"), text);
        c.rule(left, y + 92, span);
        c.label(activity(Settings::parisMystery), left, y + 145, 28, text, Bold);
        c.label(std::to_string(album.count) + tr(" / 50 lieux découverts", " / 50 places found"),
                left + wide, y + 143, 16, mint, Bold, 1);
        constexpr int perPage = 25;
        static_assert(mystery::places.size() == perPage * 2);
        const int start = m.photoCursor / perPage * perPage;
        const std::string turn = !pad ? tr("Page suiv.", "PgDn") : sony ? "Carré / PgDn" : "X / PgDn";
        mysteryButton({left + 221, y+111, 226, 42}, SDLK_PAGEDOWN,
                      turn + (start ? "     01 - 25" : "     26 - 50"), mint);
        const float step = (wide + 8) / 5;
        for (int i = start; i < start + perPage; ++i) {
            const Rect r{left + step * (i % 5), y + 166 + ((i-start) / 5) * 92, step - 8, 84};
            const bool hot = button(r, PhotoTile, i);
            const bool selected = !blue && i == m.photoCursor;
            const Color accent = selected || hot ? mint : album.found[i] ? 0x3c9f96 : 0x243b52;
            c.box(r, accent, 1, 4);
            printShot({r.x+3, r.y+3, r.w-6, r.h-6}, false, i, true);
            c.box({r.x+3, r.y+3, 32, 23}, selected ? mint : ink, .94f);
            c.label(mysteryNumber(i), r.x+19, r.y+20, 14, selected ? ink : text, Mono, .5f);
            if (album.found[i]) {
                const float x = r.x + r.w - 17, cy = r.y + r.h - 17;
                c.box({x-10,cy-10,20,20}, mint, 1, 10);
                c.line(x-5,cy,x-1,cy+4,2,ink);
                c.line(x-1,cy+4,x+5,cy-4,2,ink);
            }
        }
        const int id = m.photoCursor;
        c.label(mysteryNumber(id) + "    " + mysteryTitle(id), left, y + 659, 21, text, Bold, 0, 0, wide - 255);
        c.label(mysteryDifficulty(m.s.mysteryLevel), left, y + 688, 16, muted);
        mysteryButton({left + wide - 245, y + 641, 245, 51}, SDLK_J,
                      tr("J    Ouvrir la carte", "J    Open postcard"), mint, !blue && m.available);
        const Color ice = 0x92c9ff;
        const bool hot = button({panel, y + 115, bw, 580}, MysteryKey, SDLK_H);
        c.label(tr("L’heure bleue", "Blue Hour"), panel, y + 145, 28, text, Bold);
        c.box({panel, y + 166, bw, 452}, ice, blue || hot ? 1.f : .24f, 7);
        c.box({panel+2, y + 168, bw-4, 448}, 0x102033, 1, 6);
        c.image(0, {panel+9, y + 175, bw-18, 262}, false);
        c.label(tr("TOUR EIFFEL    /    TROCADÉRO", "EIFFEL TOWER    /    TROCADÉRO"),
                panel+22, y+469, 15, ice, Mono, 0, .6f, bw-44);
        c.label(tr("Cadre la tour entière.", "Frame the entire tower."),
                panel+22, y+515, 23, text, Bold, 0, 0, bw-44);
        c.label(tr("Stabilise le drone pendant 3 secondes", "Hold the drone steady for 3 seconds"),
                panel+22, y+551, 17, text, Regular, 0, 0, bw-44);
        c.label(tr("avant de déclencher.", "before taking the shot."), panel+22, y+579, 17, text);
        mysteryButton({panel, y + 641, bw, 51}, SDLK_H,
                      tr("H    Préparer la mission", "H    Set up the mission"), ice, blue && m.available);
        c.rule(left, y+721, span);
        const auto tip = !m.available ? tr("Vulkan est indisponible.", "Vulkan unavailable.")
                       : m.s.engine == Settings::gl ? tr("Choisir un défi active Paris et Vulkan.",
                                                         "Picking a challenge selects Paris and Vulkan.")
                       : pad && sony ? tr("Flèches    Carte      /      R1 ou Tab    Changer de défi",
                                          "Arrows    Postcard      /      R1 or Tab    Switch challenge")
                       : pad ? tr("Flèches    Carte      /      RB ou Tab    Changer de défi",
                                  "Arrows    Postcard      /      RB or Tab    Switch challenge")
                             : tr("Flèches    Carte      /      Tab    Changer de défi",
                                  "Arrows    Postcard      /      Tab    Switch challenge");
        c.label(tip, left, y + 762, 16, muted, Bold);
        if (m.available)
            c.label(std::string(confirmKey()) + tr("    Valider", "    Select"), right, y + 762, 17, mint, Bold, 1);
    }
    void mysteryBrief(float x) {
        const auto &s = m.s;
        const float w = right - x, y = top + 250;
        c.box({x, y, w, 326}, ink, .94f, 9);
        c.label(activity(s.activity), x + 17, y + 34, 24, text, Bold);
        mysteryButton({right - 175, y + 9, 160, 37}, SDLK_J, tr("J   Vol libre", "J   Free flight"), muted);
        Rect shot{x + 17, y + 62, 260, 162.5f};
        printShot(shot);
        button(shot, OpenChart);
        c.label("N° " + mysteryNumber(s.mysteryId) + "   /   50", x + 298, y + 86, 15, mint, Mono);
        c.label(mysteryTitle(s.mysteryId), x + 298, y + 128, 22, text, Bold, 0, 0, w - 310);
        c.label(mysteryDifficulty(s.mysteryLevel), x + 298, y + 162, 16, muted);
        c.label(departureName(s), x + 298, y + 213, 15, muted, Regular, 0, 0, w - 312);
        mysteryButton({x + 17, y + 251, w - 34, 56}, SDLK_M,
                      std::string(mapKey()) + tr("   Choisir dans le carnet", "   Choose from journal"),
                      mint, true);
    }
    void mysteryJournal() {
        const auto &s = m.s;
        const int id = s.mysteryId, level = s.mysteryLevel;
        const auto &journal = m.journal();
        const auto &score = journal.scores[id][level];
        const auto &p = mystery::places[id];
        const float x = left, w = right - left, y = top;
        const std::string back = backKey();
        const std::string compare = pad ? (sony ? tr("Carré/C", "Square/C") : "X/C") : "C";
        c.emblem(x + 21, y + 51);
        c.label(activity(s.activity), x + 62, y + 62, 34, text, Bold);
        if (!m.compareShot)
            photoShortcut({x + 355, y + 26, 224, 46}, false);
        c.label(std::to_string(journal.count) + tr(" / 50 lieux découverts", " / 50 places found"),
                right - 244, y + 57, 16, mint, Bold, 1);
        mysteryButton({right - 212, y + 26, 212, 46}, SDLK_ESCAPE,
                      back + (m.compareShot ? tr("   Carnet", "   Journal") : tr("   Plan de vol", "   Flight plan")), text);
        c.rule(x, y + 91, w);
        if (m.compareShot) {
            const float half = (w - 24) / 2;
            c.label(mysteryTitle(id), x, y + 161, 32, text, Bold);
            c.label(mysteryDifficulty(level), right, y + 161, 22, mint, Bold, 1);
            c.label(tr("RÉFÉRENCE", "REFERENCE"), x, y + 219, 16, muted, Mono, 0, 2);
            c.label(tr("MEILLEURE PRISE", "BEST SHOT"), x + half + 24, y + 219, 16, muted, Mono, 0, 2);
            printShot({x, y + 244, half, half * .625f});
            printShot({x + half + 24, y + 244, half, half * .625f}, true);
            c.label(tr("Note photo", "Photo score"), x, y + 663, 18, muted);
            c.label(std::to_string(score.score) + " / 100", x + 149, y + 663, 22, mint, Bold);
            c.label(tr("Autonomie", "Independence"), x + half + 24, y + 663, 18, muted);
            badges(x + half + 194, y + 655, score.autonomy);
            c.label(score.file, x, y + 740, 16, muted, Mono, 0, 0, w);
            return;
        }
        const float list = std::min(w * .39f, 436.f), panel = x + list + 35, wide = right - panel;
        c.label(tr("CARNET PHOTO", "PHOTO JOURNAL"), x, y + 126, 16, mint, Bold, 0, 1.6f);
        const int first = id / 15 * 15, end = std::min(first+15, int(mystery::places.size()));
        const int next = end == int(mystery::places.size()) ? 0 : end;
        mysteryButton({x + list - 173, y + 102, 173, 33}, SDLK_PAGEDOWN,
                      std::string(tr("Cartes ", "Cards ")) + mysteryNumber(next) + tr(" à ", " to ") +
                      mysteryNumber(std::min(next+14, int(mystery::places.size())-1)), mint);
        const auto &sheet = c.art.referenceSheet();
        const bool previews = !sheet.rgb.empty() && sheet.w == 2400 && sheet.h == 3000;
        for (int i = first; i < end; ++i) {
            const Rect line{x, y + 143 + 36 * (i - first), list, 34};
            const bool hot = button(line, MysteryPlace, i), active = i == id;
            if (active || hot)
                c.box(line, mint, active ? .17f : .07f, 6);
            const auto &entry = journal.scores[i][level];
            const float mid = line.y + 22;
            c.label(mysteryNumber(i), x + 13, mid, 14, active ? mint : quiet, Mono);
            if (previews)
                printShot({x + 43, line.y + 4.5f, 40, 25}, false, i);
            const float dx = previews ? 94 : 54;
            // Keep the entire answer list hidden even when the first mission is guided.
            const auto title = level == 2 ? mysteryTitle(i) : std::string(mystery::places[i].title());
            c.label(title, x + dx, mid + 1, 17, active ? mint : text, active ? Bold : Regular, 0, 0, list - dx - 103);
            if (entry.autonomy) {
                c.label(std::to_string(entry.score), x + list - 77, mid, 14, text, Mono, 1);
                badges(x + list - 57, mid - 5, entry.autonomy);
            } else if (journal.found[i])
                c.box({x + list - 23, mid - 10, 9, 9}, mint, 1, 4.5f);
        }
        c.label(tr("DIFFICULTÉ", "DIFFICULTY"), panel, y + 126, 16, mint, Bold, 0, 1.6f);
        c.label(tr("Gauche / Droite   ·   1 à 3", "Left / Right   ·   1 to 3"), right, y + 126, 14, muted, Regular, 1);
        const float slot = (wide - 16.f) / 3;
        for (int i = 0; i < 3; ++i) {
            const Rect tab{panel + (slot + 8) * i, y + 143, slot, 42};
            bool hot = button(tab, MysteryLevel, i);
            c.box(tab, mint, level == i ? 1.f : hot ? .2f : .09f, 7);
            c.label(mysteryDifficulty(i), tab.x + slot / 2, tab.y + 27, 17, level == i ? ink : text, Bold, .5f);
        }
        const Rect shot{panel, y + 203, wide, 334};
        printShot(shot);
        c.label(mysteryTitle(id), panel, y + 576, 26, text, Bold, 0, 0, wide - 190);
        if (score.autonomy)
            mysteryButton({right - 174, y + 546, 174, 42}, SDLK_C, compare + tr("   Comparer", "   Compare"), amber);
        c.label(!level ? tr("Suis le guidage GPS jusqu’au point de vue.", "Follow GPS to the viewpoint.")
                      : level == 1 ? p.area() : tr("Retrouve cette vue sans guidage.", "Find this view without guidance."),
                panel, y + 607, 18, mint, Bold, 0, 0, wide - 206);
        c.label(std::string(shutterKey()) + tr("   Photo", "   Shoot"), right, y + 607, 16, amber, Bold, 1, 0, 195);
        c.label(level == 1 && previews ? p.clue() : tr("Déclenche en vol. La stabilité rapporte des points.", "Shoot in flight. Holding steady earns points."),
                panel, y + 634, 17, text, Regular, 0, 0, wide);
        if (!notice.empty())
            c.label(notice, panel, y + 673, 16, amber, Bold, 0, 0, wide);
        else if (level)
            c.label(std::string(pad ? (sony ? "Triangle/I" : "Y/I") : "I") +
                        tr("   Indice en vol   /   Une étoile en moins, note photo intacte",
                           "   In-flight hint   /   Costs one star, no change to photo score"),
                    panel, y + 673, 15, muted, Regular, 0, 0, wide);
        c.rule(x, y + 697, w);
        const auto streetKey = pad ? (sony ? "Triangle/U" : "Y/U") : "U";
        mysteryButton({x, y + 719, 213, 52}, SDLK_U, std::string(streetKey) + tr("   Ma rue", "   My street"), text);
        if (s.streetLaunch()) {
            c.label(nav::places()[s.streetId].name, x + 231, y + 742, 17, mint, Bold, 0, 0, w - 604);
            mysteryButton({x + 231, y + 747, 254, 31}, SDLK_F,
                          std::string(pad ? "R3/F" : "F") + tr("  Départ de la mission", "  Mission start"), muted);
        } else
            c.label(departureName(s), x + 231, y + 751, 16, muted);
        mysteryButton({right - 339, y + 719, 339, 52}, SDLK_SPACE,
                      std::string(launchKey()) + tr("   Partir en mission", "   Start mission"), mint, true);
    }
    void missionBrief(float base) {
        const float y = top + 250, w = right - base;
        c.box({base, y, w, 326}, ink, .91f, 9);
        const bool rail = Settings::railMission(m.s.activity);
        c.label(rail ? activity(m.s.activity) : tr("L’heure bleue", "Blue Hour"),
                base + 16, y + 34, 24, text, Bold, 0, 0, w - 200);
        missionShortcut({right - 177, y + 7, 167, 36}, m.s.activity, true);
        missionChart({base + 13, y + 56, w - 26, 181}, false);
        if (m.s.activity == Settings::lastTrain) {
            c.label(std::string(launchKey()) + tr("   Lancer   /   3 s à quai   /   83 s de suivi",
                                                  "   Launch   /   3 s at the platform   /   83 s tracking"),
                    base + 16, y + 269, 16, mint, Bold, 0, 0, w - 32);
            c.label(tr("Garde 6 m d’écart. Freine en arrivant à La Chapelle.",
                       "Keep a 6 m gap. Brake as you approach La Chapelle."),
                    base + 16, y + 301, 16, text, Regular, 0, 0, w - 32);
            return;
        }
        if (rail) {
            c.label(std::string(launchKey()) + tr("   Lancer   /   3 s à quai   /   25 s de suivi",
                                                  "   Launch   /   3 s at the platform   /   25 s tracking"),
                    base + 16, y + 269, 16, mint, Bold, 0, 0, w - 32);
            c.label(tr("Reste 6 m derrière la rame et centre la cabine arrière.",
                       "Stay 6 m behind the train and keep the rear cab centred."),
                    base + 16, y + 301, 16, text, Regular, 0, 0, w - 32);
            return;
        }
        c.label(tr("Zone de 45 m de rayon   /   150 m au-dessus de la Seine",
                   "45 m radius   /   150 m above the Seine"), base + 16, y + 269, 16, mint, Bold, 0, 0, w - 32);
        const std::string shutter = shutterKey();
        c.label(tr("Cadre toute la tour et reste stable 3 s.", "Fit the entire tower and hold steady for 3 s."),
                base + 16, y + 301, 16, text, Regular, 0, 0, w - 226);
        c.label(shutter + tr("   Photo", "   Shoot"), right - 16, y + 301, 16, amber, Bold, 1, 0, 184);
    }
    void chartThumbnail(Rect card) {
        const int map = m.s.map, focus = m.s.departure();
        const bool race = m.s.activity == 3;
        const bool hot = button(card, OpenChart);
        const auto pads = sites(map);
        c.box({card.x - 2, card.y - 2, card.w + 4, card.h + 4}, mint, hot ? 1.f : .53f, 5);
        if (race) {
            // Fit only the remaining route after a sector restart.
            const auto &course = cityTrials[m.s.trial];
            V start = course.startPosition(m.s.trialSector);
            auto [lo, hi] = Chart::routeBounds(course, m.s.trialSector);
            Chart detail(
                card, (lo + hi) * .5,
                std::max({1.8f, float(hi.x - lo.x) / (card.w - 48), float(hi.z - lo.z) / (card.h - 48)}));
            detail.paint(c, map);
            detail.route(c, course, m.s.trialSector);
            int startSite = focus;
            if (course.layout == CityTrial::Route::Verrieres && m.s.trialSector)
                startSite = m.s.trialSector == 2 ? passage_site::verdeau : passage_site::jouffroy;
            if (course.sentier() && m.s.trialSector == 2)
                startSite = passage_site::caire;
            beacon(c, detail.project(start), startSite, true, true);
        } else {
            // Keep the selected takeoff in view without spreading labels over neighbouring sites.
            const V origin = m.s.streetLaunch() ? V(.1 * m.s.streetX, 0., .1 * m.s.streetZ) : pads[focus].probe;
            Chart overview(card, origin, (map ? 12600.f : 9660.f) / card.w);
            overview.constrain(map);
            overview.paint(c, map);
            for (int i = 0; i < int(pads.size()); ++i) {
                const Rect p = overview.project(pads[i].probe);
                if ((i == focus && !m.s.streetLaunch()) || !overview.shown(p))
                    continue;
                c.box({p.x + 9, p.y + 9, 12, 12}, ink, 1, 6);
                c.box({p.x + 11, p.y + 11, 8, 8}, trialAt(map, i) >= 0 ? amber : 0x80caff, 1, 4);
            }
            if (m.s.streetLaunch()) {
                auto p = overview.project(origin);
                c.box({p.x, p.y, 30, 30}, ink, 1, 15);
                c.box({p.x+5, p.y+5, 20, 20}, mint, 1, 10);
            } else
                beacon(c, overview.project(origin), focus, true, true);
        }
        if (m.canNavigate())
            destinationButton({card.x + 11, card.y + 10,
                               m.destination(m.s.destination) ? std::min(card.w - 195, 335.f) : 151.f, 36});
        if (m.canNavigate() && m.available && m.s.engine == Settings::vulkan) {
            streetShortcut({card.x + 11, card.y + 55, pad ? 235.f : 156.f, 36});
            mysteryButton({card.x + card.w - 200, card.y + 55, 189, 36}, SDLK_J,
                          std::string("J   ") + activity(Settings::parisMystery), amber);
            missionShortcut({card.x + 11, card.y + card.h - 46, 234, 36}, Settings::blueHour);
            missionShortcut({card.x + card.w - 233, card.y + card.h - 46, 222, 36}, Settings::trainFollow);
        }
        const float x = card.x + card.w - 29, y = card.y + 28;
        const Color fg = hot ? ink : mint;
        Rect expand = race ? Rect{x - 62, y - 18, 80, 36} : Rect{x - 138, y - 18, 156, 36};
        c.box(expand, hot ? mint : ink, .97f, 7);
        if (!race)
            c.label(tr("Agrandir", "Expand"), expand.x + 10, y + 6, 16, fg, Bold, 0, 0, 75);
        c.label(mapKey(), x - 36, y + 5, 14, hot ? ink : text, Mono, .5, 0, 38);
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
            clipState == SitePreview::Pending ? "3 s" : std::string(pad ? "R3/P  " : "P  ") + action;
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
            Rect b = m.canNavigate() ? Rect{201.f + 96 * i, 14, 91, 44} : Rect{210.f + 132 * i, 14, 125, 44};
            bool hot = button(b, FilterSites, i);
            const Color tint = i == 1 ? amber : i == 0 ? 0x80caff : mint;
            bool selected = m.filter == i;
            c.box(b, tint, selected ? 1.f : hot ? .23f : .09f, 7);
            c.label(labels[i], b.x + b.w / 2, b.y + 28, 16, selected ? ink : tint, Bold, .5, 0, b.w - 12);
        }
        if (m.canNavigate())
            destinationButton({491, 14, 132, 44});
        const float zx = m.canNavigate() ? (620 + c.w - 449) / 2 - 26 : (600 + c.w - 449) / 2 - 26;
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
    // Profile of the flight line, not of the terrain. Use the same height
    // datum as the FPV HUD and start at the selected timing gate.
    void circuitAltitude(Rect panel, const CityTrial &track) {
        const int first = track.markForGate(m.sector);
        const double start = track.markStation(first);
        const double length = track.markStation(track.markCount() - 1) - start;
        const auto [low, high] = Chart::routeBounds(track, m.sector);
        const int bottom = int(std::floor(low.y / 5.)) * 5;
        const int topLevel = std::max(bottom + 10, int(std::ceil(high.y / 5.)) * 5);
        const float left = panel.x + 59, right = panel.x + panel.w - 19;
        auto y = [&](double h) {
            return panel.y + 142.f - 91.f * float((h - bottom) / (topLevel - bottom));
        };
        auto point = [&](double d, double h) {
            return F2(left + (right - left) * float((d - start) / length), y(h));
        };
        c.label(tr("PROFIL DE VOL", "FLIGHT PROFILE"), panel.x, panel.y - 10, 13, mint, Bold, 0, 1.1);
        c.box(panel, 0x112131, 1.f, 8);
        c.label(track.markName(first), panel.x + 14, panel.y + 25, 16, text, Bold, 0, 0, 126);
        c.chevron(panel.x + panel.w * .5f, panel.y + 19, 1, amber);
        c.label(track.markName(track.markCount() - 1), panel.x + panel.w - 14, panel.y + 25, 16,
                text, Bold, 1, 0, 126);
        for (int h = bottom; h <= topLevel; h += 5) {
            c.label(std::to_string(h) + " m", left - 11, y(h) + 4, 12, muted, Mono, 1);
            c.line(left, y(h), right, y(h), 1, quiet);
        }
        auto prev = point(start, track.mark(first).y);
        Chart::routePoints(track, m.sector, [&](V p) {
            auto next = point(track.station(p), p.y);
            c.line(prev.x, prev.y, next.x, next.y, 2.5f, amber);
            prev = next;
        });
        for (int i = first; i < track.markCount(); ++i) {
            auto p = point(track.markStation(i), track.mark(i).y);
            const float size = track.timedGate(i) >= 0 ? 5 : 3;
            const auto tint = i == first ? mint : track.timedGate(i) >= 0 ? amber : text;
            c.box({p.x - size, p.y - size, size * 2, size * 2}, tint, 1, size);
        }
        c.label("0 m", left, panel.y + 164, 13, text, Mono, .5);
        c.label(std::to_string(std::lround(length)) + " m", right, panel.y + 164, 13, text, Mono, 1);
        c.label(tr("Altitude par rapport à la Seine", "Height above the Seine"),
                panel.x + 14, panel.y + 185, 13, muted);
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
        const char *unit = timed ? (count == 1 ? tr(" défi", " trial") : tr(" défis", " trials"))
                                 : (count == 1 ? tr(" lieu", " site") : tr(" lieux", " sites"));
        c.label(std::to_string(count) + unit, lx + 3, 121, 19, text, Bold);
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
            const int i = m.matches[at], id = m.chartCourse(i), site = m.chartPad(i);
            const bool highlighted = i == focus;
            const Rect item{lx, firstY + rowH * (at - first), 315, rowH};
            button(item, Pick, i);
            float mid = item.y + rowH / 2;
            if (highlighted)
                c.box(item, timed ? amber : mint, .14f, 5);
            else
                c.rule(lx, mid + rowH / 2, 315);
            Color tone = highlighted ? (timed ? amber : mint) : text;
            c.label((site < 9 ? "0" : "") + std::to_string(site + 1), lx + 10, mid + 5, 15,
                    id >= 0 ? amber : 0x80caff, Mono);
            c.label(timed || site != i ? cityTrials[id].name() : siteText(pads[site].name),
                    lx + 45, mid + 5, 16, tone, highlighted ? Bold : Regular, 0, 0, 211);
            if (id >= 0) {
                button({lx + 259, mid - 14, 28, 28}, ChartTrial, i);
                c.box({lx + 266, mid - 7, 14, 14}, amber, 1, 7);
                c.box({lx + 269, mid - 4, 8, 8}, ink, 1, 4);
            }
            if (m.s.starred(map, site))
                c.label("*", lx + 299, mid + 9, 21, mint, Bold, .5);
        }
        if (!count)
            return;
        if (m.routeProfile())
            return circuitAltitude(preview, cityTrials[m.chartTrial()]);
        if (clipState == SitePreview::Missing) {
            const int course = m.chartTrial();
            if (timed && course >= 0 && cityTrials[course].ventre())
                return circuitAltitude(preview, cityTrials[course]);
            const auto &site = pads[m.chartPad(focus)];
            Chart closeup(preview, site.probe, 1.7f);
            closeup.paint(c, map);
            beacon(c, closeup.project(site.probe), m.chartPad(focus), true, false);
            c.label(tr("VUE LOCALE", "LOCAL VIEW"), lx, preview.y - 10, 13, muted, Bold, 0, 1.1);
        } else
            siteVideo(map, preview);
    }
    void circuitLabels(const Chart &chart, const CityTrial &track) {
        // Numbered callouts remain legible even when another departure
        // shares a timing gate. Alternate sides around the tight bends.
        const auto frame = chart.frame;
        const int first = track.markForGate(m.sector);
        std::vector<Rect> occupied;
        for (int item : m.matches)
            occupied.push_back(chart.pins[item]);
        Chart::routePoints(track, m.sector, [&](V p) {
            auto r = chart.project(p);
            occupied.push_back({r.x + 10, r.y + 10, 10, 10});
        });
        for (int i = first; i < track.markCount(); ++i) {
            const Rect pin = chart.project(track.mark(i));
            if (!chart.shown(pin))
                continue;
            const float x = pin.x + 15, y = pin.y + 15;
            const auto name = track.markName(i);
            const float w = 44 + 7.6f * std::string_view(name).size();
            Rect box{};
            const float preferred = i % 2 ? -1.f : 1.f;
            auto fits = [&](float side, float dy) {
                box = {x + side * 37 - (side < 0 ? w : 0), y + dy - 15, w, 30};
                if (box.x < frame.x + 8 || box.x + w > frame.x + frame.w - 8 ||
                    box.y < frame.y + 50 || box.y + box.h > frame.y + frame.h - 42)
                    return false;
                return std::none_of(occupied.begin(), occupied.end(), [&](Rect p) {
                    return p.x < box.x + w + 3 && p.x + p.w > box.x - 3 &&
                           p.y < box.y + box.h + 3 && p.y + p.h > box.y - 3;
                });
            };
            if (!fits(preferred, 0) && !fits(-preferred, 0) &&
                !fits(preferred, -36) && !fits(-preferred, -36) &&
                !fits(preferred, 36) && !fits(-preferred, 36))
                continue;
            occupied.push_back(box);
            const auto tint = i == first ? mint : track.timedGate(i) >= 0 ? amber : text;
            c.line(x, y, box.x > x ? box.x : box.x + w, box.y + 15, 1, tint);
            c.box(box, ink, .94f, 7);
            c.box({box.x + 6, box.y + 5, 20, 20}, tint, 1, 10);
            c.label(std::to_string(i + 1), box.x + 16, box.y + 20, 14, ink, Mono, .5);
            c.label(name, box.x + 33, box.y + 20, 14, tint, Bold, 0, 0, w - 42);
        }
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
        if (!map) {
            chart.maskExterior(c);
            chart.border(c);
        }
        const bool annotate = timed && course >= 0 && cityTrials[course].circuit() && m.zoom == 3;
        if (timed && course >= 0) {
            chart.route(c, cityTrials[course], m.sector);
            if (annotate)
                circuitLabels(chart, cityTrials[course]);
        }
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
            c.label(pad ? (sony ? tr("L1/R1/C  Ville   Triangle/Tab  Filtre   Create/S  Secteur",
                                     "L1/R1/C  City   Triangle/Tab  Filter   Create/S  Sector")
                                : tr("LB/RB/C  Ville   Y/Tab  Filtre   View/S  Secteur",
                                     "LB/RB/C  City   Y/Tab  Filter   View/S  Sector"))
                        : tr("C   Ville     Tab   Filtre     S   Secteur     Molette   Zoom",
                             "C   City     Tab   Filter     S   Sector     Wheel   Zoom"),
                    270, area.y + 32, 14, muted, Regular, .5, 0, 388);
        }
        // The game data is credited in full in assets/<city>/NOTICE.txt.
        const float creditWidth = map ? 320 : 334;
        const float corner = area.x + area.w - 10;
        c.box({corner - creditWidth, area.y + area.h - 34, creditWidth, 24}, ink, .8f, 5);
        c.label(map ? "© OpenStreetMap contributors · City of Perth" : "© IGN · BD TOPO · © OpenStreetMap contributors", corner - 8,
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
        if (!map) {
            const float edge = area.x + bar + 111;
            const float available = corner - creditWidth - edge - 8;
            const bool canPick = m.canPickStreet() && available >= 252;
            const float legend = canPick ? std::min(notice.empty() ? 272.f : 350.f, available) : 100.f;
            c.box({edge, bottom - 41, legend, 31}, ink, .88f, 6);
            c.line(edge + 10, bottom - 25, edge + 30, bottom - 25, 2.4f, 0xff9986);
            c.label(tr("62,85 km²", "62.85 km²"), edge + 38, bottom - 20, 14, text, Bold);
            if (canPick)
                c.label(notice.empty() ? tr("Cliquer sur une rue", "Click a street") : notice,
                        edge + 108, bottom - 20, 14, notice.empty() ? mint : amber, Bold, 0, 0, legend - 115);
        }
        if (m.canPickStreet() && m.zoom == 0 && m.query.empty()) {
            // Search anchors, not numbered pads. Leave all existing pin hit
            // boxes intact, even on the narrowest launcher layout.
            struct StreetLabel { const char *street, *caption; };
            for (const auto &label : {StreetLabel{"Rue de Belleville", "Belleville"},
                                      StreetLabel{"Place Gambetta", "Gambetta"},
                                      StreetLabel{"Rue Montgallet", "Montgallet"}}) {
                const auto ids = nav::search(label.street, 1);
                if (ids.empty() || !street_launch::validStreet(ids.front()))
                    continue;
                const auto &place = nav::places()[ids.front()];
                const auto p = chart.project({place.x, 0., place.z});
                const float px = p.x + 15, py = p.y + 15;
                Rect tag{px - 8, py - 13, 114, 26};
                if (tag.x + tag.w > area.w - 6)
                    tag.x = px - tag.w + 8;
                if (!chart.shown(tag) || std::any_of(m.matches.begin(), m.matches.end(), [&](int i) {
                        auto b = chart.pins[i];
                        return b.x < tag.x + tag.w + 3 && b.x + b.w > tag.x - 3 &&
                               b.y < tag.y + tag.h + 3 && b.y + b.h > tag.y - 3;
                    }))
                    continue;
                const bool hot = button(tag, ChartStreet, ids.front());
                c.box(tag, hot ? mint : ink, hot ? 1.f : .91f, 6);
                c.box({px - 3, py - 3, 6, 6}, hot ? ink : mint, 1, 3);
                c.label(label.caption, tag.x + (px < tag.x + 12 ? 18 : 8), py + 5, 14,
                        hot ? ink : mint, Bold, 0, 0, tag.w - 25);
            }
        }
        if (m.chartList)
            chartResults(lx, bottom);
        for (int i : m.matches) {
            const auto pin = chart.pins[i];
            if (!chart.shown(pin))
                continue;
            button(pin, Marker, i);
            if (i != focus)
                beacon(c, pin, m.chartPad(i), false, i == m.chartSite(), m.chartCourse(i) >= 0);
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
        const auto &site = pads[m.chartPad(focus)];
        auto pin = chart.pins[focus];
        if (chart.shown(pin))
            beacon(c, pin, m.chartPad(focus), true, focus == m.chartSite(), timed);
        if (!annotate && chart.shown(pin)) {
            const float fx = pin.x + 15, fy = pin.y + 15;
            const auto label = timed ? cityTrials[course].name() : siteText(site.name);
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
        bool starred = m.s.starred(map, m.chartPad(focus));
        action({x + 267, foot - 28, 115, 42}, Favorite, focus,
               std::string(pad ? "L3/F  " : "F  ") + (starred ? tr("Retirer", "Remove") : tr("Favori", "Save")),
               mint, starred);
        action({x + 391, foot - 28, 155, 42}, ChartFree, focus,
               (timed ? std::string(pad && sony ? tr("Carré/X", "Square/X") : "X") : std::string(confirmKey())) +
                   "  " + tr("Vol libre", "Free flight"),
               0x80caff, !timed);
        if (course >= 0) {
            const std::string key = timed ? confirmKey() : pad && sony ? tr("Carré/X", "Square/X") : "X";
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
            c.label(std::string(backKey()) + tr("   Retour", "   Back"),
                    lx + 315, foot, 16, text, Regular, 1);
        }
    }
    void places() {
        if (m.tab == RadioTab) {
            const float x = left + width + 43;
            const Rect panel{x, top + 124, right - x, 572};
            if (m.usb.open)
                return drawUsbAccess(c, panel, m.usb, m.djiState);
            if (m.monitor)
                return drawRadioMonitor(c, *m.monitor, panel, m.djiState, m.usb.state);
            return drawRadioPanel(c, m.radio, panel, m.switchPage);
        }
        const float base = left + width + 87, block = (right - base - 24) / 3;
        if (m.tab == FlightPlan)
            shortcuts(base);
        else {
            const float y = top + 124;
            c.box({base, y, right - base, 82}, ink, .8f, 9);
            const auto flight = m.s.forFlight();
            c.label(activity(m.s.activity), base + 18, y + 32, 21, text, Bold);
            const char *modes[]{"GPS", "Altitude", "Angle", "Acro", "Sport"};
            if (!m.s.activity || m.s.activity >= 3)
                c.label(modes[m.s.activity == 3 ? 4 : flight.mode], right - 18, y + 32, 17, text, Bold, 1);
            c.label(departureName(m.s),
                    base + 18, y + 60, 15, mint, Mono, 0, .7f, right - base - 168);
            c.label(cameraName(m.s.activity == 3 ? 1
                               : m.s.engine      ? flight.camera
                                                 : m.s.openGLCamera()),
                    right - 18, y + 60, 16, text, Bold, 1);
        }
        if (m.tab == Physics)
            physicsPanel(base);
        if (m.tab == FlightPlan && m.s.activity == Settings::parisMystery)
            mysteryBrief(base);
        else if (m.tab == FlightPlan && m.s.mission())
            missionBrief(base);
        else if (m.tab == FlightPlan && m.s.activity == 3) {
            trialProfile(base);
            const auto &track = cityTrials[m.s.trial];
            if (track.circuit())
                circuitSectors(track, base, right - base - 194);
            else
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
            count(right - 118, amber, trialCount(m.s.map), tr("chronos", "trials"));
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
        switch (m.s.forFlight().vkQuality) {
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
        if (m.monitor) {
            if (m.usb.open)
                return tr("Les radios FPV 2 et 3 utilisent le joystick USB.",
                          "FPV 2 and 3 use the USB joystick.");
            if (m.djiState == rcn3::State::Permission)
                return tr("Laisse la radio allumée et le drone éteint.",
                          "Keep the controller on and the drone off.");
            if (m.pendingSerialEdit())
                return tr("Enregistre ou annule avant de changer de modèle.",
                          "Save or cancel before changing models.");
            if (m.monitor->index >= 0 && r.list[m.monitor->index].gamepad)
                return tr("Manette en test. Retour avec Échap ou la souris.",
                          "Testing gamepad. Use Esc or the mouse to go back.");
            if (m.monitor->fpv != rcn3::fpv::Model::Unknown)
                return rcn3::fpv::hint(m.monitor->fpv, english);
            return m.monitor->index < 0 ? tr("Le test démarre dès la connexion.", "Testing begins on connection.")
                : tr("Les barres pâles indiquent le débattement mesuré.",
                     "Pale bars indicate the measured range.");
        }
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
            return tr("RC-N ou FPV ? Ouvre le diagnostic USB.",
                      "RC-N or FPV? Open USB diagnostics.");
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
        c.label(m.usb.open ? tr("Accès USB des RC-N", "RC-N USB access")
                          : m.monitor ? tr("Diagnostic USB", "USB diagnostics")
                          : m.switchPage ? tr("Interrupteurs", "Switches") : heading(m.tab),
                left, top + 169, 38, text,
                Bold, 0, -.8);
        if (m.tab == FlightPlan)
            photoShortcut({left + width - 244, top + 126, 244, 51}, m.s.activity != Settings::blueHour);
        const float height = std::min(62.f, 350.f / m.rows.size());
        for (unsigned i = 0; i < m.rows.size(); i++)
            row(m.rows[i], int(i), top + 194 + height * i, height);
        std::string info;
        switch (m.tab) {
        case FlightPlan:
            if (!m.canLaunch() && m.s.streetLaunch())
                info = tr("Ma rue nécessite Vulkan.", "Street takeoff requires Vulkan.");
            else if (!m.canLaunch() && m.s.mission())
                info = tr("Vulkan est requis pour cette mission.", "This mission requires Vulkan.");
            else if (!m.canLaunch())
                info = tr("Vulkan indisponible. Choisis Auto ou OpenGL.",
                          "Vulkan unavailable. Select Auto or OpenGL.");
            else if (m.openGLAlternative && !m.s.engine && m.row <= 0)
                info = tr("OpenGL pour ce vol. Préférence conservée.",
                          "OpenGL for this flight. Preference preserved.");
            else if (m.s.engine && m.s.renderer == Settings::gl && m.row <= 0)
                info = tr("Vulkan pour ce vol. Préférence OpenGL conservée.",
                          "Vulkan for this flight. OpenGL preference preserved.");
            else if (Settings::railMission(m.s.activity))
                info = pad ? tr("Vitesse   ·   Manche droit ou flèches Haut/Bas",
                                "Speed   ·   Right stick or Up/Down arrows")
                           : tr("Sport FPV   ·   Ajuste ta vitesse avec les flèches Haut et Bas.",
                                "Sport FPV   ·   Match speed with the Up and Down arrows.");
            else if (m.s.activity == Settings::parisMystery)
                info = pad ? tr("L3/M   Carnet des 50 missions   /   J   Vol libre", "L3/M   50-mission journal   /   J   Free flight")
                           : tr("M   Carnet des 50 missions   /   J   Vol libre", "M   50-mission journal   /   J   Free flight");
            else if (m.s.activity == Settings::blueHour)
                info = tr("Vulkan   ·   GPS et caméra FPV   ·   Vent coupé",
                          "Vulkan   ·   GPS and FPV camera   ·   Wind off");
            else if (m.s.map < 2 && !m.s.activity && m.row >= 0 && m.rows[m.row].field == &Settings::site)
                info = tr("Ouvre la carte pour choisir ton lieu de départ.",
                          "Open the map to pick your launch site.");
            else if (m.s.streetLaunch() && (m.row == 0 || m.row < 0))
                info = tr("Décollage dans ma rue sous Vulkan uniquement.", "Street takeoff requires Vulkan.");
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
                info = cityTrials[m.s.trial].hint(m.s.trialSector);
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
                info += pad ? (sony ? "Triangle/C" : "Y/C") : "C";
                info += tr("     /     Vue verticale   ", "     /     Top-down   ");
                info += pad ? (sony ? "L1 + Triangle/V" : "LB + Y/V") : "V";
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
            else if (m.s.engine && !m.s.forFlight().hud)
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
        if (m.monitor) {
            c.box(b, ink, .85f, 7);
            c.label(tr("Test sans décollage", "Takeoff disabled"), left + 20, b.y + 31, 17, mint, Bold);
            c.label(tr("Tes profils et ton étalonnage sont préservés.", "Profiles and calibration stay unchanged."),
                    left + 20, b.y + 55, 15, muted, Regular, 0, 0, width - 40);
            return;
        }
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
        const float span = (right - left) / 6;
        int column = 0;
        auto pair = [&](const char *key, const char *label) {
            const float x = left + column++ * span;
            c.label(key, x, top + 758, 15, text, Mono, 0, 0, span - 10);
            c.label(label, x, top + 781, 14, muted, Regular, 0, 0, span - 10);
        };
        pair(pad ? (sony ? "L1/R1 · Tab" : "LB/RB · Tab") : "Tab", tr("Onglets", "Tabs"));
        pair(pad ? "D-pad · ↑ ↓ ← →" : "↑ ↓ ← →", tr("Régler", "Adjust"));
        if (m.row < 0 || !m.rows[m.row].slider())
            pair(confirmKey(), tr("Valider", "Select"));
        if (m.switchPage && m.radio.listening < 0)
            pair(!pad ? tr("Suppr", "Del") : sony ? tr("Carré/Suppr", "Square/Del") : tr("X/Suppr", "X/Del"),
                 tr("Effacer", "Clear"));
        else if (!m.monitor && !m.editingRadio())
            pair(launchKey(), launchLabel());
        pair(pad ? (sony ? "Triangle/L" : "Y/L") : "L", tr("Langue", "Language"));
        const bool cancel = !m.monitor && m.editingRadio() && (!m.switchPage || m.radio.listening >= 0);
        pair(backKey(), cancel ? tr("Annuler", "Cancel") : m.tab == FlightPlan ? (m.fromHome ? tr("Accueil", "Home") : tr("Quitter", "Quit")) : tr("Retour", "Back"));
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
        const auto confirm = std::string(confirmKey()) + tr("   Valider", "   Select");
        const auto cancel = std::string(backKey()) + tr("   Annuler", "   Cancel");
        c.label(confirm, x + 30, y + 66, 14, mint, Regular, 0, 0, width * .5f - 35);
        c.label(cancel, x + width - 30, y + 66, 14, muted, Regular, 1, 0, width * .5f - 35);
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
        if (m.passportPage)
            return passportView(*m.passportPage);
        if (m.photoMenu >= 0)
            return photoChallenges();
        if (m.home >= 0)
            return welcome();
        if (m.mysteryBook())
            return mysteryJournal();
        if (m.missionMap) {
            c.label(activity(m.s.activity), 30, 45, 24, text, Bold);
            c.label(tr("NORD EN HAUT", "NORTH UP"), c.w - 30, 45, 14, mint, Mono, 1);
            missionChart({28, 72, c.w - 56, c.h - 148}, true);
            const auto details = m.s.activity == Settings::lastTrain
                ? tr("3 s à quai   /   83 s de suivi   /   Garde 6 m d’écart avant de freiner",
                     "3 s at the platform   /   83 s tracking   /   Keep a 6 m gap before braking")
                : m.s.activity == Settings::trainFollow
                ? tr("3 s à quai   /   25 s de suivi   /   Reste 6 m derrière la cabine",
                     "3 s at the platform   /   25 s tracking   /   Stay 6 m behind the cab")
                : tr("Trocadéro   /   Rayon 45 m   /   Altitude 150 m   /   Stabilité 3 s",
                     "Trocadéro   /   Radius 45 m   /   Height 150 m   /   Hold 3 s");
            c.label(details, 30, c.h - 29, 17, text, Bold);
            button({c.w - 200, c.h - 70, 190, 62}, OpenChart);
            c.label(std::string(pad ? (sony ? tr("Rond/M", "Circle/M") : "B/M") : "M") + tr("   Retour", "   Back"),
                    c.w - 30, c.h - 29, 16, mint, Bold, 1, 0, 161);
            return;
        }
        if (m.editingDestination)
            return destinationChart();
        if (m.street.open())
            return streetChart();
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

#include "passport_view.hpp"
