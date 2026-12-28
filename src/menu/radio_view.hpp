#pragma once
#include "canvas.hpp"
#include "model.hpp"

namespace ik::menu {
// Physical stick coordinates stay fixed while switching radio layouts. The
// labels describe the commands the selected layout will send to the drone.
inline void drawRadioStick(Canvas &c, const RadioSetup &r, int side, float cx, float cy) {
    constexpr float radius = 85;
    const int first = side * 2;
    const int target = r.step > 0 ? (r.step - 1) / 2 : -1;
    const bool guide = r.step == 0 || target == first || target == first + 1;
    const bool live = r.available() && r.mapped && r.liveInput() && r.step < 0;
    c.label(side ? tr("MANCHE DROIT", "RIGHT STICK") : tr("MANCHE GAUCHE", "LEFT STICK"), cx, cy - 116, 15,
            guide ? amber : text, Mono, .5f, 1.4f);
    c.box({cx - 100, cy - 100, 200, 200}, guide ? amber : text, guide ? .55f : .14f, 16);
    c.box({cx - 98, cy - 98, 196, 196}, ink, 1, 14);
    for (int i = -2; i <= 2; ++i) {
        const float p = radius * i / 2;
        const float weight = i ? .12f : .38f;
        c.box({cx - radius, cy + p, 2 * radius, 1.5f}, muted, weight);
        c.box({cx + p, cy - radius, 1.5f, 2 * radius}, muted, weight);
    }
    if (r.step >= 0) {
        // Odd steps request right/up. Even steps request the opposite stop.
        // A non-centering throttle stays down through the horizontal movements.
        const float rest = r.lowThrottle && rc::slot(r.layout, first + 1) == 1 ? radius : 0;
        const float d = r.step % 2 ? radius : -radius;
        const float dx = target == first ? d : 0, dy = target == first + 1 ? -d : rest;
        if (guide)
            c.line(cx, cy + (dx ? rest : 0), cx + dx, cy + dy, 3, amber);
        c.box({cx + dx - 10, cy + dy - 10, 20, 20}, guide ? amber : quiet, 1, 10);
        c.box({cx + dx - 6, cy + dy - 6, 12, 12}, ink, 1, 6);
    } else if (live) {
        const float x = cx + radius * std::clamp(float(r.raw[first]), -1.f, 1.f);
        const float y = cy + radius * std::clamp(float(r.raw[first + 1]), -1.f, 1.f);
        c.line(cx, cy, x, y, 2, mint);
        c.box({x - 13, y - 13, 26, 26}, mint, .25f, 13);
        c.box({x - 8, y - 8, 16, 16}, mint, 1, 8);
    }
    for (int i : {first, first + 1}) {
        const float y = cy + 131 + (i % 2) * 28;
        const Color tone = target == i ? amber : live ? mint : muted;
        c.label(i % 2 ? "Y" : "X", cx - 106, y, 16, tone, Mono);
        c.label(r.label(i), cx - 84, y, 16, text, Bold);
        if (live && r.axis(i))
            c.label(std::string(r.inverted(i) ? "−A" : "A") + std::to_string(r.axis(i)), cx + 31, y, 14,
                    muted, Mono, 1);
        const int percent = int(std::round(r.raw[i] * (i % 2 ? -100 : 100)));
        const auto value = live ? (percent > 0 ? "+" : "") + std::to_string(percent) + "%" : "—";
        c.label(value, cx + 106, y, 16, tone, Mono, 1);
    }
}

// Display the physical input level, never the state of a running flight.
inline void drawSwitchMonitor(Canvas &c, const RadioSetup &r, float x, float y, float w) {
    c.label(tr("TEST DES ENTRÉES", "INPUT MONITOR"), x, y + 93, 15, mint, Mono, 0, 1.4f);
    c.label(tr("Sans effet sur le vol", "No flight actions"), x + w, y + 93, 15, muted, Regular, 1);
    const char *hints[]{tr("Au sol, manches au repos", "On the ground, sticks at rest"),
                        tr("GPS, Altitude, Angle, Acro, Sport", "GPS, Altitude, Angle, Acro, Sport"),
                        tr("Retour au point de départ", "Return to the launch site")};
    for (int i = 0; i < 3; ++i) {
        const float mid = y + 157 + 94 * i;
        const bool watching = r.listening == i, on = r.pressed(i), bound = r.bound(i);
        const auto tone = watching ? amber : on ? mint : bound ? muted : quiet;
        c.box({x, mid - 40, w, 80}, tone, watching || on ? .13f : .07f, 8);
        c.box({x + 16, mid - 5, 10, 10}, tone, 1, 5);
        c.label(switchName(i), x + 42, mid - 4, 18, text, Bold);
        c.label(hints[i], x + 42, mid + 21, 15, muted, Regular, 0, 0, w - 178);
        const auto status = watching ? tr("ÉCOUTE", "LISTENING")
                            : !bound ? tr("LIBRE", "UNBOUND")
                            : on     ? tr("ACTIF", "ACTIVE")
                                     : tr("REPOS", "IDLE");
        c.label(status, x + w - 16, mid + 6, 15, tone, Mono, 1, .9f);
    }
}

inline void drawRadioPanel(Canvas &c, const RadioSetup &r, Rect b, bool switches) {
    const float x = b.x + 23, y = b.y, w = b.w - 46;
    const bool learning = r.step >= 0;
    const Color tone = r.missing || !r.active || learning || r.listening >= 0 ? amber : mint;
    c.box({b.x, y, b.w, 402}, ink, .91f, 9);
    const bool selected = r.index >= 0 && r.index < int(r.list.size());
    std::string name = r.missing ? tr("Radio déconnectée", "Radio disconnected")
                                 : tr("Manettes et joysticks", "Gamepads and joysticks");
    if (selected) {
        const auto &device = r.list[r.index];
        char compact[49]{};
        SDL_utf8strlcpy(compact, device.name.c_str(), sizeof(compact));
        name = compact;
        if (name.size() < device.name.size())
            name += "…";
    } else if (!r.missing)
        name += "   ·   " + std::to_string(r.list.size());
    auto link = r.connection();
    if (selected) {
        const auto &device = r.list[r.index];
        link += (link.empty() ? "" : "   ·   ") + std::to_string(device.axes) + " axes   ·   " +
                std::to_string(device.buttons) +
                (device.buttons == 1 ? tr(" bouton", " button") : tr(" boutons", " buttons"));
    }
    c.label(name, x, y + (link.empty() ? 39 : 25), 19, text, Bold, 0, 0, w - 105);
    if (!link.empty())
        c.label(link, x, y + 48, 15, muted, Regular, 0, 0, w - 105);
    c.label("MODE " + std::to_string(r.layout), x + w, y + 39, 16, mint, Mono, 1, 1.2f);
    c.rule(x, y + 59, w);
    if (switches)
        drawSwitchMonitor(c, r, x, y, w);
    else
        for (int side : {0, 1})
            drawRadioStick(c, r, side, x + w * (.25f + side * .5f), y + 215);

    c.box({b.x, y + 418, b.w, b.h - 418}, ink, .93f, 9);
    if (learning) {
        c.label(tr("ÉTALONNAGE   ", "CALIBRATION   ") + std::to_string(r.step + 1) + " / 9", x, y + 451, 15,
                amber, Mono, 0, 1);
        const float gap = 5, size = (w - 229) / 9;
        for (int i = 0; i < 9; ++i)
            c.box({x + w - (9 - i) * size + gap, y + 442, size - gap, 6}, i == r.step ? amber : mint,
                  i > r.step ? .2f : 1.f, 3);
        c.label(r.prompt(), x, y + 491, 21, text, Bold, 0, 0, w);
        c.label(r.message(), x, y + 521, 16, amber, Regular, 0, 0, w);
        if (r.step == 0)
            return;
        const float amount = std::clamp(float(r.motion()), 0.f, 1.f);
        c.label(tr("Mouvement", "Movement"), x, y + 551, 14, muted, Regular);
        c.box({x + 95, y + 543, w - 158, 5}, text, .18f, 2);
        c.box({x + 95, y + 543, (w - 158) * amount, 5}, mint, 1, 2);
        c.label(std::to_string(int(std::round(amount * 100))) + "%", x + w, y + 551, 15, mint, Mono, 1);
        return;
    }
    const char *status = r.listening >= 0 ? tr("AFFECTATION EN COURS", "ASSIGNING SWITCH")
                         : r.missing || (selected && !r.available()) ? tr("INDISPONIBLE", "UNAVAILABLE")
                         : !r.active                                 ? tr("NON ENREGISTRÉ", "UNSAVED")
                         : selected && r.automaticRCN ? tr("RC-N • SÉLECTION AUTO", "RC-N • AUTO SELECT")
                         : selected ? tr("PROFIL ENREGISTRÉ", "SAVED PROFILE")
                                    : tr("SÉLECTION AUTOMATIQUE", "AUTO SELECT");
    c.box({x, y + 444, 8, 8}, tone, 1, 4);
    c.label(status, x + 20, y + 453, 15, tone, Mono, 0, 1.2f);
    c.label(r.message(), x, y + 494, 18, text, Bold, 0, 0, w);
    if (switches) {
        const auto hint = r.listening >= 0 ? tr("Les quatre axes de pilotage restent réservés aux manches.",
                                                "The four flight axes are reserved for the sticks.")
                                           : tr("Chaque activation déclenche une seule commande.",
                                                "Each activation triggers one command.");
        c.label(hint, x, y + 536, 16, muted, Regular, 0, 0, w);
        return;
    }
    const char *hint = r.missing || (selected && !r.available())
                           ? tr("Rebranche ta radio ou repasse en mode Auto.",
                                "Reconnect your radio or switch back to Auto.")
                       : r.list.empty() ? tr("Pour une DJI, ouvre Diagnostic USB.",
                                             "For a DJI controller, open USB diagnostics.")
                       : !selected ? tr("Choisis un périphérique avec les flèches pour régler les manches.",
                                        "Use the device arrows to select and configure a controller.")
                       : !r.mapped ? tr("L’assistant identifie les quatre axes et leur sens.",
                                        "The wizard detects all four axes and their direction.")
                                   : tr("X horizontal   ·   Y vertical   ·   −A indique un axe inversé",
                                        "X horizontal   ·   Y vertical   ·   −A means an inverted axis");
    c.label(hint, x, y + 536, 16, muted, Regular, 0, 0, w);
}
} // namespace ik::menu
