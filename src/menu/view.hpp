#pragma once
#include "canvas.hpp"
#include "model.hpp"

namespace ik::menu {
enum Target {
    RowBody,
    Decrease,
    Increase,
    SetEngine,
    SetPreset,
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
            return tr("Pour les décorations, choisis Moyen dynamique ou Standard.",
                      "Select Dynamic medium or Standard for Christmas lights.");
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
        float x = left + 244;
        for (int i = 0; i < TabCount; i++) {
            const char *name = tabName(i);
            float len = c.label(name, x, top + 59, 16, m.tab == i ? mint : muted, Bold);
            bool over = button({x - 12, top + 22, len + 24, 69}, SetTab, i);
            if (m.tab == i || over)
                c.box({x, top + 89, len, 3}, m.tab == i ? mint : text);
            x += len + 35;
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
    void places() {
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
            c.label(siteText(sites(m.s.map)[m.s.departure()].name), base + 18, y + 60, 15, mint, Mono, 0, .7f,
                    right - base - 168);
            c.label(cameraName(m.s.activity == 3 ? 1
                               : m.s.engine      ? m.s.camera
                                                 : m.s.openGLCamera()),
                    right - 18, y + 60, 16, text, Bold, 1);
        }
        const char *country[] = {"FRANCE", tr("AUSTRALIE", "AUSTRALIA"), tr("ALPES", "ALPS")};
        c.box({base + 2, top + 480, 7, 7}, amber, 1, 3.5);
        std::string meta = country[m.s.map];
        meta += "   /   " + std::to_string(sites(m.s.map).size()) + tr(" DÉPARTS", " LAUNCH SITES");
        c.label(meta, base + 21, top + 489, 14, text, Mono, 0, 1.8);
        c.label(city(m.s.map), base - 3, top + 562, 67, text, Bold, 0, -1.7);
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
                Regular, 0, 0, r.action == Edit ? 188 : width - 60);
        if (r.action != Edit) {
            if (r.action == Listen) {
                if (m.playing)
                    c.box({left + width - 24, mid - 6, 13, 13}, mint, 1, 2);
                else
                    for (int j = 0; j < 12; j++)
                        c.box({left + width - 24 + float(j), mid - 7 + j * .55f, 1.15f, 14 - j * 1.1f},
                              r.enabled ? mint : quiet);
            } else
                c.chevron(left + width - 16, mid, 1, mint);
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
    void options() {
        c.label(heading(m.tab), left, top + 169, 38, text, Bold, 0, -.8);
        const float height = std::min(62.f, 350.f / m.rows.size());
        for (unsigned i = 0; i < m.rows.size(); i++)
            row(m.rows[i], int(i), top + 194 + height * i, height);
        std::string info;
        switch (m.tab) {
        case FlightPlan:
            if (!m.canLaunch())
                info = tr("Vulkan indisponible. Choisis Auto ou OpenGL.",
                          "Vulkan unavailable. Select Auto or OpenGL.");
            else if (!m.available && (m.row == 0 || (m.row < 0 && !m.s.activity)))
                info = tr("OpenGL actif. Vulkan est absent de cette version.",
                          "Using OpenGL. This build has no Vulkan support.");
            else if (m.s.renderer == Settings::automatic && (m.s.activity == 3 || m.s.activity == 4) &&
                     m.row == 0)
                info = tr("Auto utilise OpenGL pour cette activité.", "Auto uses OpenGL for this activity.");
            else if (m.row == 0 || (m.row < 0 && !m.s.activity && m.s.mode == 0))
                info = m.s.renderer == Settings::automatic
                           ? tr("Auto privilégie Vulkan et passe à OpenGL si nécessaire.",
                                "Auto tries Vulkan first, then OpenGL if needed.")
                           : tr("Moteur imposé. Choisis Auto pour la bascule de secours.",
                                "Renderer locked. Select Auto to enable fallback.");
            else if (m.row == 1 && m.s.engine)
                info = m.s.vkQuality == 1   ? tr("Moyen vise 60 FPS et adapte la résolution en vol.",
                                                 "Medium targets 60 FPS with adaptive resolution.")
                       : m.s.vkQuality == 0 ? tr("Éco réduit les animations et coupe le MSAA.",
                                                 "Eco reduces animations and disables MSAA.")
                                            : tr("Standard conserve la résolution complète.",
                                                 "Standard keeps full resolution.");
            else if (m.s.activity == 3)
                info = tr("Rivoli · Contre-la-montre en Sport, caméra FPV.",
                          "Rivoli · Timed run in Sport with the FPV camera.");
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
                info = tr("Acro · Contrôle manuel sans stabilisation.",
                          "Acro · Manual controls without self-levelling.");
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
            if (m.s.engine && !m.s.hud)
                info =
                    tr("Le compteur FPS nécessite les instruments.", "The FPS counter needs the flight HUD.");
            else if (m.s.engine && !m.s.dynamicWorld())
                info = tr("Éco réduit les animations et coupe le MSAA.",
                          "Eco reduces animations and disables MSAA.");
            else if (m.s.engine)
                info = tr("Moyen et Standard animent la scène. Moyen vise 60 FPS.",
                          "Medium and Standard animate the scene. Medium targets 60 FPS.");
            else if (m.s.map == 2)
                info = tr("Le TAA sous OpenGL est disponible à Paris et Perth.",
                          "OpenGL temporal AA is available in Paris and Perth.");
            else if (m.s.camera == 2 && m.s.activity != 3)
                info = tr("Le TAA sous OpenGL demande la vue FPV ou Poursuite.",
                          "OpenGL temporal AA requires FPV or Chase.");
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
            else
                info = tr("Ajuste les sticks et le profil Acro dans l’outil OpenGL.",
                          "Tune sticks and Acro rates with the OpenGL tool.");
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
        pair(launchKey(), launchLabel());
        pair(pad ? (sony ? "Triangle" : "Y") : "L", tr("Langue", "Language"));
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
        float width = cols * 322 + 46, height = lines * 47 + 110;
        float x = (c.w - width) / 2, y = (c.h - height) / 2;
        c.box({0, 0, c.w, c.h}, 0x030911, .76f);
        hits.clear();
        button({0, 0, c.w, c.h}, Outside);
        button({x, y, width, height}, Panel);
        c.box({x, y, width, height}, 0x132331, 1, 12);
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
