#pragma once
#include "session.hpp"
namespace ik {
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
    d.circle({x + 5, d.h - 44}, 4.2, radio.dev ? aqua : gold);
    d.label(radio.deckPad ? "Steam Deck"
            : radio.xbox   ? "Xbox  /  " + radio.link
            : radio.sony ? "DualSense  /  " + radio.link
            : radio.dev  ? "Manette  /  SDL3"
                         : "Clavier  /  AZERTY",
            x + 21, d.h - 39, 14, white, 0, .4);
    d.key(radio.xbox ? "Affichage" : "F1", "Guide de pilotage", x + 215, d.h - 39);
    d.key(radio.dev ? radio.labels("R3") : "F9 / I", "FPS", x + 422, d.h - 39);
    d.key(radio.dev ? radio.labels("L1") : "TAB", "Atelier", x + 553, d.h - 39);
    d.box(d.w - x - 206, 34, 217, 33, fade(dark, .58));
    d.label(radio.deckHost ? "DECK  /  0.13.0-rc.1" : "LINUX  /  0.13.0-rc.1", d.w - x, 56, 12, white, 2, 1.3, 1);
    if (chosen == 8) {
        // Keep the longer Paris credits above the keyboard/controller strip at 16:10.
        d.label("PARIS   /   FRANCE", d.w - x, d.h - 114, 15, white, 1, 2.4, 1);
        d.label(fmt("CIRCUIT D’IÉNA  /  RAYON 4 KM  /  %u DÉPARTS", unsigned(parisSites.size())), d.w - x,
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
inline void Session::config() {
    auto &d = ui;
    float x = d.w / 2 - 480, y = d.h / 2;
    d.label("RÉGLAGES    /    02", x, y - 272, 13, gold, 2, 2);
    d.label("Commandes et image", x - 2, y - 222, 37, white, 1);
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
                                         f.env.breeze ? "Activé" : "Calme",
                                         fmt("%.0f %%", volume * 100),
                                         fmt("%.1f %%", 100 * c.dead),
                                         fmt("%.0f %%", 100 * c.expo),
                                         fmt("%.0f %%", 100 * c.gain),
                                         radio.sony ? (radio.adaptive ? "Essai actif" : "Désactivées")
                                                    : "Indisponibles",
                                         radio.dev ? (radio.stage ? "Valider" : "Démarrer") : "Hors ligne"};
    for (int i = 0; i < 9; i++) {
        float ty = y - 153 + 46 * i;
        bool pick = setting == i;
        if (pick)
            d.box(x - 10, ty - 28, 505, 42, fade(white, .95));
        d.label(labels[i], x + 5, ty, 16, pick ? dark : white, 0, .25);
        d.label(values[i], x + 468, ty, 15, pick ? dark : dim, 1, 0, 1);
    }
    x += 544;
    d.label(radio.xbox ? "MODE 2    /    EXPÉRIMENTAL" : "MODE 2", x, y - 157, 13, gold, 2, 2);
    d.label(radio.deckPad ? "Steam Deck"
            : radio.xbox   ? "Xbox"
            : radio.sony ? "DualSense"
            : radio.dev  ? "Manette SDL3"
                         : "Aucune manette",
            x, y - 115, 26, white, 1);
    d.label(radio.dev ? radio.link + (radio.power >= 0 ? fmt("   /   Batterie %d %%", radio.power) : "")
                      : "Branche la manette ou active le Bluetooth.",
            x, y - 85, 15, dim);
    for (int j = 0; j < 2; j++) {
        F2 p(x + 85 + 208 * j, y + 18);
        d.circle(p, 66, fade(white, .065));
        d.circle(p, 66, dim, 1.3);
        d.circle(p, 66 * c.dead, fade(gold, .6), 1);
        d.line(p - F2(65, 0), p + F2(65, 0), .8, fade(dim, .55));
        d.line(p - F2(0, 65), p + F2(0, 65), .8, fade(dim, .55));
        d.circle(p + F2(radio.raw[2 * j], radio.raw[2 * j + 1]) * 62.f, 7, gold);
        d.label(j ? "ROULIS  /  TANGAGE" : "GAZ  /  LACET", p.x, p.y + 95, 12, dim, 2, .2, .5);
    }
    if (radio.dev) {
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
                        radio.activeTouch ? "actif"
                        : radio.touch     ? "détecté"
                                          : "absent"),
                    x, y + 216, 12, dim, 2);
    }
    x -= 544;
    d.box(x, y + 249, 960, 1, fade(white, .25));
    d.key(radio.xbox ? "B" : "ESC", "Retour", x, y + 289);
    d.key(radio.xbox ? "X" : "K", "Calibrer", x + 140, y + 289);
    d.label(radio.xbox ? "Croix directionnelle pour régler   /   A pour valider"
                       : "Flèches pour régler   /   Entrée pour valider",
            x + 960, y + 289, 14, dim, 0, .3, 1);
}
inline void Session::help() {
    auto &d = ui;
    float x = d.w / 2 - 477, y = d.h / 2;
    if (f.perth) {
        d.label(f.paris ? "PARIS    /    RAYON 4 KM    /    PLAFOND 1 500 M"
                        : "PERTH    /    6 KM DE RAYON    /    PLAFOND 1 500 M",
                x, y - 290, 13, gold, 2, 2);
        d.label(f.paris ? "Le contre-la-montre d’Iéna" : "Le huit sous le pont", x - 2, y - 241, 39, white,
                1);
        d.label(f.paris
                    ? "Vise les 37 balises à 2 m sur la Seine et pose-toi sur le H pour arrêter le chrono."
                    : "Vise les 37 balises à 2 m au-dessus de la Swan, puis reviens te poser sur le H.",
                x, y - 199, 18, white);
        d.label(
            radio.labels(
                "Sur un toit ou un sol dégagé, ralentis puis descends avec Maj + Ctrl ou L2. Redécolle sur "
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
    const char *table[][3] = {{"Monter / descendre", "Espace / Ctrl", "Stick gauche vertical"},
                              {"Tourner sur place", "A / E", "Stick gauche horizontal"},
                              {"Avancer / reculer", "Z / S", "Stick droit vertical"},
                              {"Glisser à gauche / droite", "Q / D", "Stick droit horizontal"},
                              {"Précision à l’approche", "Maj gauche", "L1"},
                              {"Poursuite / FPV / cinéma", "C", "Triangle"},
                              {"Sport / Retour GPS", "B", "L1 + flèche haut"},
                              {"GPS / Altitude / Angle / Acro / Sport", "F", "Flèche droite"},
                              {"Repartir du ponton", "R", "Carré"},
                              {"Terminer un vol libre", "X", "L3"},
                              {"Pause / reprise", "Échap", "Options"}};
    d.label("ACTION", x, y - 109, 13, gold, 2, 1.5);
    d.label("AZERTY", x + 399, y - 109, 13, gold, 2, 1.5);
    d.label(radio.deckPad ? "STEAM DECK" : radio.xbox ? "XBOX" : "DUALSENSE", x + 663, y - 109, 13, gold, 2, 1.5);
    for (size_t i = 0; i < std::size(table); i++) {
        float yy = y - 72 + i * 32;
        d.box(x, yy - 23, 954, .75, fade(white, .16));
        for (int j = 0; j < 3; j++)
            d.label(j == 2 ? radio.labels(table[i][j]) : table[i][j],
                    x + (j == 0   ? 0
                         : j == 1 ? 399
                                  : 663),
                    yy, 15, j == 0 ? white : dim, j == 0 ? 1 : 0);
    }
    d.key(radio.xbox ? "B" : "ESC", "Retour", x, y + 289);
    if (radio.xbox)
        d.label(f.perth
                    ? "LB + Droite  Site    LB + Y  Verticale    LB + Gauche  Lumière    RB  Photo    RS  FPS"
                    : "RT  Frein    LT  Descente    RB  Photo    LB + Gauche  Lumière    RS  FPS",
                x + 954, y + 289, 14, dim, 0, 0, 1);
    else
        d.label(f.perth
                    ? "N  Site    V  Verticale    G  Guidage    Y  Textures    L / L1 + Gauche  Lumière    U "
                      " 125 %    F7  Auto"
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
                               : fmt("%02d:%02d%s", time / 60, time % 60, p.light == 0 ? "  VOL" : ""),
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
        d.label(radio.dev
                    ? radio.labels(
                          "Stick droit   Orbite       Stick gauche   Zoom       Croix   Enregistrer       "
                          "Rond   Retour")
                    : "Glisser ou flèches   Orbite       Molette   Zoom       Entrée   Enregistrer     "
                      "  O   Retour",
                x, h - 70, 15, white, 1, .1, .5);
        std::string tips = radio.dev
                               ? radio.labels("Triangle   Lumière       Carré   Scène       Gauche   Grille")
                               : "T   Lumière       V   Scène       H   Grille";
        if (r.quality && p.composition != 2)
            tips += radio.dev ? "       Droite   Profondeur de champ" : "       C   Profondeur de champ";
        d.label(tips, x, h - 44, 14, dim, 0, .3, .5);
    }
    if (timer < noteUntil) {
        d.box(x - 156, h - 149, 312, 35, glass);
        d.label(note, x, h - 126, 15, aqua, 1, .1, .5);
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
            : a.paris        ? "PARIS   /   VOL"
            : a.perth        ? "PERTH   /   VOL"
            : a.freeFly      ? "VOL LIBRE"
                             : "PREMIER VOL",
            89, 50, 13, white, 1, 1.5);
    d.label(fmt("%s   /   %s", modes[a.mode],
                camera == 4   ? "VERTICALE"
                : camera == 1 ? "FPV"
                : camera == 2 ? "CINÉ"
                              : "POURSUITE"),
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
    if (a.perth && !replaying && camera != 2) {
        V goal = a.port();
        bool choosing = a.grounded && !a.started && !autoFly && !testing;
        bool route = !choosing && guide && !boundary && a.beacon < Flight::totalBeacons &&
                     horiz(a.a.p - (a.paris ? ienaPier : quay)) < 84;
        if (route)
            goal = a.waypoint(a.beacon);
        V offset = goal - a.a.p;
        if (!boundary) {
            d.box(x - 173, 30, 346, 47, glass);
            d.label(choosing ? fmt("%02u   /   %s", a.departure + 1, a.sites()[a.departure].name)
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
        if ((!choosing && guide) || boundary) {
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
                d.circle(mid + q, 13, route ? gold : aqua, 2);
                if (!route)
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
            d.label(fmt("%s   /   POSÉ   %.2f m/s", siteName(a.resting), a.landing), x - 218, h - 79, 13,
                    aqua, 2);
            d.label(radio.dev ? "Stick gauche   Redécoller" : "Espace   Redécoller", x + 216, h - 79, 14,
                    white, 1, 0, 1);
        } else if (showApproach) {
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
            d.label(fmt("%s   /   %.2f m", s.kind == Site::Obstacle ? "DISTANCE" : siteName(s.kind), height),
                    x - 202, h - 79, 14, white, 2);
            d.label(status, x + 202, h - 79, 13, color, 1, .65, 1);
        } else if (autoFly || a.grounded || (a.flying < 7 && !testing)) {
            d.box(x - 240, h - 98, 480, 30, glass);
            const char *help =
                autoFly ? (radio.dev ? "Croix   Prendre les commandes" : "Entrée   Prendre les commandes")
                : a.grounded && !a.started ? (radio.dev ? "Stick G   Décoller    /    Croix   Démo du pont"
                                                        : "Espace   Décoller    /    Entrée   Démo du pont")
                : radio.dev                ? "Triangle   Caméra     /     L3   Bilan de vol"
                                           : "G   Huit guidé ou vol libre     /     X   Bilan de vol";
            d.label(radio.labels(help), x, h - 78, 14, aqua, 1, .1, .5);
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
        else if (radio.dev && radio.needCentre)
            tip = radio.xbox ? "Relâche les sticks et les gâchettes"
                             : "Relâche les deux sticks pour les activer";
        else if (a.grounded)
            tip = radio.dev ? "Pousse le stick gauche pour décoller" : "Maintiens Espace pour décoller";
        else if (timer - lastGate < 1.6)
            tip = fmt("Anneau %d franchi", a.passed);
        else if (land && horiz(offset) < 5 && horiz(a.a.v) > 1.65)
            tip = radio.dev ? radio.labels("Freine avec R2 avant de descendre")
                            : "Relâche Z pour freiner avant de descendre";
        else if (land && horiz(offset) < 3.7)
            tip = radio.dev ? radio.labels("Maintiens L1 et baisse doucement les gaz")
                            : "Maintiens Maj + Ctrl pour te poser";
        else if (land)
            tip = fmt("Vise le H du ponton turquoise   /   %.1f m à parcourir", horiz(offset));
        else if (offset.z > 0)
            tip = "Anneau manqué. Recule et reprends l’approche.";
        else if (abs(offset.y) > .75)
            tip = fmt("%s de %.1f m", offset.y > 0 ? "Monte" : "Descends", abs(offset.y));
        else if (abs(offset.x) > 1.3)
            tip = fmt("Décale-toi de %.1f m à %s", abs(offset.x), offset.x > 0 ? "droite" : "gauche");
        else
            tip = radio.dev ? "Pousse le stick droit vers l’avant" : "Avance avec Z ou la flèche du haut";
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
    if (replaying) {
        d.box(x - 222, h - 87, 444, 4, glass);
        d.box(x - 222, h - 87, float(444 * playback().play / max(.001, playback().replayLength())), 4, gold);
        d.label(
            fmt(radio.xbox
                    ? "%.2f×    A   Pause     Haut / Bas   Vitesse     Y   Caméra    RB   Photo    B   Retour"
                    : "%.2f×    Espace   Pause     Haut / Bas   Vitesse     C   Caméra    Échap   Retour",
                rate),
            x, h - 49, 14, white, 1, 0, .5);
    } else {
        d.box(x - 213, h - 56, 426, 25, glass);
        const char *hint = a.perth && testing ? (radio.xbox ? "Mesure automatique   /   B pour annuler"
                                                            : "Mesure automatique   /   Échap pour annuler")
                           : a.mode == SPORT && camera != 4
                               ? (radio.dev ? "R2   Freiner     /     L1 + Haut   GPS"
                                            : "Relâche pour freiner     /     B   Retour GPS")
                           : a.perth && a.grounded && !a.started && !autoFly
                               ? (radio.dev ? "L1 + Droite  Site    L1 + Haut  Sport    L1 + Gauche  Lumière"
                                            : "N   Site     B   Sport     L   Lumière     F1   Aide")
                           : a.perth && camera == 4 ? (radio.dev ? "Triangle   Retour     L2   Descendre"
                                                                 : "V   Retour      Maj + Ctrl   Descendre")
                           : a.perth   ? (radio.dev ? "L1 + Triangle   Vue verticale     Carré   Repartir"
                                                    : "V   Vue verticale     C   Caméra     R   Repartir")
                           : testing   ? (radio.xbox  ? "A ou Entrée    Quitter la mesure et piloter"
                                          : radio.dev ? "× ou Entrée    Quitter la mesure et piloter"
                                                      : "Entrée    Quitter la mesure et piloter")
                           : radio.dev ? "Triangle  Caméra     Carré  Repartir     Options  Pause"
                                       : "C  Caméra    O  Photo    R  Repartir    Échap  Pause";
        d.label(radio.labels(hint), x, h - 39, 12.5, white, 0, .35, .5);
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
    d.label(pause     ? "IKAROS   /   EN PAUSE"
            : autoFly ? "DÉMONSTRATION   /   BILAN"
                      : "CARNET DE VOL",
            x, y - 216, 13, gold, 2, 2.6);
    d.label(pause                                ? "Vol en pause"
            : f.drillMiss                        ? "Reprends la ligne"
            : school.finished                    ? "Exercice réussi"
            : f.paris && f.done                  ? "Circuit d’Iéna réussi"
            : f.perth && f.done                  ? "Huit réussi à Perth"
            : f.done                             ? "Atterrissage réussi"
            : f.inWater()                        ? (f.paris   ? "Immersion dans la Seine"
                                                    : f.perth ? "Immersion dans la Swan"
                                                              : "Immersion dans le lac")
            : f.perth && f.grounded && f.started ? "Posé réussi"
            : f.crashed                          ? f.cause
                                                 : "Fin du vol libre",
            x - 2, y - 148, 44, white, 1, -.7);
    d.box(x, y - 117, 790, 1, fade(white, .26));
    std::string keys[] = {"DURÉE", "PARCOURS", "VITESSE MAX.",
                          school.id >= 0 && !school.course() ? "PROGRESSION"
                          : f.paris                          ? "BALISES D’IÉNA"
                          : f.perth                          ? "BALISES DU HUIT"
                          : f.freeFly                        ? "ALT. MAX."
                                                             : "SCORE"};
    std::string values[] = {fmt(f.paris ? "%.2f s" : "%.1f s", f.flying), fmt("%.1f m", f.dist),
                            fmt("%.1f km/h", f.maxSpeed * 3.6),
                            school.id >= 0 && !school.course() ? fmt("%.0f %%", 100 * school.progress())
                            : f.perth   ? fmt("%d / %d", f.beacon, Flight::totalBeacons)
                            : f.freeFly ? fmt("%.1f m", f.maxHeight)
                                        : fmt("%d / 1000", f.score())};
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
            line1 = f.paris ? "Le rayon de vol est de 4 km. Le plafond est à 1 500 m au-dessus de la Seine."
                            : "Le secteur s’étend à 6 km du pont et 1 500 m au-dessus de la Swan.";
            line2 = "Suis le repère H pour retrouver le ponton.";
        } else if (f.inWater())
            line2 = f.paris ? "Vise 2 m au-dessus de la Seine avant de passer sous le pont."
                            : "Vise 2 m au-dessus de la Swan et stabilise-toi avant le virage.";
        else if (f.cause == "Impact urbain")
            line2 = "Vérifie le dégagement des hélices et reste à distance des façades et du feuillage.";
        else if (f.cause == "Atterrissage brutal")
            line2 = "Descends sous 1,65 m/s et freine à moins de 2,25 m/s à l’horizontale.";
        else if (f.cause == "Appui insuffisant" || f.cause == "Attitude instable")
            line2 = "Stabilise le drone à plat et éloigne-toi du bord avant de descendre.";
        else if (f.grounded && f.started) {
            line1 = fmt("%s   /   Contact à %.2f m/s   /   Altitude %.1f m", siteName(f.resting), f.landing,
                        f.a.p.y);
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
        line2 += radio.xbox ? " X pour réessayer." : " R pour réessayer.";
    }
    if (!pause && school.finished) {
        line1 = std::string("Exercice validé  /  ") + lessons[school.id].name;
        line2 = school.id < 9 ? std::string("Prochaine étape, ") + lessons[school.id + 1].name
                              : "Les dix exercices sont disponibles pour affiner ton pilotage.";
    }
    if (!pause && school.finished && school.focus >= 0) {
        line1 = fmt("Cercle %d   /   écart %.2f m   /   cible %.2f m", school.focus + 1,
                    sqrt(max(0., 1 - f.accuracy)) * (hoop - tube - hull), school.tolerance);
        line2 = "Passage maîtrisé. Essaie maintenant le parcours complet.";
    }
    if (!pause && school.soft && school.finished)
        line1 = fmt("Posé de précision   /   %.2f m/s", f.landing);
    d.label(line1, x, y + 40, 19, white, 1);
    d.label(line2, x, y + 77, 16, dim);
    if (!pause && saved)
        d.label("Télémétrie CSV et bilan JSON enregistrés dans runs/", x, y + 119, 13, aqua, 2);
    d.key(pause ? (radio.xbox ? "A" : "ENTRÉE") : (radio.xbox ? "X" : "R"), pause ? "Reprendre" : "Repartir",
          x, y + 201);
    if (log.frames.size() > 1)
        d.key(radio.xbox ? "Affichage" : "P", "Revoir le vol", x + 212, y + 201);
    d.key(radio.xbox && pause ? "X" : "B", "Menu principal", x + 404, y + 201);
    if (log.frames.size() > 1)
        d.key(radio.dev ? radio.labels("L1") : "J", "Blackbox", x + 605, y + 201);
    if (!pause && recoverable())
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
        d.label(lessons[i].name, x + 58, k, 16, selected ? dark : white, selected, 0);
        if (school.best[i])
            d.circle({x + 387, k - 5}, 5, selected ? dark : aqua);
    }
    float a = x + 468;
    auto &m = lessons[subject];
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
    const char *tip = radio.xbox && subject == 0 ? "Monte avec le stick gauche et descends avec LT."
                      : radio.xbox && subject == 9
                          ? "Maintiens LB, avance avec le stick droit et garde le cap."
                          : m.tip;
    paragraph(radio.labels(tip), y + 70, dim);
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
    d.label(lessons[school.id].name, x, 55, 16, white, 1, .3, .5);
    d.box(x - 157, 65, 314, 3, fade(dim, .47));
    d.box(x - 157, 65, 314 * school.progress(), 3, aqua);
    std::string action = school.action();
    if (!school.points.empty()) {
        V to = school.target() - a.a.p;
        if (abs(to.y) > 1.45)
            action += fmt("    /    %s de %.1f m", to.y > 0 ? "Monte" : "Descends", abs(to.y));
        else
            action += fmt("    /    %.1f m", horiz(to));
    }
    if (a.grounded)
        action = radio.dev ? "Décolle avec le stick gauche" : "Décolle avec Espace";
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
