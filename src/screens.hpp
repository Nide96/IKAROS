#pragma once
#include "session.hpp"
#include "iena_guide.hpp"
#include "trial_guidance.hpp"
namespace ik {
// Radio::sticks reads physical key positions, independently of the UI language.
inline bool azertyKeys() {
    const auto forward = SDL_GetKeyFromScancode(SDL_SCANCODE_W, SDL_KMOD_NONE, false);
    return forward == SDLK_UNKNOWN ? !english : forward == SDLK_Z;
}

inline std::string glButtons(const Radio &radio, const char *prompt) {
    auto result = radio.labels(glText(prompt));
    if (english && radio.xbox) {
        // Radio::labels already converts Triangle and the numbered buttons.
        static constexpr std::pair<std::string_view, std::string_view> names[]{
            {"Square", "X"}, {"Cross", "A"}, {"Circle", "B"}};
        for (auto [symbol, key] : names)
            for (size_t pos = 0; (pos = result.find(symbol, pos)) != std::string::npos; pos += key.size())
                result.replace(pos, symbol.size(), key);
    }
    return result;
}

inline void Session::title() {
    auto &d = ui;
    float x = d.w * .074f, y = d.h * .5f;
    d.symbol(x + 21, 53, 45, white);
    d.label("ASTRA   /   6.3", x + 62, 58, 14, white, 1, 1.8);
    d.box(x + 200, 44, 1, 17, fade(white, .38));
    d.label("CHALLENGE  04", x + 221, 57, 12, dim, 2, 1.2);
    d.label("IKAROS", x - 5, y - 141, 94, white, 1, 7.2);
    d.box(x + 1, y - 109, 41, 2, gold);
    d.label("THE FIRST FLIGHT", x + 58, y - 103, 17, white, 0, 5.9);
    const char *labels[] = {
        "Premier vol", "Vol libre", "Vol de démonstration",       "Manette et réglages", "École de pilotage",
        "Blackbox",    "Quitter",   "Perth   /   Elizabeth Quay", "Paris   /   La Seine"};
    for (int i = 0; i < int(titleOrder.size()); i++) {
        float a = y - 33 + 34 * i;
        bool sel = titleOrder[i] == chosen;
        if (sel) {
            d.box(x, a - 20, 333, 32, white);
            d.box(x, a - 20, 5, 32, gold);
            d.tri({x + 301, a - 9}, {x + 301, a + 5}, {x + 312, a - 2}, dark);
        } else
            d.box(x, a + 13, 333, 1, fade(white, .13));
        d.label(fmt("%02d", i + 1), x + 18, a + 2, 12, sel ? dark : gold, 2, .4);
        d.label(labels[titleOrder[i]], x + 58, a + 4, 17.4, sel ? dark : white, sel ? 1 : 0, .35);
    }
    d.circle({x + 5, d.h - 44}, 4.2, radio.active() ? aqua : gold);
    d.label(radio.deckPad    ? "Steam Deck"
            : radio.xbox     ? std::string("Xbox  /  ") + glText(radio.link.c_str())
            : radio.sony     ? std::string("DualSense  /  ") + glText(radio.link.c_str())
            : radio.dev      ? "Manette  /  SDL3"
            : radio.mapped() ? fmt("Radio  /  Mode %d", radio.layout())
            : azertyKeys()   ? "Clavier  /  AZERTY"
                             : "Clavier  /  QWERTY",
            x + 21, d.h - 39, 14, white, 0, .4);
    d.key(radio.xbox ? "Affichage" : "F1", "Guide de pilotage", x + 215, d.h - 39);
    d.key(radio.dev ? glButtons(radio, "R3") : "F9 / I", "FPS", x + 422, d.h - 39);
    d.key(radio.dev ? glButtons(radio, "L1") : "TAB", "Atelier", x + 553, d.h - 39);
    d.box(d.w - x - 206, 34, 217, 33, fade(dark, .58));
    d.label(radio.deckHost ? "DECK  /  0.73.0" : "LINUX  /  0.73.0", d.w - x, 56, 12, white, 2, 1.3,
            1);
    if (chosen == 8) {
        // Keep the longer Paris credits above the keyboard/controller strip at 16:10.
        d.box(d.w - x - 316, d.h - 182, 316, 40, glass);
        d.label(radio.dev ? glButtons(radio, "Carré   /   DÉFI DES ARCADES") : "F4   /   DÉFI DES ARCADES",
                d.w - x - 158, d.h - 157, 15, aqua, 1, 1.2, .5);
        d.label("PARIS   /   FRANCE", d.w - x, d.h - 114, 15, white, 1, 2.4, 1);
        d.label(fmt("D’IÉNA À NATION  /  %u DÉPARTS", unsigned(parisSites.size())), d.w - x,
                d.h - 90, 13, gold, 2, 1.3, 1);
        d.label("© IGN · Immergis / Ville de Paris · Codriver · © OpenStreetMap contributors", d.w - x,
                d.h - 64, 11, white, 2, .2, 1);
        return;
    }
    if (chosen == 7) {
        d.label("PERTH   /   AUSTRALIE", d.w - x, d.h - 88, 15, white, 1, 2.4, 1);
        d.label("VOL LIBRE   /   RAYON 6 KM", d.w - x, d.h - 64, 13, gold, 2, 1.3, 1);
        d.label("© OpenStreetMap contributors   •   ODbL 1.0", d.w - x, d.h - 38, 11, white, 2, .2, 1);
        return;
    }
    d.label("MASSIF DES ÉCRINS", d.w - x, d.h - 62, 13, white, 1, 2.4, 1);
    d.label(
        fmt("VAL D’OR   /   %02d:%02d", (347 + int(solarTime / 60)) / 60, (347 + int(solarTime / 60)) % 60),
        d.w - x, d.h - 38, 13, gold, 2, 1.6, 1);
}
inline void Session::acroConfig() {
    auto &d = ui;
    const auto &c = acroEditorParams();
    const auto p = c.controls(radio.acro());
    const bool raw = p.raw(c.raw);
    const float x = d.w / 2 - 480, y = d.h / 2, right = x + 546;
    d.label("RÉGLAGES    /    ACRO", x, y - 272, 13, gold, 2, 2);
    d.label("Pilotage Acro", x - 2, y - 222, 37, white, 1);
    d.key(radio.dev ? (radio.xbox ? "RB" : "R1") : "TAB", "Commandes et image", x + 757, y - 232);
    d.box(x, y - 204, 960, 1, fade(white, .3));
    const char *names[] = {"Roulis", "Tangage", "Lacet"};
    auto curve = [&](int i) {
        return p.expo[i] >= 0 ? p.expo[i] * .01 : radio.active() ? radio.cal.expo : 0.;
    };
    for (int row = 0; row < 9; ++row) {
        std::string label, value;
        if (row == 0) {
            label = "Inclinaison de la caméra";
            value = p.tilt < 0 ? "6,5°   d’origine" : fmt("%d°", p.tilt);
        } else if (row == 1) {
            label = "Champ vertical";
            value = fmt("%d°", p.fov);
        } else if (row == 8) {
            label = "Gaz en Acro";
            value =
                std::string(glText(raw ? "Bruts" : "Centrés")) + (p.throttle < 0 ? glText("   fichier") : "");
        } else {
            int i = (row - 2) / 2;
            label = glText(names[i]);
            if (row % 2) {
                label += "   /   Expo";
                value = fmt("%.0f %%", curve(i) * 100);
            } else {
                if (p.inverted[i])
                    label += glText("   /   Inversé");
                value = fmt("%.0f°/s", p.limit(i, c.rates));
                if (!p.rate[i])
                    value += glText("   châssis");
                else if (!radio.acro().rate[i])
                    value += c.acroTii == 1 ? "   TII 1" : "   TII 2";
            }
        }
        bool pick = row == acroRow;
        float ty = y - 153 + 46 * row;
        if (pick) {
            d.box(x - 10, ty - 28, 505, 42, white);
            d.box(x - 10, ty - 28, 4, 42, aqua);
        }
        d.label(label, x + 5, ty, 16, pick ? dark : white);
        d.label(value, x + 471, ty, 15, pick ? dark : dim, 1, 0, 1);
    }
    d.label(radio.deckPad    ? "STEAM DECK"
            : radio.xbox     ? "XBOX"
            : radio.sony     ? "DUALSENSE"
            : radio.dev      ? "MANETTE SDL3"
            : radio.mapped() ? "RADIO SDL3"
                             : "CLAVIER",
            right, y - 161, 13, gold, 2, 2);
    d.label(acroStatus.empty() ? "Profil local" : acroStatus, x + 960, y - 161, 12, aqua, 0, 0, 1);
    const bool cameraView = acroRow < 2, gas = acroRow == 8;
    int axis = std::clamp((acroRow - 2) / 2, 0, 2);
    d.label(cameraView ? "Vue embarquée"
            : gas      ? "Poussée à 22,2 V"
                       : names[axis],
            right, y - 115, 24, white, 1);
    d.box(right, y - 90, 414, 205, fade(dark, .68f));
    if (cameraView) {
        F2 origin(right + 84, y + 19);
        float angle = p.angle(), half = glm::radians(p.fov * .5f);
        auto ray = [&](float a, float length) { return origin + length * F2(cosf(a), -sinf(a)); };
        d.line({right + 20, origin.y}, {right + 394, origin.y}, 1, fade(dim, .5));
        for (int j = 0; j < 40; ++j) {
            F2 a = ray(angle - half + half * j / 20, 98);
            F2 b = ray(angle - half + half * (j + 1) / 20, 98);
            d.tri(origin, a, b, fade(aqua, .15));
            d.line(a, b, 1.8, aqua);
        }
        d.line(origin, ray(angle, 112), 2.5, gold);
        d.circle(origin, 5, white);
        d.label(fmt("%.1f°", glm::degrees(angle)), right + 382, y - 33, 24, gold, 2, 0, 1);
        d.label(fmt("Champ %d°", p.fov), right + 382, y - 8, 15, dim, 0, 0, 1);
        d.label("Caméra fixe sur le châssis", right + 382, y + 76, 14, white, 0, 0, 1);
    } else {
        float start = right + 22, end = right + 392, middle = y + 12;
        for (int i = 0; i < 5; ++i) {
            float px = start + (end - start) * i / 4, py = middle - 79 + i * 39.5f;
            d.line({px, middle - 79}, {px, middle + 79}, 1, fade(dim, i == 2 ? .48 : .14));
            d.line({start, py}, {end, py}, 1, fade(dim, i == 2 ? .48 : .14));
        }
        auto point = [&](double u) {
            double v;
            if (gas) {
                double hover = c.totalMass() * gravity / (4 * c.maxN);
                v = raw     ? sq(.5 + .5 * u)
                    : u < 0 ? hover * sq(1 + u)
                            : hover + (1 - hover) * (.46 * u + .54 * sq(u));
                v = 2 * v - 1;
            } else {
                if (radio.active()) {
                    int slot = axis == 0 ? 2 : axis == 1 ? 3 : 0;
                    double zero = radio.cal.center[slot],
                           limit = u < 0 ? radio.cal.lo[slot] : radio.cal.hi[slot];
                    v = radio.cal.value(zero + abs(u) * (limit - zero), slot, p.expo[axis]);
                } else
                    v = u * (1. - curve(axis) * (1. - u * u));
                if (p.inverted[axis])
                    v = -v;
            }
            return F2(start + (end - start) * float((u + 1) * .5), middle - 79 * float(v));
        };
        for (int i = 0; i < 80; i++)
            d.line(point((i - 40) / 40.), point((i - 39) / 40.), 2.5, aqua);
        double input = gas         ? -radio.raw[1]
                       : axis == 0 ? radio.raw[2]
                       : axis == 1 ? -radio.raw[3]
                                   : radio.raw[0];
        d.circle(point(input), 5, gold);
    }
    const char *hint = cameraView ? "Plus d’angle pour lire la trajectoire en piqué."
                       : gas      ? (raw ? "Gaz bruts pour une radio sans rappel."
                                         : "Au centre, le drone à plat compense son poids.")
                                  : "Plus d’expo adoucit le centre du stick.";
    d.label(hint, right, y + 151, 15, white);
    d.label(
        cameraView ? "La caméra ne change pas la physique."
        : gas ? (raw ? "Le centre ne garantit plus le vol stationnaire."
                     : "Conseillé pour une manette à ressort.")
              : fmt("Pleine course   %.0f°/s     Expo   %.0f %%", p.limit(axis, c.rates), curve(axis) * 100),
        right, y + 182, 14, dim);
    d.label(school.id >= 0 && back == Page::Pause ? "L’exercice conserve ses réglages."
                                                  : "Val d’Or   /   Perth   /   Paris",
            right, y + 216, 13, gold, 2);
    d.box(x, y + 249, 960, 1, fade(white, .25));
    d.key(radio.dev ? (radio.xbox ? "B" : "Rond") : "ESC", "Retour", x, y + 289);
    d.key(radio.dev ? (radio.xbox ? "X" : "Carré") : "K", "Réinitialiser la ligne", x + 144, y + 289);
    if (!cameraView && !gas)
        d.key(radio.dev ? (radio.xbox ? "Y" : "Triangle") : "V", "Inverser l’axe", x + 381, y + 289);
    d.label(radio.dev ? "Croix directionnelle pour régler" : "Flèches pour régler", x + 960, y + 289, 14, dim,
            0, .3, 1);
}
inline void Session::config() {
    if (acroTab)
        return acroConfig();
    auto &d = ui;
    float x = d.w / 2 - 480, y = d.h / 2;
    d.label("RÉGLAGES    /    02", x, y - 272, 13, gold, 2, 2);
    d.label("Commandes et image", x - 2, y - 222, 37, white, 1);
    d.label((radio.dev ? glButtons(radio, "L1 + R3") : glText("Maj + M")) + glText("   Musique   /   ") +
                glText(musicLabel(sound.track.music)),
            x + 462, y - 242, 14, gold);
    d.label((radio.dev ? glButtons(radio, "L1 + L3") : glText("Maj + N")) + glText("   Piste suivante"),
            x + 462, y - 218, 14, white);
    if (!radio.stage)
        d.key(radio.dev ? (radio.xbox ? "RB" : "R1") : "TAB", "Pilotage Acro", x + 788, y - 232);
    d.box(x, y - 204, 960, 1, fade(white, .3));
    std::array<std::string, 9> labels = {
        "Qualité graphique",  "Résolution interne", "Vent et rafales", "Volume",
        "Zone morte",         "Exponentielle",      "Sensibilité",     "Gâchettes adaptatives",
        "Calibrer les sticks"};
    auto &c = radio.cal;
    std::array<std::string, 9> values = {r.quality == 0   ? "Éco"
                                         : r.quality == 1 ? "Équilibré"
                                                          : "Élevé",
                                         fmt("%.0f %%", r.scale * 100),
                                         windEnabled() ? "Activé" : "Calme",
                                         fmt("%.0f %%", volume * 100),
                                         fmt("%.1f %%", 100 * c.dead),
                                         fmt("%.0f %%", 100 * c.expo),
                                         fmt("%.0f %%", 100 * c.gain),
                                         radio.sony ? (radio.adaptive ? "Essai actif" : "Désactivées")
                                                    : "Indisponibles",
                                         radio.mapped() ? tr("Dans le lanceur", "In launcher")
                                         : radio.dev    ? (radio.stage ? "Valider" : "Démarrer")
                                                        : "Hors ligne"};
    for (int i = 0; i < 9; i++) {
        float ty = y - 153 + 46 * i;
        bool pick = setting == i;
        if (pick)
            d.box(x - 10, ty - 28, 505, 42, fade(white, .95));
        d.label(labels[i], x + 5, ty, 16, pick ? dark : white, 0, .25);
        d.label(values[i], x + 468, ty, 15, pick ? dark : dim, 1, 0, 1);
    }
    x += 544;
    d.label(radio.mapped() ? fmt("MODE %d", radio.layout())
            : radio.xbox   ? "MODE 2    /    EXPÉRIMENTAL"
                           : "MODE 2",
            x, y - 157, 13, gold, 2, 2);
    d.label(radio.deckPad    ? "Steam Deck"
            : radio.xbox     ? "Xbox"
            : radio.sony     ? "DualSense"
            : radio.dev      ? "Manette SDL3"
            : radio.mapped() ? "Radio SDL3"
                             : "Aucune manette",
            x, y - 115, 26, white, 1);
    d.label(radio.active() ? std::string(glText(radio.link.c_str())) +
                                 (radio.power >= 0 ? fmt("   /   Batterie %d %%", radio.power) : "")
                           : "Branche la manette ou active le Bluetooth.",
            x, y - 85, 15, dim);
    const auto sticks = radio.physical(radio.raw);
    for (int j = 0; j < 2; j++) {
        F2 p(x + 85 + 208 * j, y + 18);
        d.circle(p, 66, fade(white, .065));
        d.circle(p, 66, dim, 1.3);
        d.circle(p, 66 * c.dead, fade(gold, .6), 1);
        d.line(p - F2(65, 0), p + F2(65, 0), .8, fade(dim, .55));
        d.line(p - F2(0, 65), p + F2(0, 65), .8, fade(dim, .55));
        d.circle(p + F2(sticks[2 * j], sticks[2 * j + 1]) * 62.f, 7, gold);
        const char *names[] = {tr("LACET", "YAW"), tr("GAZ", "THROTTLE"), tr("ROULIS", "ROLL"),
                               tr("TANGAGE", "PITCH")};
        d.label(fmt("%s  /  %s", names[rc::slot(radio.layout(), 2 * j)],
                    names[rc::slot(radio.layout(), 2 * j + 1)]),
                p.x, p.y + 95, 12, dim, 2, .2, .5);
    }
    if (radio.mapped()) {
        d.label(tr("Profil du lanceur", "Launcher profile"), x, y + 158, 14, gold, 1);
        d.label(radio.feedback.empty() ? tr("Calibrage et zone morte dans le lanceur",
                                            "Calibration and dead zone in the launcher")
                                       : radio.feedback,
                x, y + 185, 14, white);
    } else if (radio.dev) {
        d.label(radio.stage == 1   ? fmt("Neutre  %d / 24", min(24, radio.samples))
                : radio.stage == 2 ? "Butées des sticks"
                                   : "Informations SDL",
                x, y + 158, 14, gold, 1);
        const char *test = radio.xbox
                               ? (radio.rumble ? "Y pour tester les vibrations" : "Vibrations indisponibles")
                               : "V pour tester les vibrations";
        d.label(radio.feedback.empty() ? test : radio.feedback, x, y + 185, 14, white);
        if (radio.xbox)
            d.label(fmt("LT   %3.0f %%   Descente      RT   %3.0f %%   Frein",
                        radio.trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) * 100,
                        radio.trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) * 100),
                    x, y + 216, 12, dim, 2);
        else
            d.label(fmt("Gyro %+.2f  %+.2f    Pavé %s", radio.gx, radio.gy,
                        glText(radio.activeTouch ? "actif" : radio.touch ? "détecté" : "absent")),
                    x, y + 216, 12, dim, 2);
    }
    x -= 544;
    d.box(x, y + 249, 960, 1, fade(white, .25));
    d.key(radio.xbox ? "B" : "ESC", "Retour", x, y + 289);
    if (!radio.mapped())
        d.key(radio.xbox ? "X" : "K", "Calibrer", x + 140, y + 289);
    d.label(radio.xbox ? "Croix directionnelle pour régler   /   A pour valider"
                       : "Flèches pour régler   /   Entrée pour valider",
            x + 960, y + 289, 14, dim, 0, .3, 1);
}
inline void Session::help() {
    auto &d = ui;
    float x = d.w / 2 - 477, y = d.h / 2;
    if (f.perth) {
        d.label(f.paris ? "PARIS    /    IÉNA À NATION    /    PLAFOND 1 500 M"
                        : "PERTH    /    6 KM DE RAYON    /    PLAFOND 1 500 M",
                x, y - 290, 13, gold, 2, 2);
        d.label(f.rush.active ? f.rush.route().name()
                : f.paris     ? "Le contre-la-montre d’Iéna"
                              : "Le huit sous le pont",
                x - 2, y - 241, 39, white, 1);
        d.label(f.rush.active
                    ? f.rush.route().hint(f.rush.cleared())
                : f.paris
                    ? "Vise les 37 balises à 2 m sur la Seine et pose-toi sur le H pour arrêter le chrono."
                    : "Vise les 37 balises à 2 m au-dessus de la Swan, puis reviens te poser sur le H.",
                x, y - 199, 18, white);
        d.label(
            glButtons(
                radio,
                f.rush.active
                    ? "R ou Carré   Rejouer le secteur      F4 ou L1 + Carré   Revenir au vol libre"
                    : "Sur un toit ou un sol dégagé, ralentis puis descends avec Maj + Ctrl ou L2. Redécolle "
                      "sur "
                      "place."),
            x, y - 167, 16, dim);
    } else {
        d.label("ÉCOLE DE VOL    /    01", x, y - 290, 13, gold, 2, 2);
        d.label("Traverser le lac", x - 2, y - 241, 39, white, 1);
        d.label("Monte à 7 m, vise le centre des trois anneaux dans l’ordre et pose-toi sur le H du ponton "
                "turquoise.",
                x, y - 199, 18, white);
        d.label("En GPS, relâche les sticks pour freiner. Pour te poser, descends à moins de 1,65 m/s.", x,
                y - 167, 16, dim);
    }
    const bool azerty = azertyKeys();
    const char *table[][3] = {{"Monter / descendre", "Espace / Ctrl",
                               radio.throttleLeft() ? "Stick gauche vertical" : "Stick droit vertical"},
                              {"Tourner sur place", azerty ? "A / E" : "Q / E",
                               radio.yawLeft() ? "Stick gauche horizontal" : "Stick droit horizontal"},
                              {"Avancer / reculer", azerty ? "Z / S" : "W / S",
                               radio.throttleLeft() ? "Stick droit vertical" : "Stick gauche vertical"},
                              {"Glisser à gauche / droite", azerty ? "Q / D" : "A / D",
                               radio.yawLeft() ? "Stick droit horizontal" : "Stick gauche horizontal"},
                              {"Précision à l’approche", "Maj gauche", "L1"},
                              {"Poursuite / FPV / cinéma", "C", "Triangle"},
                              {f.rush.active ? "Revenir au vol libre" : "Sport / Retour GPS",
                               f.rush.active ? "F4" : "B", f.rush.active ? "L1 + Carré" : "L1 + flèche haut"},
                              {f.rush.active ? "Changer la lumière" : "GPS / Altitude / Angle / Acro / Sport",
                               f.rush.active ? "L" : "F",
                               f.rush.active ? "L1 + flèche gauche" : "Flèche droite"},
                              {f.rush.active ? "Rejouer le secteur" : "Repartir du ponton", "R", "Carré"},
                              {"Terminer un vol libre", "X", "L3"},
                              {"Musique / Piste suivante", "Maj + M / Maj + N", "L1 + R3 / L1 + L3"},
                              {"Pause / reprise", "Échap", "Options"}};
    d.label("ACTION", x, y - 109, 13, gold, 2, 1.5);
    d.label(azerty ? "AZERTY" : "QWERTY", x + 399, y - 109, 13, gold, 2, 1.5);
    d.label(radio.mapped()  ? fmt("RADIO    /    MODE %d", radio.layout())
            : radio.deckPad ? "STEAM DECK"
            : radio.xbox    ? "XBOX"
                            : "DUALSENSE",
            x + 663, y - 109, 13, gold, 2, 1.5);
    for (size_t i = 0; i < std::size(table); i++) {
        float yy = y - 72 + i * 29;
        d.box(x, yy - 23, 954, .75, fade(white, .16));
        for (int j = 0; j < 3; j++)
            d.label(j == 2 && i >= 4 && radio.mapped() && !radio.dev ? "-"
                    : j == 2                                         ? glButtons(radio, table[i][j])
                                                                     : table[i][j],
                    x + (j == 0   ? 0
                         : j == 1 ? 399
                                  : 663),
                    yy, 15, j == 0 ? white : dim, j == 0 ? 1 : 0);
    }
    d.key(radio.xbox ? "B" : "ESC", "Retour", x, y + 289);
    if (radio.xbox)
        d.label(f.paris
                    ? "LB + Bas  Météo    LB + Gauche  Lumière    LB + Droite  Site    RB  Photo    RS  FPS"
                : f.perth
                    ? "LB + Droite  Site    LB + Y  Verticale    LB + Gauche  Lumière    RB  Photo    RS  FPS"
                    : "RT  Frein    LT  Descente    RB  Photo    LB + Gauche  Lumière    RS  FPS",
                x + 954, y + 289, 14, dim, 0, 0, 1);
    else
        d.label(f.paris ? "N  Site    L  Lumière    F5 / L1 + Bas  Météo    V  Verticale    Y  Textures    "
                          "F6  Cible    F7  Auto"
                : f.perth
                    ? "N  Site    V  Verticale    G  Guidage    Y  Textures    L / L1 + Gauche  Lumière    U "
                      " 125 %    F6  Cible    F7  Auto"
                    : "O  Photo    L / L1 + Gauche  Lumière    Tab  Atelier    J  Blackbox    F9  FPS    Maj "
                      "+ F9  Graphe    F10  Test",
                x + 954, y + 289, 14, dim, 0, 0, 1);
}
inline void Session::photoPanel() {
    auto &d = ui;
    auto &p = r.cam.photo;
    float x = d.w * .5f, h = d.h;
    if (p.guide) {
        const char *scene[]{"Parcours", "Drone", "Paysage"};
        int time = 347 + int(round(73 * r.dawn));
        d.box(x - 331, 31, 662, 44, glass);
        d.symbol(x - 302, 53, 35, white);
        d.label("PHOTO", x - 269, 58, 14, white, 1, 1.8);
        d.label(viewingPerth() ? lightName(true)
                               : fmt("%02d:%02d%s", time / 60, time % 60, p.light == 0 ? glText("  VOL") : ""),
                x - 162, 58, 14, gold, 2, .6);
        d.label(scene[p.composition], x - 24, 58, 15, white, 1);
        d.label(fmt("%.2f m", p.distance), x + 120, 58, 14, dim, 2);
        d.label((p.shallow && p.composition != 2) ? "Portrait" : "Net", x + 306, 58, 14, aqua, 1, 0, 1);
        for (float t : {1.f / 3, 2.f / 3}) {
            d.box(0, t * h, d.w, 1, fade(white, .16));
            d.box(d.w * t, 0, 1, h, fade(white, .16));
        }
        d.box(x - 422, h - 97, 844, 69, glass);
        d.box(x - 422, h - 97, 3, 69, gold);
        d.label(
            radio.mapped()
                ? (radio.lowThrottle()
                       ? tr("Roulis et tangage   Orbite     Lacet   Zoom     Entrée   Enregistrer     O   "
                            "Retour",
                            "Roll and pitch   Orbit     Yaw   Zoom     Enter   Save     O   Back")
                       : tr("Roulis et tangage   Orbite     Gaz   Zoom     Entrée   Enregistrer     O   "
                            "Retour",
                            "Roll and pitch   Orbit     Throttle   Zoom     Enter   Save     O   Back"))
            : radio.dev
                ? glButtons(radio,
                            "Stick droit   Orbite       Stick gauche   Zoom       Croix   Enregistrer       "
                            "Rond   Retour")
                : "Glisser ou flèches   Orbite       Molette   Zoom       Entrée   Enregistrer     "
                  "  O   Retour",
            x, h - 70, 15, white, 1, .1, .5);
        std::string tips =
            radio.dev ? glButtons(radio, "Triangle   Lumière       Carré   Scène       Gauche   Grille")
                      : glText("T   Lumière       V   Scène       H   Grille");
        if (r.quality && p.composition != 2)
            tips +=
                glText(radio.dev ? "       Droite   Profondeur de champ" : "       C   Profondeur de champ");
        d.label(tips, x, h - 44, 14, dim, 0, .3, .5);
    }
    if (timer < noteUntil) {
        d.box(x - 156, h - 149, 312, 35, glass);
        d.label(note, x, h - 126, 15, aqua, 1, .1, .5);
    }
}
inline void Session::trialHud(const Flight &a) {
    auto &d = ui;
    const auto &race = a.rush;
    if (race.complete())
        return;
    float x = d.w / 2, y = d.h / 2;
    const auto &track = race.route();
    const int mark = race.nextMark();
    const V target = track.mark(mark), axis = track.markNormal(mark), side = glm::cross(axis, up);
    const auto cue = trial::CircuitCue(race, a.a.p, Flight::flatForward(a.a.q), horiz(a.a.v));
    const bool fpv = r.cam.fpv && a.mode == SPORT && race.start >= 0.;
    const trial::Sight sight(r.cam.vp, cue.target);
    if (fpv && cue.waypoint && abs(cue.turn) <= 125.)
        sight.waypoint(d, {d.w, d.h}, aqua, glass);
    double gap = glm::dot(target - a.a.p, axis);
    double height = cue.height;
    // Project the same plane and radius used by the physics thread.
    // Draw only the next gate, fading just before the lens reaches it.
    auto project = [&](V p, F2 &screen) {
        glm::vec4 q = r.cam.vp * glm::vec4(F(p), 1.f);
        if (q.w < .18f)
            return false;
        screen = F2(x, y) + F2(x * q.x, -y * q.y) / q.w;
        return true;
    };
    C tone = race.start < 0 ? aqua : track.timedGate(mark) < 0 ? C(.24f, .74f, 1.f, 1.f) : gold;
    F2 mid;
    if (!cue.waypoint && gap > .35 && project(target, mid)) {
        float alpha = float(sat((gap - .35) / .95));
        F2 prev;
        bool last = false;
        for (int j = 0; j <= 64; ++j) {
            double angle = 2. * pi * j / 64.;
            F2 p;
            bool visible = project(target + (cos(angle) * side + sin(angle) * up) * track.markRadius(mark), p);
            if (visible && last && j % 16 != 0) {
                d.line(prev, p, 4.7f, fade(dark, .57f * alpha));
                d.line(prev, p, 2.6f, fade(tone, .96f * alpha));
            }
            if (visible)
                prev = p;
            last = visible;
        }
        d.circle(mid, 2.5, fade(tone, alpha));
    }
    d.box(x - 177, 30, 354, 60, glass);
    d.label(race.start < 0 ? ((race.first || log.assisted) ? "REPRISE" : "DÉPART") : fmt("SECTEUR   %d / 3", race.next),
            x - 157, 53, 14, tone, 1, 1.);
    d.label(fmt("%.3f s", race.elapsed(a.flying)), x + 157, 54, 18, white, 2, 0, 1);
    d.label(fmt(cue.crossing() ? tr("Rue à %.1f m", "Street in %.1f m")
                : fpv && cue.waypoint ? tr("Repère à %.1f m", "Point in %.1f m")
                : cue.waypoint ? tr("Virage à %.1f m", "Turn in %.1f m") : tr("Porte à %.1f m", "Gate in %.1f m"),
                track.circuit() ? cue.gap : max(0., gap)), x - 157, 77, 13, white, 2);
    d.label(abs(height) < .24 ? "ALTITUDE OK"
                              : fmt(height > 0 ? "MONTE  %.1f m" : "DESCENDS  %.1f m", abs(height)),
            x + 157, 77, 13, abs(height) < .24 ? aqua : white, 2, 0, 1);
    for (int i = 0; i < 3; ++i) {
        bool done = race.split[i] > 0;
        d.box(x - 177 + i * 119, 89, 116, 3, done ? aqua : i == race.cleared() ? gold : fade(dim, .6));
    }
    const double lateral = glm::dot(target - a.a.p, side);
    if (track.circuit()) {
        d.box(x - 177, 99, 354, 28, glass);
        d.label(fmt("%d/%d  %s", mark + 1, track.markCount(), cue.name), x - 166, 118, 12, tone, 2);
        const C text = fpv ? fade(cue.bend ? gold : white, sight.opacity(cue)) : white;
        d.label(fpv ? sight.label(cue) : cue.steering(), x + 166, 118, 12, text, 2, 0, 1);
    } else if (fpv && !race.inGallery()) {
        const float alpha = sight.opacity(cue);
        d.box(x - 75, 99, 150, 26, fade(glass, glass.a * alpha));
        d.label(sight.label(cue), x, 117, 13, fade(tone, alpha), 2, 0, .5);
    } else if (!race.inGallery() && abs(lateral) > .5 * track.radius) {
        const bool right = lateral > 0.;
        const float tag = x + (right ? 114 : -114);
        d.box(tag - 63, 99, 126, 26, glass);
        d.label(fmt(right ? tr("DROITE %.1f m", "RIGHT %.1f m") : tr("GAUCHE %.1f m", "LEFT %.1f m"),
                    abs(lateral)),
                tag, 117, 13, tone, 2, 0, .5);
    }
    if (!testing && !autoFly && !a.crashed && !a.drillMiss && !a.done && a.mode == SPORT) {
        if (const auto pace = trial::pace(race, a.a.p, a.flying, rival(), log.assisted)) {
            const C tint = pace->delta < 0. ? aqua : pace->delta > 0. ? gold : white;
            char value[64];
            pace->describe(value);
            d.box(d.w - 236, 83, 205, 47, glass);
            d.box(d.w - 34, 83, 3, 47, tint);
            d.label(pace->caption(trialGhost == trial::Imported), d.w - 47, 101, 12, dim, 2, 0, 1);
            d.label(value, d.w - 47, 121, 15, tint, 2, 0, 1);
        }
    }
    if (race.next >= 2 && a.flying - race.last < 1.25 && race.split[race.next - 2] > 0) {
        float y0 = track.circuit() || (fpv && !race.inGallery()) ? 132.f : 99.f;
        d.box(x - 50, y0, 100, 26, glass);
        d.label(fmt("S%d   %.3f s", race.next - 1, race.split[race.next - 2]), x, y0 + 18, 14, aqua, 2, 0, .5);
    }
}
inline void Session::display(const Flight &a) {
    auto &d = ui;
    float w = d.w, h = d.h, x = w / 2, y = h / 2;
    bool replaying = page == Page::Replay;
    d.box(31, 30, 238, 47, glass);
    d.symbol(59, 51, 32, white);
    d.label(replaying        ? "RELECTURE"
            : testing        ? "BENCHMARK"
            : autoFly        ? "DÉMONSTRATION"
            : manual         ? "PILOTAGE MANUEL"
            : school.id >= 0 ? fmt("EXERCICE  %02d", school.id + 1)
            : a.rush.active  ? a.rush.route().badge
            : a.paris        ? "PARIS   /   VOL"
            : a.perth        ? "PERTH   /   VOL"
            : a.freeFly      ? "VOL LIBRE"
                             : "PREMIER VOL",
            89, 50, 13, white, 1, 1.5);
    d.label(fmt("%s   /   %s", modes[a.mode],
                glText(camera == 4   ? "VERTICALE"
                       : camera == 1 ? "FPV"
                       : camera == 2 ? "CINÉ"
                                     : "POURSUITE")),
            89, 68, 11, a.mode == SPORT ? gold : aqua, 2, .5);
    d.box(w - 236, 30, 205, 47, glass);
    int elapsed = int(a.flying);
    if (elapsed >= 3600)
        d.label(fmt("%d:%02d:%02d", elapsed / 3600, elapsed / 60 % 60, elapsed % 60), w - 191, 59, 14, white,
                2, 0, .5);
    else
        d.label(fmt("%02d:%02d", elapsed / 60, elapsed % 60), w - 220, 60, 17, white, 2);
    d.box(w - 146, 40, 1, 27, fade(white, .25));
    if (a.unlimited) {
        if (replaying)
            d.label("VOL LIBRE", w - 88, 59, 13, aqua, 2, .5, .5);
        else {
            d.label("DISTANCE", w - 88, 48, 11, dim, 2, 1, .5);
            d.label(a.dist < 1000 ? fmt("%.0f m", a.dist) : fmt("%.2f km", a.dist / 1000.), w - 88, 67, 14,
                    aqua, 2, 0, .5);
        }
    } else {
        d.label(fmt("%.1f V", a.volts), w - 130, 50, 13, white, 2);
        d.label(fmt("%.0f %%", a.battery() * 100), w - 130, 67, 12, dim, 2);
        for (int i = 0; i < 5; i++)
            d.box(w - 78 + i * 6, 48, 4, 13, a.battery() > .2 * i ? (a.battery() < .2 ? warn : aqua) : dim);
    }
    if (instruments && !replaying) {
        float top = y - 118;
        d.box(31, top, 212, 237, glass);
        d.label("TÉLÉMÉTRIE", 47, top + 24, 12, gold, 2, 1.4);
        for (int i = 0; i < 4; i++) {
            const char *wheel[] = {"AV G", "AV D", "AR D", "AR G"};
            float b = top + 50 + 22 * i;
            d.label(wheel[i], 47, b, 12, dim, 2);
            d.box(91, b - 8, 72, 5, fade(white, .16));
            d.box(91, b - 8, 72 * sat(a.rpm[i] / a.c.maxRPM), 5, aqua);
            d.label(fmt("%.0f", a.rpm[i]), 226, b, 12, white, 2, 0, 1);
        }
        d.box(47, top + 129, 179, 1, fade(white, .21));
        d.label(a.unlimited ? fmt("V. max   %.1f km/h", a.maxSpeed * 3.6)
                            : fmt("%.1f A    %.0f mAh", a.amps, a.mah),
                47, top + 151, 13, white, 2);
        d.label(fmt("Vent     %.1f m/s", glm::length(a.wind)), 47, top + 174, 13, white, 2);
        d.label(fmt("Poussée  %.2f N", a.force), 47, top + 197, 13, white, 2);
        d.label(fmt("Inclinaison  %.0f°", glm::degrees(acos(clamp((a.a.q * up).y, -1., 1.)))), 47, top + 220,
                13, white, 2);
    }
    double remaining = a.edgeDistance(), headroom = a.ceiling() - a.a.p.y;
    bool boundary =
        !replaying && (a.unlimited || (a.perth && camera != 2)) && (remaining < 180 || headroom < 80);
    if (boundary) {
        d.box(x - 173, 30, 346, 47, glass);
        d.label(!a.unlimited                     ? "LIMITE DU SECTEUR"
                : headroom < min(80., remaining) ? "FREINAGE AUTO AU PLAFOND"
                                                 : "FREINAGE AUTO EN BORD DE CARTE",
                x, 50, 13, a.unlimited ? gold : warn, 1, 1.3, .5);
        d.label(fmt("Bord à %.0f m    /    %.0f m sous plafond", max(0., remaining), max(0., headroom)), x,
                68, 12, white, 2, .1, .5);
    }
    if (a.rush.active && !replaying)
        trialHud(a);
    const bool canChooseSite = (a.perth || (fromLauncher && a.unlimited)) && a.grounded && !a.started &&
                               !autoFly && !testing && !replaying;
    if (canChooseSite && !a.perth && !boundary && a.departure < alpineSites.size()) {
        d.box(x - 160, 30, 320, 47, glass);
        d.label(fmt("%02u   /   %s", a.departure + 1, siteText(alpineSites[a.departure].name)), x, 58, 14,
                aqua, 1, .95, .5);
    }
    const bool ienaFlight = a.paris && a.departure == 0 && !a.rush.active && !testing && !autoFly &&
                            !replaying && camera != 2 && camera != 4 && !boundary && !navigation.customHome;
    const auto ienaNotice = ienaFlight ? radio.notice() : nullptr;
    const auto firstArch = ienaFlight && guide && !radio.armLocked() && !ienaNotice
                               ? iena::cue(a, bool(radio.dev), radio.xbox, radio.mapped(), azertyKeys(),
                                           radio.armRequired() ? iena::RadioTakeoff::Armed
                                                               : iena::RadioTakeoff::Ready)
                               : iena::Cue{};
    if (a.perth && !a.rush.active && !replaying && camera != 2) {
        V goal = a.port();
        bool choosing = canChooseSite;
        // Never direct the pilot back to a missed lap beacon while the
        // first-flight card invites them through either of the two arches.
        const bool through = firstArch.step == iena::Step::Approach || firstArch.step == iena::Step::Clear;
        // A pilot already following the beacon lap through the left arch
        // keeps the nearby gate and the dotted path to the next four.
        const bool onLap = a.beacon > 0 && a.beacon < Flight::totalBeacons &&
                           (firstArch.step == iena::Step::Invite ||
                            (through && glm::dot(firstArch.target - ienaPier, acrossIena) < 0.)) &&
                           glm::distance(a.waypoint(a.beacon), a.a.p) < 10.;
        const bool arch = through && !onLap;
        const bool route = (!firstArch || onLap) && !choosing && guide && !boundary &&
                           a.beacon < Flight::totalBeacons && horiz(a.a.p - (a.paris ? ienaPier : quay)) < 84;
        if (arch)
            goal = firstArch.target;
        else if (route)
            goal = a.waypoint(a.beacon);
        V offset = goal - a.a.p;
        if (!boundary && (!firstArch || choosing || route)) {
            d.box(x - 173, 30, 346, 47, glass);
            d.label(choosing ? fmt("%02u   /   %s", a.departure + 1, siteText(a.sites()[a.departure].name))
                    : route  ? fmt(a.paris ? "IÉNA   /   %02d   ·   %02d" : "HUIT   /   %02d   ·   %02d",
                                   a.beacon, Flight::totalBeacons)
                    : a.beacon == Flight::totalBeacons ? (a.paris ? "RETOUR AU H" : "HUIT RÉUSSI")
                                                       : (a.paris ? "PARIS   /   SEINE" : "ELIZABETH QUAY"),
                    x, 50, 13, gold, 1, 1.3, .5);
            std::string info =
                choosing ? fmt("%.2f km du pont    /    Alt. %.0f m",
                               horiz(a.a.p - (a.paris ? ienaPier : quay)) / 1000., a.a.p.y)
                : route && a.paris
                    ? fmt("Chrono  %.2f s    /    Balise à %.1f m", a.flying, glm::length(offset))
                : route   ? fmt("Balise à %.1f m    /    Altitude cible  2 m", glm::length(offset))
                : a.paris ? fmt("Ponton à %.0f m    /    %.2f s", horiz(offset), a.flying)
                          : fmt("Ponton à %.0f m    /    Rayon 6 km", horiz(offset));
            d.label(info, x, 68, 12, white, 2, .1, .5);
        }
        if (arch || route || (!firstArch && !choosing && guide) || boundary) {
            auto project = [&](V target) {
                glm::vec4 q = r.cam.vp * glm::vec4(F(target), 1.f);
                return F2(q.x * x, -q.y * y) / max(abs(q.w), .01f);
            };
            F2 mid(x, y);
            if (route)
                for (int j = min(a.beacon + 4, Flight::totalBeacons - 1); j > a.beacon; --j) {
                    V v = a.waypoint(j);
                    F2 q = project(v);
                    if (glm::dot(F(v) - r.cam.eye, r.cam.dir) > .5f && abs(q.x) < x - 42 &&
                        abs(q.y) < y - 128)
                        d.circle(mid + q, 4.f, fade(aqua, .93f - .13f * (j - a.beacon)));
                }
            F2 q = project(goal);
            bool behind = glm::dot(F(goal) - r.cam.eye, r.cam.dir) <= .1f;
            if (behind || abs(q.x) > x - 66 || abs(q.y) > y - 150) {
                if (glm::length(q) < .1f)
                    q = F2(1, 0);
                if (behind)
                    q = F2(q.x >= 0 ? 1 : -1, 0);
                F2 v = glm::normalize(q), side(-v.y, v.x);
                F2 pos = mid + v / max(abs(v.x) / (x - 64), abs(v.y) / (y - 155));
                d.circle(pos, 15, glass);
                d.tri(pos + v * 9.f, pos - v * 5.f + side * 6.f, pos - v * 5.f - side * 6.f, gold);
            } else if (glm::length(offset) > 2.) {
                d.circle(mid + q, 13, fade(dark, .73), 4);
                d.circle(mid + q, 13, (route || arch) ? gold : aqua, 2);
                if (!route && !arch)
                    d.label("H", x + q.x, y + q.y + 5, 13, white, 1, 0, .5);
            }
        }
        Surface s;
        if (!testing && !autoFly && a.started && !a.grounded)
            s = a.groundBelow(camera == 4 ? 40. : 8.);
        bool showApproach = s && (camera == 4 || a.a.v.y < -.10 || (horiz(a.a.v) < 3. && a.a.v.y < .35));
        auto state = showApproach ? a.approach(s) : Approach::Edge;
        if (camera == 4 && !a.grounded && !autoFly) {
            // The ring is projected onto the actual surface. Its apparent radius
            // increases as the skids approach. Screen-up always follows the nose.
            C tone = !s ? dim : state == Approach::Ready ? aqua : warn;
            float distance = s ? max(.2f, r.cam.eye.y - float(s.point.y)) : 42.f;
            // Keep the reticle clear of the rotor discs even at high altitude.
            float radius = y * clamp(.39f / (distance * tanf(glm::radians(r.cam.fov) * .5f)), .19f, .4f);
            F2 origin(x, y);
            d.circle(origin, radius, fade(dark, .6f), 3.7, 64);
            d.circle(origin, radius, fade(tone, .92f), 1.6f, 64);
            for (F2 dir : {F2(1, 0), F2(-1, 0), F2(0, -1), F2(0, 1)})
                d.line(origin + dir * (radius - 4.f), origin + dir * (radius + 6.f), 2.f, tone);
            d.tri({x, y - radius - 16}, {x - 5, y - radius - 8}, {x + 5, y - radius - 8}, gold);
        }
        if (a.grounded && a.started && !autoFly) {
            d.box(x - 234, h - 104, 468, 40, glass);
            d.box(x - 234, h - 104, 3, 40, aqua);
            d.label(fmt("%s   /   POSÉ   %.2f m/s", siteText(siteName(a.resting)), a.landing), x - 218,
                    h - 79, 13, aqua, 2);
            d.label(radio.armLocked() ? tr("Réarme le drone", "Rearm drone")
                    : radio.mapped()  ? tr("Gaz   Redécoller", "Throttle   Take off again")
                    : radio.dev       ? "Stick gauche   Redécoller"
                                      : "Espace   Redécoller",
                    x + 216, h - 79, 14, white, 1, 0, 1);
        } else if (ienaNotice) {
            d.box(x - 222, h - 104, 444, 37, glass);
            d.label(ienaNotice, x, h - 80, 14, gold, 1, 0, .5);
        } else if (showApproach && !firstArch) {
            const char *status = s.kind == Site::Obstacle      ? "OBSTACLE"
                                 : s.kind == Site::Pool        ? "EAU"
                                 : state == Approach::Ready    ? "APPUI STABLE"
                                 : state == Approach::Speed    ? "RALENTIS"
                                 : state == Approach::Attitude ? "STABILISE"
                                 : state == Approach::Slope    ? "PENTE FORTE"
                                                               : "APPUI INSUFFISANT";
            C color = state == Approach::Ready ? aqua : warn;
            double height = max(0., (s.gap(a.a.p) + lowerPoint(glm::conjugate(s.tilt()) * a.a.q, a.c.arm).y) /
                                        s.normal.y);
            d.box(x - 219, h - 102, 438, 37, glass);
            d.box(x - 219, h - 102, 3, 37, color);
            d.label(fmt("%s   /   %.2f m", s.kind == Site::Obstacle ? "DISTANCE" : siteText(siteName(s.kind)),
                        height),
                    x - 202, h - 79, 14, white, 2);
            d.label(status, x + 202, h - 79, 13, color, 1, .65, 1);
        } else if (firstArch) {
            iena::drawCard(d, firstArch, x, h);
        } else if (autoFly || a.grounded || (a.flying < 7 && !testing)) {
            d.box(x - 240, h - 98, 480, 30, glass);
            const char *help =
                autoFly ? (radio.dev ? "Croix   Prendre les commandes" : "Entrée   Prendre les commandes")
                : a.grounded && radio.armLocked() ? tr("Drone désarmé    /    Entrée   Démo du pont",
                                                       "Drone disarmed    /    Enter   Bridge demo")
                : a.grounded && !a.started && radio.mapped()
                    ? tr("Gaz   Décoller    /    Entrée   Démo du pont",
                         "Throttle   Take off    /    Enter   Bridge demo")
                : a.grounded && !a.started ? (radio.dev ? "Stick G   Décoller    /    Croix   Démo du pont"
                                                        : "Espace   Décoller    /    Entrée   Démo du pont")
                : radio.dev                ? "Triangle   Caméra     /     L3   Bilan de vol"
                                           : "G   Huit guidé ou vol libre     /     X   Bilan de vol";
            d.label(glButtons(radio, help), x, h - 78, 14, aqua, 1, .1, .5);
        }
    }
    if (!a.freeFly && !replaying) {
        V offset = a.target() - a.a.p;
        double dist = glm::length(offset);
        bool land = a.passed == 3;
        d.box(x - 160, 30, 320, 47, glass);
        d.label(land ? "ATTERRISSAGE" : fmt("ANNEAU   %02d / 03", a.passed + 1), x - 141, 58, 13, white, 1,
                .95);
        for (int i = 0; i < 3; i++) {
            d.circle({x + 5 + i * 19, 53}, 5,
                     i < a.passed    ? aqua
                     : i == a.passed ? gold
                                     : dim,
                     i < a.passed ? 0 : 1.55, 20);
        }
        d.label(fmt("%.0f m", dist), x + 141, 59, 15, white, 2, 0, 1);
        auto clip = r.cam.vp * glm::vec4(F(a.target()), 1);
        F2 proj = F2(clip) * F2(x, -y) / max(.01f, abs(clip.w));
        float mx = x - 108, my = y - 136;
        bool offscreen = clip.w < 0 || abs(proj.x) > mx || abs(proj.y) > my;
        if (land && horiz(offset) < 10. && !autoFly) {
            F2 origin(w - 116, y);
            V nose = Flight::flatForward(a.a.q);
            F2 at(origin + F2(glm::dot(glm::cross(nose, up), offset), -glm::dot(nose, offset)) * 6.05f);
            d.circle(origin, 82, glass, 0, 72);
            d.circle(at, pad * 6.05f, horiz(offset) < pad ? aqua : gold, 2.4, 48);
            d.label("H", at.x, at.y + 5, 16, horiz(offset) < pad ? aqua : gold, 1, 0, .5);
            d.tri(origin - F2(0, 8), origin + F2(-5, 6), origin + F2(5, 6), white);
            d.box(origin.x - 85, y + 89, 170, 24, glass);
            d.label(fmt("HAUTEUR   %.1f m", max(0., -offset.y)), origin.x, y + 106, 12, aqua, 2, 0, .5);
        } else if (offscreen) {
            if (glm::length(proj) < .01f)
                proj = F2(0, 1);
            F2 v = glm::normalize(proj), p = F2(x, y) + v / max(abs(v.x) / mx, abs(v.y) / my),
               perp(-v.y, v.x);
            d.circle(p, 19, glass);
            d.tri(p + v * 11.f, p - v * 6.f + perp * 7.f, p - v * 6.f - perp * 7.f, gold);
        } else if (dist > 1.3 && camera != 2) {
            F2 p = proj + F2(x, y);
            C c = land ? aqua : gold;
            for (int i = 0; i < 4; i++) {
                float ang = i * pi * .5;
                F2 v(cosf(ang), sinf(ang)), s(-v.y, v.x);
                d.line(p + v * 10.f, p + s * 10.f, 3.8, fade(dark, .6));
                d.line(p + v * 10.f, p + s * 10.f, 1.8, c);
            }
        }
        std::string tip;
        if (testing)
            tip = benchBlur ? "Clique dans la fenêtre pour reprendre le test"
                            : "Mesure automatique   /   Laisse le drone se poser";
        else if (autoFly)
            tip = radio.xbox  ? "A ou Entrée pour piloter"
                  : radio.dev ? "Bouton × du bas ou Entrée pour piloter"
                              : "Entrée ou clic ici pour piloter";
        else if (const char *notice = radio.notice())
            tip = notice;
        else if (radio.dev && radio.needCentre)
            tip = "Relâche les deux sticks pour les activer";
        else if (a.grounded && radio.armRequired())
            tip = tr("Drone armé   /   Monte les gaz", "Drone armed   /   Raise throttle");
        else if (a.grounded)
            tip = radio.mapped() ? tr("Monte les gaz pour décoller", "Raise throttle to take off")
                  : radio.dev    ? "Pousse le stick gauche pour décoller"
                                 : "Maintiens Espace pour décoller";
        else if (timer - lastGate < 1.6)
            tip = fmt("Anneau %d franchi", a.passed);
        else if (land && horiz(offset) < 5 && horiz(a.a.v) > 1.65)
            tip = radio.dev ? glButtons(radio, "Freine avec R2 avant de descendre")
                            : fmt("Relâche %s pour freiner avant de descendre", azertyKeys() ? "Z" : "W");
        else if (land && horiz(offset) < 3.7)
            tip = radio.dev ? glButtons(radio, "Maintiens L1 et baisse doucement les gaz")
                            : "Maintiens Maj + Ctrl pour te poser";
        else if (land)
            tip = fmt("Vise le H du ponton turquoise   /   %.1f m à parcourir", horiz(offset));
        else if (offset.z > 0)
            tip = "Anneau manqué. Recule et reprends l’approche.";
        else if (abs(offset.y) > .75)
            tip = fmt("%s de %.1f m", glText(offset.y > 0 ? "Monte" : "Descends"), abs(offset.y));
        else if (abs(offset.x) > 1.3)
            tip = fmt("Décale-toi de %.1f m à %s", abs(offset.x), glText(offset.x > 0 ? "droite" : "gauche"));
        else
            tip = !radio.throttleLeft()
                      ? tr("Pousse le stick gauche vers l’avant", "Push the left stick forward")
                  : radio.active() ? "Pousse le stick droit vers l’avant"
                                   : fmt("Avance avec %s ou la flèche du haut", azertyKeys() ? "Z" : "W");
        glTranslate(tip);
        float extent = clamp(4.3f * tip.size() + 24, 156.f, 310.f);
        d.box(x - extent, h - 105, 2 * extent, 36, glass);
        d.box(x - extent, h - 105, 3, 36, gold);
        d.label(tip, x, h - 81, 15.2, white, 1, 0, .5);
    }
    if (camera != 2 && camera != 4) {
        F2 mid(x, y);
        d.circle(mid, 2.5, white);
        for (float sign : {-1.f, 1.f}) {
            d.line(mid + F2(8 * sign, 0), mid + F2(24 * sign, 0), 3, fade(dark, .56));
            d.line(mid + F2(8 * sign, 0), mid + F2(24 * sign, 0), 1.3, white);
            d.line(mid + F2(24 * sign, 0), mid + F2(24 * sign, 6), 1.3, white);
        }
    }
    for (int j = 0; j < 2; j++) {
        float left = j ? w - 179 : 31;
        d.box(left, h - 121, 148, 90, glass);
        if (!j && a.mode == SPORT)
            d.box(left, h - 34, 148.f * float(sat(horiz(a.a.v) / a.sportSpeed())), 3, gold);
        d.label(j ? (a.paris   ? "ALT. SEINE"
                     : a.perth ? "ALT. SWAN"
                               : "ALT. LAC")
                  : "VITESSE",
                left + 15, h - 97, 11, dim, 2, 1);
        d.label(fmt("%.1f", j ? a.a.p.y : glm::length(a.a.v) * 3.6), left + 14, h - 65, 26, white, 1);
        d.label(j ? "m" : "km/h", left + 132, h - 65, 14, white, 2, 0, 1);
        d.label(j ? fmt("%+.1f m/s", a.a.v.y) : fmt("%05.0f tr/min", a.a.rpm), left + 15, h - 43, 12,
                j && a.a.v.y < -1.65 ? warn : aqua, 2);
    }
    if (replaying && reviewingIncident) {
        const auto progress = sat((log.play - reviewStart) / max(.001, log.duration() - reviewStart));
        double metres = 0.;
        V previous = a.a.p;
        for (size_t i = log.cursor(log.play) + 1; i < log.frames.size(); ++i) {
            const auto &pos = log.frames[i].a.p;
            metres += glm::distance(previous, pos);
            previous = pos;
        }
        d.box(x - 300, h - 187, 600, 161, glass);
        const auto jump = log.duration() - reviewStart > 1.
                              ? tr("Haut   Revoir à -1 s", "Up   Jump to -1 s")
                              : tr("Haut   Début de l’extrait", "Up   Start of clip");
        d.label(jump, x - 280, h - 165, 14, gold, 1);
        d.label(fmt(tr("Trajet restant   %.1f m", "Path remaining   %.1f m"), metres),
                x + 280, h - 165, 14, white, 1, 0, 1);
        d.box(x - 300, h - 154, float(600 * progress), 4, gold);
        d.label(review_controls::hint(rate == 0.), x, h - 127, 14, white, 0, 0, .5);
        auto heading = incident.reason + fmt("   /   %.0f km/h", incident.speed);
        if (incident.gate)
            heading += fmt(tr("   /   Porte %d", "   /   Gate %d"), incident.gate);
        if (incident.offset > 0.)
            heading += fmt("   +%.2f m", incident.offset);
        d.label(heading, x, h - 99, 17, gold, 1, 0, .5);
        d.label(incident.advice, x, h - 71, 16, white, 0, 0, .5);
        d.label(radio.xbox ? tr("Y   Passer     A   Repartir", "Y   Skip     A   Restart")
                : radio.dev ? tr("Triangle   Passer     ×   Repartir", "Triangle   Skip     ×   Restart")
                            : tr("Espace   Passer     Entrée   Repartir", "Space   Skip     Enter   Restart"),
                x, h - 44, 14, aqua, 1, 0, .5);
    } else if (replaying) {
        d.box(x - 222, h - 87, 444, 4, glass);
        d.box(x - 222, h - 87, float(444 * playback().play / max(.001, playback().replayLength())), 4, gold);
        d.label(
            fmt(radio.xbox
                    ? "%.2f×    A   Pause     Haut / Bas   Vitesse     Y   Caméra    RB   Photo    B   Retour"
                    : "%.2f×    Espace   Pause     Haut / Bas   Vitesse     C   Caméra    Échap   Retour",
                rate),
            x, h - 49, 14, white, 1, 0, .5);
    } else if (!firstArch) {
        d.box(x - 213, h - 56, 426, 25, glass);
        const char *hint =
            a.perth && testing ? (radio.xbox ? "Mesure automatique   /   B pour annuler"
                                             : "Mesure automatique   /   Échap pour annuler")
            : a.rush.active    ? (radio.dev ? "Carré / R   Secteur     L1 + Carré / F4   Vol libre"
                                            : "R   Secteur     F4   Vol libre     Maj   Précision")
            : a.mode == SPORT && canChooseSite
                ? (radio.dev ? "L1 + Droite  Site    L1 + Haut  GPS    R2  Freiner"
                             : "N   Site     B   GPS     F1   Aide")
            : a.mode == SPORT && camera != 4 ? (radio.dev ? "R2   Freiner     /     L1 + Haut   GPS"
                                                          : "Relâche pour freiner     /     B   Retour GPS")
            : a.perth && canChooseSite
                ? (radio.dev ? "L1 + Droite  Site   L1 + Bas  Météo   L1 + Carré  Défi"
                             : "N  Site    B  Sport    F4  Défi    F5  Météo    F1  Aide")
            : canChooseSite
                ? (radio.dev ? "L1 + Droite  Site    L1 + Haut  Sport    L1 + Gauche  Lumière"
                             : "N   Site     B   Sport     L   Lumière     F1   Aide")
            : a.perth && camera == 4 ? (radio.dev ? "Triangle   Retour     L2   Descendre"
                                                  : "V   Retour      Maj + Ctrl   Descendre")
            : a.perth                ? (radio.dev ? "L1 + Triangle   Vue verticale     Carré   Repartir"
                                                  : "V   Vue verticale     C   Caméra     R   Repartir")
            : testing                ? (radio.xbox  ? "A ou Entrée    Quitter la mesure et piloter"
                                        : radio.dev ? "× ou Entrée    Quitter la mesure et piloter"
                                                    : "Entrée    Quitter la mesure et piloter")
            : radio.dev              ? "Triangle  Caméra     Carré  Repartir     Options  Pause"
                                     : "C  Caméra    O  Photo    R  Repartir    Échap  Pause";
        d.label(glButtons(radio, hint), x, h - 39, 12.5, white, 0, .35, .5);
    }
}
inline void Session::sequencePanel(WaterView wet, ImpactView hit) {
    auto &d = ui;
    float x = d.w * .5f;
    if (wet && camera == 1 && wet.time > wet.event->lens + .82) {
        float alpha = float(sm(.82, 1.08, wet.time - wet.event->lens));
        d.label("IMMERSION", x, d.h * .5f, 18, fade(white, alpha), 2, 3.8, .5);
    }
    if (page == Page::Replay) {
        d.box(x - 250, d.h - 66, 500, 34, glass);
        d.label(fmt(radio.xbox ? "%.2f×    A  Pause    Y  Caméra    RB  Photo    B  Retour"
                               : "RELECTURE   /   %.2f×      C   Caméra      Échap   Retour",
                    rate),
                x, d.h - 44, 13, white, 2, 0, .5);
    } else if (hit ? hit.time > .52 : wet.time > 1.15) {
        d.box(x - 165, d.h - 63, 330, 32, glass);
        d.label(radio.xbox  ? "X   Repartir     A   Bilan     RB   Photo"
                : radio.dev ? "Carré   Repartir      Croix   Bilan"
                            : "R   Repartir      Entrée   Bilan",
                x, d.h - 42, 14, white, 1, .25, .5);
    }
}
inline void Session::result() {
    auto &d = ui;
    float x = d.w / 2 - 395, y = d.h / 2;
    bool pause = page == Page::Pause;
    const bool recap = !pause && f.rush.active;
    const bool ranked = recap && f.done && f.rush.complete() && !log.assisted && !f.rush.first &&
                        !autoFly && f.mode == SPORT && !f.crashed && !f.drillMiss;
    const auto advice = recap ? trial::debrief(f.rush, personal, !ranked) : trial::Debrief{};
    if (canReviewIncident()) {
        d.box(x, y + 230, 790, 46, glass);
        d.label(Incident(f, &log.frames[log.frames.size() - 2].a.p).advice, x + 16, y + 259, 15, white, 1);
        d.label(radio.xbox ? tr("Y   Revoir en FPV", "Y   Watch in FPV")
                : radio.dev ? tr("Triangle   Revoir en FPV", "Triangle   Watch in FPV")
                            : tr("Espace   Revoir en FPV", "Space   Watch in FPV"),
                x + 774, y + 259, 14, aqua, 1, 0, 1);
    }
    d.label(pause     ? "IKAROS   /   EN PAUSE"
            : autoFly ? "DÉMONSTRATION   /   BILAN"
                      : "CARNET DE VOL",
            x, y - 216, 13, gold, 2, 2.6);
    d.label(pause ? "Vol en pause"
            : f.rush.active && f.done
                ? (log.assisted ? "Entraînement terminé"
                                : std::string(f.rush.route().name()) + tr(" · Arrivée", " · Finish"))
            : f.rush.active && f.drillMiss       ? std::string(causeText(f.cause))
            : recap && !f.crashed                ? tr("Défi interrompu", "Run ended")
            : f.drillMiss                        ? "Reprends la ligne"
            : school.finished                    ? "Exercice réussi"
            : f.paris && f.done                  ? "Circuit d’Iéna réussi"
            : f.perth && f.done                  ? "Huit réussi à Perth"
            : f.done                             ? "Atterrissage réussi"
            : f.inWater()                        ? (f.paris   ? "Immersion dans la Seine"
                                                    : f.perth ? "Immersion dans la Swan"
                                                              : "Immersion dans le lac")
            : f.perth && f.grounded && f.started ? "Posé réussi"
            : f.crashed                          ? std::string(causeText(f.cause))
                                                 : "Fin du vol libre",
            x - 2, y - 148, recap ? 36 : 44, white, 1, -.7);
    d.box(x, y - 117, 790, 1, fade(white, .26));
    std::string keys[] = {"DURÉE", "PARCOURS", "VITESSE MAX.",
                          f.rush.active                        ? "SECTEURS"
                          : school.id >= 0 && !school.course() ? "PROGRESSION"
                          : f.paris                            ? "BALISES D’IÉNA"
                          : f.perth                            ? "BALISES DU HUIT"
                          : f.freeFly                          ? "ALT. MAX."
                                                               : "SCORE"};
    std::string values[] = {fmt(f.paris ? "%.2f s" : "%.1f s", f.flying), fmt("%.1f m", f.dist),
                            fmt("%.1f km/h", f.maxSpeed * 3.6),
                            school.id >= 0 && !school.course() ? fmt("%.0f %%", 100 * school.progress())
                            : f.perth   ? fmt("%d / %d", f.beacon, Flight::totalBeacons)
                            : f.freeFly ? fmt("%.1f m", f.maxHeight)
                                        : fmt("%d / 1000", f.score())};
    if (f.rush.active) {
        keys[0] = log.assisted ? "ENTRAÎNEMENT" : "CHRONO";
        keys[1] = "DISTANCE CHRONO";
        values[0] = fmt("%.3f s", f.rush.elapsed(f.flying));
        const auto &track = f.rush.route();
        const double progress = track.station(f.a.p) - track.station(track.gates[f.rush.first]);
        values[1] = fmt("%.1f m", clamp(progress, 0., track.length(f.rush.first)));
        if (advice.compared) {
            keys[1] = tr("ÉCART TOTAL", "TOTAL GAP");
            values[1] = fmt("%+.3f s", advice.totalDelta);
        }
        values[3] = fmt("%d / %d", f.rush.cleared() - f.rush.first, 3 - f.rush.first);
    }
    for (int i = 0; i < 4; i++) {
        d.label(keys[i], x + 202 * i, y - 77, 12, dim, 2, 1);
        d.label(values[i], x + 202 * i, y - 37, 23, i == 3 ? aqua : white, 1);
    }
    d.box(x, y - 7, 790, 1, fade(white, .26));
    std::string line1 =
        pause         ? "Prends le temps de régler tes commandes."
        : f.done      ? fmt("Trois anneaux. Vitesse verticale au contact de %.2f m/s.", f.landing)
        : f.crashed   ? fmt("Choc à %.1f km/h. Dégâts estimés à %.0f %%.", 3.6 * glm::length(f.a.v),
                            100. * (1. - std::accumulate(f.health.begin(), f.health.end(), 0.) * .25))
        : f.unlimited ? fmt("Vitesse moyenne de %.1f km/h.", f.flying > 0 ? 3.6 * f.dist / f.flying : 0.)
                      : fmt("Tu as consommé %.0f mAh.", f.mah);
    std::string line2 =
        pause    ? (radio.xbox ? "RB   Réglages     /     Menu   Reprendre"
                               : "K   Réglages     /     F1   Guide de pilotage")
        : f.done ? (f.landing > .9 ? "Réduis ta descente dans le dernier mètre."
                                   : "Bonne approche. Essaie maintenant le mode Altitude.")
        : f.cause == "Impact sur la plateforme"
            ? (radio.xbox ? "Freine avec RT avant le ponton puis descends avec LT."
                          : "Freine avant le ponton puis descends en maintenant la touche Maj.")
        : f.crashed ? "Ralentis pour aligner le losange avec le centre de ta trajectoire."
                    : "Essaie le parcours pour travailler la précision.";
    if (!pause && f.inWater()) {
        line1 = fmt("Contact avec l’eau   /   Descente %.2f m/s   /   Vitesse horizontale %.2f m/s",
                    f.landing, horiz(f.a.v));
        line2 = horiz(f.a.v) > 4 ? "Freine avant de descendre. Garde une marge au-dessus du lac."
                : f.mode == GPS || f.mode == SPORT
                    ? "Repasse au neutre plus tôt. Vise un stationnaire à 2 m du lac."
                    : "Interromps la descente plus tôt et stabilise-toi au-dessus du lac.";
    }
    if (f.perth && !pause) {
        if (f.done) {
            line1 = fmt("Boucle complète et retour au ponton à %.2f m/s.", f.landing);
            line2 = autoFly ? (radio.xbox ? "Appuie sur A en démonstration pour prendre la main."
                                          : "Appuie sur Entrée en démonstration pour prendre la main.")
                            : "Essaie la même trajectoire en FPV.";
        } else if (f.cause == "Limite du secteur de Perth" || f.cause == "Limite du secteur de Paris") {
            line1 = f.paris ? "La carte se prolonge vers Nation. Le plafond est à 1 500 m au-dessus de la Seine."
                            : "Le secteur s’étend à 6 km du pont et 1 500 m au-dessus de la Swan.";
            line2 = "Suis le repère H pour retrouver le ponton.";
        } else if (f.inWater())
            line2 = f.paris ? "Vise 2 m au-dessus de la Seine avant de passer sous le pont."
                            : "Vise 2 m au-dessus de la Swan et stabilise-toi avant le virage.";
        else if (f.cause.starts_with("Impact avec")) {
            double speed = glm::length(f.a.v - f.impactVelocity);
            line1 = fmt("Vitesse relative au contact   %.1f km/h", speed * 3.6);
            line2 = f.impactRpm == 0 ? "Choisis une zone de posé en dehors de la circulation."
                                    : "Garde de la marge au-dessus des passants et des véhicules.";
        } else if (f.cause == "Impact urbain")
            line2 = "Vérifie le dégagement des hélices et reste à distance des façades et du feuillage.";
        else if (f.cause == "Atterrissage brutal")
            line2 = "Descends sous 1,65 m/s et freine à moins de 2,25 m/s à l’horizontale.";
        else if (f.cause == "Appui insuffisant" || f.cause == "Attitude instable")
            line2 = "Stabilise le drone à plat et éloigne-toi du bord avant de descendre.";
        else if (f.grounded && f.started) {
            line1 = fmt("%s   /   Contact à %.2f m/s   /   Altitude %.1f m", siteText(siteName(f.resting)),
                        f.landing, f.a.p.y);
            line2 =
                fmt("Posés hors ponton pendant ce vol   %d. Le retour sur le H valide le parcours.", f.stops);
        } else if (!f.crashed)
            line2 = "Vise les 37 balises puis pose-toi sur le H du ponton.";
    }
    if (!pause && f.drillMiss) {
        line1 = school.soft ? "Descente trop rapide pour cet exercice."
                            : "Le centre de l’anneau est encore trop loin.";
        line2 = school.soft ? "Vise un contact sous 1 m/s."
                            : fmt("Vise à moins de %.1f m du centre.", school.tolerance);
        glTranslate(line2);
        line2 += glText(radio.xbox ? " X pour réessayer." : " R pour réessayer.");
    }
    if (!pause && school.finished) {
        line1 = std::string(glText("Exercice validé  /  ")) + lesson(school.id).name;
        line2 = school.id < 9 ? std::string(glText("Prochaine étape, ")) + lesson(school.id + 1).name
                              : "Les dix exercices sont disponibles pour affiner ton pilotage.";
    }
    if (!pause && school.finished && school.focus >= 0) {
        line1 = fmt("Cercle %d   /   écart %.2f m   /   cible %.2f m", school.focus + 1,
                    sqrt(max(0., 1 - f.accuracy)) * (hoop - tube - hull), school.tolerance);
        line2 = "Passage maîtrisé. Essaie maintenant le parcours complet.";
    }
    if (!pause && school.soft && school.finished)
        line1 = fmt("Posé de précision   /   %.2f m/s", f.landing);
    if (recap) {
        double best = bestTimes[f.rush.course];
        if (log.assisted || f.rush.first)
            line2 = tr("Entraînement hors classement.", "Unranked practice.");
        else if (!trialStored)
            line2 = tr("Record non enregistré.", "Record not saved.");
        else {
            line2.clear();
            if (f.done)
                line2 =
                    std::string(medalName(f.rush.route().medals.award(f.rush.elapsed(f.flying)))) + "   ·   ";
            if (best > 0)
                line2 += fmt(trialRecord ? tr("Nouveau record   %.3f s", "New best   %.3f s")
                                         : tr("Record   %.3f s", "Best   %.3f s"),
                             best);
            else
                line2 += f.rush.route().name();
        }
        if (trialReward.active())
            d.label(fmt("%s%s   ·   %d/%d", trialReward.promoted ? "PROMOTION    " : "",
                        trialReward.title(), trialReward.completed, passport::Profile::total),
                    x + 348, y - 216, 14, trialReward.promoted ? gold : aqua, 1, 0, .5);
        d.label(line2, x + 790, y - 216, 15, trialStored ? aqua : gold, 1, 0, 1);
        for (int i = 0; i < 3; ++i) {
            const float left = x + 267 * i;
            const bool focus = i == advice.sector;
            d.box(left, y + 6, 256, 61, focus ? C(.20, .15, .12, .98) : C(.04, .13, .17, .98));
            if (focus)
                d.box(left, y + 6, 256, 2, gold);
            d.label(fmt(tr("SECTEUR %d", "SECTOR %d"), i + 1), left + 14, y + 26, 12, focus ? gold : dim, 2);
            const double seconds = f.rush.split[i];
            d.label(seconds > 0 ? fmt("%.3f s", seconds) : "-", left + 14, y + 54, 19, white, 2);
            if (advice.compared)
                d.label(advice.gap(i), left + 242, y + 26, 13, advice.delta[i] > 0 ? gold : aqua, 1, 0, 1);
        }
        d.label(advice.text, x, y + 94, 16, advice.sector >= 0 ? gold : white, 1);
        if (advice.compared)
            d.label(fmt(tr("Record précédent   %.3f s", "Previous best   %.3f s"),
                        trial::total(personal.previous)),
                    x + 790, y + 94, 13, dim, 1, 0, 1);
        else if (!advice.checkpoint.empty())
            d.label(advice.checkpoint, x + 790, y + 94, 13, dim, 1, 0, 1);
        if (ranked && !testing && trialRecord && trialStored && trialGhost == trial::Own)
            d.label(trial::ghostSaved(personal.previous), x, y + 119, 13, aqua, 1);
        else if (saved)
            d.label(tr("Blackbox enregistrée", "Blackbox saved"), x, y + 119, 13, aqua, 1);
        if (ranked && log.frames.size() > 1)
            d.label(fmt(tr("Exporter le fantôme   %s puis %s", "Export ghost   %s then %s"),
                        radio.dev ? glButtons(radio, "L1 / J").c_str() : "J",
                        radio.dev ? glButtons(radio, "R1 / E").c_str() : "E"),
                    x + 790, y + 119, 13, dim, 1, 0, 1);
        if (advice.sector >= 0)
            d.key(radio.dev ? glButtons(radio, "Carré / R") : "R",
                  fmt(tr("Entraînement S%d   /   hors classement", "Practise S%d   /   unranked"),
                      advice.sector + 1),
                  x + 212, y + 157);
        d.key("F4", "Vol libre", x + 605, y + 157);
        d.box(x, y + 134, 194, 38, aqua);
        const auto restart = radio.dev ? glButtons(radio, tr("Croix/Entrée", "Cross/Enter")) : tr("Entrée", "Enter");
        d.label(restart + (radio.dev ? tr("   Refaire", "   Retry") : tr("   Refaire le défi", "   Retry full course")), x + 97, y + 158, 14, dark, 1, 0,
                .5);
    } else if (pause && fromLauncher) {
        d.box(x, y + 14, 790, 72, fade(dark, .88));
        d.box(x, y + 14, 3, 72, aqua);
        d.label(tr("Retour aux paramètres", "Back to settings"), x + 18, y + 44, 19, white, 1);
        d.label(tr("Met fin au vol en cours", "Ends this flight"), x + 18, y + 68, 15, dim);
        d.label(pauseSettingsKeys(radio.dev != nullptr, radio.xbox), x + 772, y + 56, 18, aqua, 1, 0, 1);
        d.label(tr("Échap   Reprendre     /     F1   Guide de pilotage",
                   "Esc   Resume     /     F1   Flight guide"),
                x, y + 119, 14, dim);
    } else {
        d.label(line1, x, y + 40, 19, white, 1);
        d.label(line2, x, y + 77, 16, dim);
    }
    if (!pause && !recap && saved)
        d.label("Télémétrie CSV et bilan JSON enregistrés dans runs/", x, y + 119, 13, aqua, 2);
    if (pause && !autoFly && !testing && (radio.armRequired() || radio.missing())) {
        const char *status = radio.missing()     ? radio.notice()
                             : radio.armLocked() ? tr("Drone désarmé", "Drone disarmed")
                                                 : tr("Drone armé", "Drone armed");
        d.label(status, x, y + 158, 14, radio.armed ? aqua : gold, 1);
    }
    if (!recap)
        d.key(pause ? (radio.xbox ? "A" : "ENTRÉE") : (radio.xbox ? "X" : "R"),
              pause ? "Reprendre" : "Repartir", x, y + 201);
    if (log.frames.size() > 1)
        d.key(radio.xbox            ? "Affichage"
              : recap && radio.sony ? "Create"
                                    : "P",
              "Revoir le vol", recap ? x : x + 212, y + 201);
    if (pause && fromLauncher)
        d.key(radio.dev ? glButtons(radio, "K / R1") : "K", tr("Commandes", "Controls"), x + 404, y + 201);
    else
        d.key(radio.dev ? glButtons(radio, pause ? "Carré" : "Rond") : "B",
              fromLauncher ? "Retour au lanceur" : "Menu principal", x + 404, y + 201);
    if (log.frames.size() > 1)
        d.key(radio.dev ? glButtons(radio, "L1") : "J", "Blackbox", x + 605, y + 201);
    if (recap && recoverable())
        d.label(fmt(tr("Retour arrière   -%.1f s", "Backspace   -%.1f s"), f.flying - memory.front().f.flying),
                x + 200, y + 201, 13, gold, 1);
    else if (!pause && recoverable())
        d.label(delay >= 0 ? fmt("Reprise dans %.1f s   /   %s pour analyser", max(.0, delay - timer),
                                 radio.xbox ? "LB" : "J")
                           : fmt("Retour arrière   /   Revenir %.1f s avant le choc",
                                 f.flying - memory.front().f.flying),
                x, y + 158, 14, gold, 1);
    if (!pause && f.crashed)
        d.label(fmt("Hélices   %.0f   %.0f   %.0f   %.0f %%", 100 * f.health[0], 100 * f.health[1],
                    100 * f.health[2], 100 * f.health[3]),
                x + 790, y + 119, 12, gold, 2, 0, 1);
}
} // namespace ik

