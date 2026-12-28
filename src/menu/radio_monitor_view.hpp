#pragma once
#include "canvas.hpp"
#include "radio_monitor.hpp"
#include "usb_access.hpp"

namespace ik::menu {
struct RadioStatus {
    const char *label, *hint;
};
inline RadioStatus radioStatus(rcn3::State s) {
    using enum rcn3::State;
    switch (s) {
    case Disabled:
        return {tr("Recherche désactivée", "Detection off"),
                tr("Active les RC-N dans le menu à gauche.", "Enable RC-N in the menu on the left.")};
    case Searching:
        return {tr("Recherche en cours", "Searching"),
                tr("Garde la radio allumée pendant la détection.", "Keep the controller on during detection.")};
    case Absent:
        return {tr("Radio introuvable", "No RC-N found"),
                tr("Allume la radio et vérifie le câble USB de données.", "Power on and check the USB data cable.")};
    case Permission:
        return {tr("Accès USB refusé", "USB access denied"),
                tr("Ouvre « Accès USB des RC-N » à gauche.", "Open RC-N USB access on the left.")};
    case Busy:
        return {tr("Port USB occupé", "USB port busy"),
                tr("Ferme toute autre application qui utilise la radio.", "Close other apps using the controller.")};
    case Ambiguous:
        return {tr("Plusieurs radios détectées", "Multiple controllers detected"),
                tr("Garde une seule RC-N branchée.", "Leave only one RC-N connected.")};
    case NoReply:
        if (rcn3::model() != rcn3::Model::Auto)
            return {tr("Aucune réponse exploitable", "No usable response"),
                    tr("Rebranche la radio avec un câble de données.",
                       "Reconnect the controller with a data cable.")};
        return {tr("Aucune réponse exploitable", "No usable response"),
                tr("Sur RC-N2, choisis le modèle au lieu du mode Auto.",
                   "For RC-N2, select the model instead of Auto.")};
    case Lost:
        return {tr("Signal perdu", "Signal lost"),
                tr("Vérifie le câble et l’alimentation de la radio.", "Check the cable and controller power.")};
    case Live:
        return {tr("Flux reçu", "Receiving data"),
                tr("Sélectionne la radio dans Périphérique avant de voler.",
                   "Select the controller under Device before flying.")};
    }
    return {};
}

inline RadioStatus usbStatus(UsbAccess::State state, rcn3::State radio) {
    using enum UsbAccess::State;
    switch (state) {
    case Idle:
    case Checking:
        return {tr("Vérification de la règle…", "Checking the rule…"),
                tr("Aucune modification en cours.", "No changes are being made.")};
    case Ready:
        return {tr("Règle absente", "No rule installed"),
                radio == rcn3::State::Live
                    ? tr("La radio fonctionne déjà pour cette session.", "The controller already works in this session.")
                    : tr("Choisis « Installer la règle USB » pour continuer.", "Select Install USB rule to continue.")};
    case Installing:
        return {tr("Autorisation en attente", "Waiting for authorization"),
                tr("Confirme ou annule dans la fenêtre système.", "Confirm or cancel in the system dialog.")};
    case Installed:
        if (radio == rcn3::State::Live)
            return {tr("Accès actif", "Access active"),
                    tr("Règle installée et données reçues.", "Rule installed and input received.")};
        return {tr("Règle installée", "Rule installed"),
                radio == rcn3::State::Disabled
                    ? tr("Rebranche la radio, puis active les RC-N.", "Reconnect the controller, then enable RC-N.")
                    : tr("Débranche puis rebranche la RC-N.", "Unplug and reconnect the RC-N.")};
    case Conflict:
        return {tr("Règle différente détectée", "Different rule found"),
                tr("Le fichier existant est conservé. Contacte l’administrateur.",
                   "The existing file is unchanged. Contact your administrator.")};
    case Invalid:
        return {tr("Fichier de règle modifié", "Modified rule file"),
                tr("Rétablis le fichier d’origine avant de réessayer.", "Restore the original rule file and retry.")};
    case Unavailable:
        return {tr("Outil système manquant", "Missing system tool"),
                tr("Vérifie Polkit, udevadm et GNU install.", "Check Polkit, udevadm and GNU install.")};
    case Cancelled:
        return {tr("Autorisation annulée", "Authorization cancelled"),
                tr("Tu peux réessayer ou revenir au diagnostic.", "Try again or return to diagnostics.")};
    case Denied:
        return {tr("Autorisation non obtenue", "Authorization unavailable"),
                tr("Vérifie l’agent Polkit de ta session.", "Check your session’s Polkit agent.")};
    case Failed:
        return {tr("Vérification impossible", "Could not verify the rule"),
                tr("Vérifie les fichiers du jeu et les outils Linux.", "Check the game files and Linux tools.")};
    }
    return {};
}

inline void drawUsbAccess(Canvas &c, Rect b, const UsbAccess &usb, rcn3::State radio) {
    const auto x = b.x + 23, y = b.y, w = b.w - 46;
    c.box({b.x, y, b.w, 402}, ink, .91f, 9);
    c.label(tr("Accès après reconnexion", "Access after reconnecting"), x, y + 40, 22, text, Bold, 0, 0, w);
    c.rule(x, y + 61, w);
    c.label("DJI RC-N1   /   RC-N2   /   RC-N3", x, y + 103, 16, mint, Mono);
    c.label(tr("Accès réservé à la session locale active", "Only the active local session gets access"),
            x, y + 141, 19, text, Bold, 0, 0, w);
    c.label(tr("La règle autorise la lecture et l’écriture sur les ports",
               "The rule grants read and write access to compatible"), x, y + 173, 16, muted, Regular, 0, 0, w);
    c.label(tr("série des RC-N compatibles à chaque branchement.",
               "RC-N serial ports whenever you connect the controller."), x, y + 198, 16, muted, Regular, 0, 0, w);
    c.rule(x, y + 225, w);
    c.label("LINUX   /   POLKIT", x, y + 262, 16, mint, Mono);
    c.label(tr("Linux demande ton accord pour installer la règle.",
               "Linux asks for permission to install the rule."), x, y + 299, 17, text, Bold, 0, 0, w);
    c.label(tr("IKAROS reste lancé avec ton compte.", "IKAROS keeps running as your user."),
            x, y + 329, 16, muted, Regular, 0, 0, w);
    c.label("/etc/udev/rules.d/70-ikaros-rc-n3.rules", x, y + 370, 15, muted, Mono, 0, 0, w);
    const auto status = usbStatus(usb.state, radio);
    const auto tone = usb.state == UsbAccess::State::Installed ? mint
                      : usb.busy() || usb.state == UsbAccess::State::Ready ? muted : amber;
    c.box({b.x, y + 417, b.w, 155}, ink, .91f, 9);
    c.box({x, y + 443, 8, 8}, tone, 1, 4);
    c.label(tr("ÉTAT DE L’ACCÈS", "ACCESS STATUS"), x + 20, y + 453, 15, tone, Mono, 0, 1.2f);
    c.label(status.label, x, y + 492, 21, text, Bold, 0, 0, w);
    c.label(status.hint, x, y + 536, 16, muted, Regular, 0, 0, w);
}

inline void drawRadioMonitor(Canvas &c, const RadioMonitor &p, Rect b, rcn3::State state,
                             UsbAccess::State access) {
    const float x = b.x + 23, y = b.y, w = b.w - 46;
    c.box({b.x, y, b.w, 402}, ink, .91f, 9);
    if (p.index < 0) {
        c.label(tr("Connexion USB", "USB connection"), x, y + 40, 22, text, Bold);
        c.rule(x, y + 61, w);
        c.label("DJI RC-N1   /   RC-N2   /   RC-N3", x, y + 104, 16, mint, Mono);
        c.label(tr("Branche la radio puis allume-la.", "Connect the controller, then switch it on."),
                x, y + 143, 19, text, Bold, 0, 0, w);
        c.label(tr("Utilise un câble de données. Laisse le drone éteint.",
                   "Use a data cable. Leave the drone off."), x, y + 176, 16, muted, Regular, 0, 0, w);
        c.rule(x, y + 207, w);
        c.label("DJI FPV 2   /   FPV 3   /   HID", x, y + 250, 16, mint, Mono);
        c.label(tr("La détection des joysticks est automatique.", "Joysticks are detected automatically."),
                x, y + 289, 19, text, Bold, 0, 0, w);
        c.label(tr("Aucune activation RC-N nécessaire.", "No need to enable RC-N."),
                x, y + 322, 16, muted, Regular, 0, 0, w);
        c.label(tr("En attente d’un périphérique à quatre axes…", "Waiting for a four-axis device…"),
                x, y + 374, 16, muted, Regular, 0, 0, w);
    } else {
        const auto count = std::to_string(p.axes.size()) + " axes   ·   " +
                           std::to_string(p.buttons.size()) +
                           tr(p.buttons.size() <= 1 ? " bouton" : " boutons",
                              p.buttons.size() == 1 ? " button" : " buttons");
        c.label(p.name, x, y + 30, 20, text, Bold, 0, 0, w - 147);
        c.label(count, x, y + 54, 15, muted, Regular);
        c.label(p.serial ? "USB / DUML" : "SDL", x + w, y + 35, 16, mint, Mono, 1, 1);
        c.rule(x, y + 68, w);
        const char *names[]{tr("Gauche X", "Left X"), tr("Gauche Y", "Left Y"),
                            tr("Droit X", "Right X"), tr("Droit Y", "Right Y"),
                            tr("Molette", "Dial"), tr("Sélecteur", "Switch")};
        for (int i = 0; i < p.axesPerPage; ++i) {
            const int j = p.page * p.axesPerPage + i;
            if (j >= int(p.axes.size()))
                break;
            const auto &a = p.axes[j];
            const float mid = y + 95 + i * 36;
            const float left = x + 114, half = (w - 190) / 2, center = left + half;
            const auto label = p.serial ? names[j] : tr("Axe ", "Axis ") + std::to_string(j + 1);
            c.label(label, x, mid + 6, 16, text, Regular, 0, 0, 108);
            c.box({left, mid - 3, 2 * half, 6}, muted, .18f, 3);
            c.box({center + half * a.low / 100, mid - 3, half * (a.high - a.low) / 100, 6}, mint, .57f, 3);
            for (float tick : {-1.f, -.5f, 0.f, .5f, 1.f})
                c.box({center + tick * half, mid - 7, 1.5f, 14}, muted, tick ? .35f : .8f);
            const float v = half * a.value / 100;
            c.box({center + std::min(v, 0.f), mid - 3, std::abs(v), 6}, mint, 1, 3);
            c.box({center + v - 5, mid - 5, 10, 10}, mint, 1, 5);
            const auto value = (a.value > 0 ? "+" : "") + std::to_string(a.value) + "%";
            c.label(value, x + w, mid + 6, 16, a.value ? mint : muted, Mono, 1);
        }
        c.rule(x, y + 302, w);
        const auto seen = std::count_if(p.buttons.begin(), p.buttons.end(), [](auto &v) { return v.seen; });
        const auto caption = p.buttons.empty() ? tr("Aucun bouton transmis", "No button data") :
            tr("Boutons testés   ", "Buttons tested   ") + std::to_string(seen) + " / " +
            std::to_string(p.buttons.size());
        c.label(caption, x, y + 331, 15, muted, Regular);
        const int start = p.page * p.buttonsPerPage;
        const int n = std::min(p.buttonsPerPage, int(p.buttons.size()) - start);
        const char *keys[]{tr("Déclencheur", "Shutter"), tr("Photo / vidéo", "Photo / video"), "RTH", "Fn"};
        for (int i = 0; i < n; ++i) {
            const auto &button = p.buttons[start + i];
            const auto label = p.serial ? keys[i] : "B" + std::to_string(start + i + 1);
            const float dx = (w + 7) / n;
            c.box({x + i * dx, y + 346, dx - 7, 34}, button.seen ? mint : text,
                  button.held ? 1.f : button.seen ? .16f : .07f, 5);
            if (button.seen && !button.held)
                c.box({x + i * dx + 6, y + 350, 5, 5}, mint, 1, 2.5f);
            c.label(label, x + i * dx + (dx - 7) / 2, y + 368, 15,
                    button.held ? ink : button.seen ? mint : muted, Bold, .5f, 0, dx - 15);
        }
    }

    if (state == rcn3::State::Disabled && p.index >= 0 && !p.serial) {
        c.box({b.x, y + 417, b.w, 155}, ink, .91f, 9);
        c.box({x, y + 443, 8, 8}, mint, 1, 4);
        c.label("SDL", x + 20, y + 453, 15, mint, Mono, 0, 1.2f);
        c.label(tr("Joystick détecté", "Joystick detected"), x, y + 492, 21, text, Bold, 0, 0, w);
        c.label(tr("Bouge les manches et presse les boutons un par un.",
                   "Move both sticks and press each button in turn."), x, y + 536, 16, muted, Regular, 0, 0, w);
        return;
    }
    auto status = radioStatus(state);
    if (p.serial && p.buttons.empty() && state == rcn3::State::Live)
        status = {tr("Flux partiel", "Partial input"),
                  tr("5 axes reçus. Sélecteur et boutons indisponibles.",
                     "5 axes received. No switch or button data.")};
    const bool permission = state == rcn3::State::Permission;
    if (permission && access == UsbAccess::State::Installed)
        status = {tr("Règle installée", "Rule installed"),
                  tr("Débranche puis rebranche la RC-N.", "Unplug and reconnect the RC-N.")};
    const auto tone = state == rcn3::State::Live ? mint : state == rcn3::State::Disabled ? muted : amber;
    c.box({b.x, y + 417, b.w, 155}, ink, .91f, 9);
    c.box({x, y + 443, 8, 8}, tone, 1, 4);
    c.label("DJI RC-N", x + 20, y + 453, 15, tone, Mono, 0, 1.2f);
    c.label(status.label, x, y + 492, 21, text, Bold, 0, 0, w);
    c.label(status.hint, x, y + 536, 16, permission ? amber : muted, Regular, 0, 0, w);
}
} // namespace ik::menu