namespace ik {
inline void Session::schoolMenu() {
    auto &d = ui;
    float x = d.w * .5f - 480, y = d.h * .5f;
    d.label("IKAROS    /    FORMATION", x, y - 280, 13, gold, 2, 2);
    d.label("École de pilotage", x - 2, y - 228, 41, white, 1);
    d.box(x, y - 204, 960, .8, fade(dim, .33));
    for (int i = 0; i < 10; i++) {
        float k = y - 158 + i * 40;
        bool selected = i == subject;
        if (selected)
            d.box(x - 8, k - 25, 424, 36, white);
        d.label(fmt("%02d", i + 1), x + 12, k, 13, selected ? dark : gold, 2);
        d.label(lesson(i).name, x + 58, k, 16, selected ? dark : white, selected, 0);
        if (school.best[i])
            d.circle({x + 387, k - 5}, 5, selected ? dark : aqua);
    }
    float a = x + 468;
    const auto &m = lesson(subject);
    d.label(fmt("EXERCICE  %02d   /   %s", subject + 1, modes[m.mode]), a, y - 158, 13, gold, 2, 1.3);
    d.label(m.name, a - 1, y - 106, 30, white, 1);
    auto paragraph = [&](std::string txt, float b, C c) {
        std::istringstream src(txt);
        std::string word, line;
        while (src >> word) {
            if (line.size() + word.size() > 51) {
                d.label(line, a, b, 16, c);
                b += 26;
                line.clear();
            }
            line += word + " ";
        }
        if (!line.empty())
            d.label(line, a, b, 16, c);
    };
    paragraph(m.goal, y - 57, white);
    d.label("CONSEIL", a, y + 36, 13, aqua, 2, 1);
    const char *tip =
        radio.mapped() && subject == 0
            ? tr("Monte et descends avec les gaz.", "Climb and descend with the throttle.")
        : radio.mapped() && subject == 9 ? tr("Maintiens Maj, avance doucement et garde le cap.",
                                              "Hold Shift, move slowly forwards and stay on course.")
        : radio.xbox && subject == 0     ? "Monte avec le stick gauche et descends avec LT."
        : radio.xbox && subject == 9     ? "Maintiens LB, avance avec le stick droit et garde le cap."
                                         : m.tip;
    paragraph(glButtons(radio, tip), y + 70, dim);
    d.label(school.best[subject] ? "Validé" : "À réaliser", a, y + 183, 16, school.best[subject] ? aqua : dim,
            1);
    d.box(x, y + 240, 960, 1, fade(dim, .33));
    d.key(radio.xbox ? "B" : "ESC", "Menu", x, y + 283);
    d.key(radio.xbox ? "A" : "ENTRÉE", "Démarrer", x + 170, y + 283);
    int passed = std::count_if(school.best.begin(), school.best.end(), [](int q) { return q > 0; });
    d.label(fmt("%d / 10 exercices validés", passed), x + 960, y + 283, 15, white, 1, 0, 1);
}
inline void Session::trainingHud(const Flight &a) {
    auto &d = ui;
    float x = d.w * .5f, y = d.h * .5f;
    d.box(x - 175, 30, 350, 48, glass);
    d.label(lesson(school.id).name, x, 55, 16, white, 1, .3, .5);
    d.box(x - 157, 65, 314, 3, fade(dim, .47));
    d.box(x - 157, 65, 314 * school.progress(), 3, aqua);
    std::string action = school.action();
    if (!school.points.empty()) {
        V to = school.target() - a.a.p;
        if (abs(to.y) > 1.45)
            action += fmt("    /    %s de %.1f m", glText(to.y > 0 ? "Monte" : "Descends"), abs(to.y));
        else
            action += fmt("    /    %.1f m", horiz(to));
    }
    if (a.grounded)
        action = radio.armLocked() ? tr("Drone désarmé", "Drone disarmed")
                 : radio.mapped()  ? tr("Décolle avec les gaz", "Take off with the throttle")
                 : radio.dev       ? "Décolle avec le stick gauche"
                                   : "Décolle avec Espace";
    d.box(x - 231, d.h - 105, 462, 37, glass);
    d.label(action, x, d.h - 80, 16, white, 1, 0, .5);
    if (school.id == 2 || school.id == 8 || school.id == 9)
        return;
    F2 corner(d.w - 110, y);
    d.circle(corner, 79, glass, 0, 72);
    d.circle(corner, 73, fade(dim, .23), 1);
    float zoom = 3.9f;
    for (V p : school.points)
        zoom = min(zoom, float(62. / max(.1, horiz(p - a.a.p))));
    auto radar = [&](V p) {
        V diff = p - a.a.p;
        F2 o(diff.x, diff.z);
        return corner + o * min(zoom, 67.f / max(.01f, glm::length(o)));
    };
    auto &pts = school.points;
    for (size_t i = 1; i < pts.size(); i++)
        d.line(radar(pts[i - 1]), radar(pts[i]), 1.25, fade(dim, .6));
    d.circle(radar(school.target()), 7, gold, 2, 22);
    V fwd = Flight::flatForward(a.a.q);
    F2 nose(fwd.x, fwd.z), s(-nose.y, nose.x);
    d.tri(corner + 10.f * nose, corner - 6.f * nose + 4.f * s, corner - 6.f * nose - 4.f * s, white);
    d.label(fmt("CIBLE   %.1f m", school.target().y), corner.x, corner.y + 106, 13, gold, 2, .1, .5);
}
} // namespace ik

#include "dashboard.hpp"
