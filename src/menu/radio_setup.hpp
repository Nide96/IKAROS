#pragma once
#include "i18n.hpp"
#include "rc_profile.hpp"
#include "rcn3/bridge.hpp"
#include <memory>

namespace ik::menu {
// Only alive while the Radio tab is open. No reads at Model construction (before
// SDL_Init), and no files written until the pilot explicitly saves a draft.
struct RadioSetup {
    std::vector<rc::Device> list;
    int index = -1, layout = 2, dead = 5, step = -1, listening = -1;
    bool active = true, missing = false, mapped = false, lowThrottle = false;
    rc::Values raw{};

    bool automaticRCN = false;
    bool liveInput() const { return live; }
    bool available() const { return js && SDL_JoystickConnected(js.get()); }
    bool editing() const {
        return listening >= 0 || step >= 0 ||
               (!active && !missing && !invalidProfile && (index < 0 || available()));
    }
    std::string connection() const {
        if (rcn3::ours(js.get()))
            return "USB / DUML";
        if (index >= 0)
            return rc::linkName(list[index].link);
        if (!missing)
            for (const auto &device : list)
                if (device.gamepad)
                    return rc::linkName(device.link);
        return {};
    }
    bool bound(int i) const { return mapped && profile.switches[i].assigned(); }
    bool pressed(int i) const { return bound(i) && available() && levels[i]; }
    std::string bindingLabel(int i) const {
        if (!bound(i))
            return tr("Libre", "Unbound");
        const auto &b = profile.switches[i];
        auto channel = std::to_string(b.channel + 1);
        if (b.source == rc::Source::Button)
            return tr("Bouton ", "Button ") + channel;
        return tr("Axe ", "Axis ") + channel + (b.source == rc::Source::AxisHigh ? " +" : " −");
    }
    void listen(int i) {
        if (!editable() || !mapped || i < 0 || i >= 3)
            return;
        listening = i;
        notice = Notice::None;
        // A button used to enter this screen must be released before learning.
        buttons.resize(list[index].buttons);
        for (int c = 0; c < int(buttons.size()); ++c)
            buttons[c] = SDL_GetJoystickButton(js.get(), c);
        neutral.resize(list[index].axes);
        for (int c = 0; c < int(neutral.size()); ++c)
            neutral[c] = read(c);
    }
    bool captureButton(const SDL_JoyButtonEvent &e) {
        if (listening < 0 || !available() || e.which != list[index].id || e.button >= buttons.size())
            return false;
        const bool down = e.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN;
        const bool rising = down && !buttons[e.button];
        buttons[e.button] = down;
        return rising && assign({rc::Source::Button, e.button});
    }
    // SDL can emit a gamepad event for the same physical channel. Do not let
    // it navigate the launcher in the middle of assigning or testing a switch.
    bool consumes(SDL_Gamepad *pad, SDL_GamepadButton button) const {
        if (!pad || !available() || SDL_GetGamepadID(pad) != list[index].id)
            return false;
        return listening >= 0 || rc::reservesButton(pad, button, profile);
    }
    void clearSwitch(int i) {
        if (editable() && bound(i)) {
            profile.switches[i] = {};
            levels[i] = false;
            dirty();
        }
    }
    const char *label(int i) const {
        const char *names[]{tr("Lacet", "Yaw"), tr("Gaz", "Throttle"), tr("Roulis", "Roll"),
                            tr("Tangage", "Pitch")};
        return names[rc::slot(layout, i)];
    }
    int axis(int i) const { return mapped ? profile.axis[i].channel + 1 : 0; }
    bool inverted(int i) const { return mapped && profile.axis[i].plus < profile.axis[i].minus; }
    std::string prompt() const {
        if (step < 0)
            return {};
        if (step == 0)
            return lowThrottle ? tr("Gaz en bas, autres axes au centre", "Throttle down, other axes centered")
                               : tr("Centre les deux manches", "Center both sticks");
        const char *directions[]{tr("Manche gauche vers la droite", "Left stick all the way right"),
                                 tr("Manche gauche vers la gauche", "Left stick all the way left"),
                                 tr("Manche gauche vers le haut", "Left stick all the way up"),
                                 tr("Manche gauche vers le bas", "Left stick all the way down"),
                                 tr("Manche droit vers la droite", "Right stick all the way right"),
                                 tr("Manche droit vers la gauche", "Right stick all the way left"),
                                 tr("Manche droit vers le haut", "Right stick all the way up"),
                                 tr("Manche droit vers le bas", "Right stick all the way down")};
        return directions[step - 1];
    }
    std::string message() const {
        if (missing && automaticRCN)
            return tr("En attente de la RC-N.", "Waiting for RC-N.");
        if (missing)
            return tr("La radio enregistrée est absente.", "Saved controller unavailable.");
        if (index >= 0 && list[index].ambiguous)
            return tr("Deux radios identiques. Débranche l’une d’elles.", "Identical devices. Unplug one.");
        if (index >= 0 && !available())
            return tr("Radio indisponible. Rebranche-la.", "Controller unavailable. Reconnect it.");
        switch (notice) {
        case Notice::Small:
            return tr("Mouvement trop faible. Va jusqu’en butée.", "Too little movement. Use full travel.");
        case Notice::Diagonal:
            return tr("Bouge un seul axe à la fois.", "Move just one axis at a time.");
        case Notice::Duplicate:
            return tr("Axe déjà utilisé. Replace les autres au repos.",
                      "Axis already used. Release the others.");
        case Notice::Opposite:
            return tr("Vérifie la butée opposée et le repos des gaz.",
                      "Check opposite stop and throttle rest.");
        case Notice::Write:
            return tr("Impossible d’enregistrer dans local/.", "Could not save to local/.");
        case Notice::Used:
            return tr("Entrée déjà affectée. Choisis-en une autre.", "Input already used. Pick another.");
        case Notice::Reserved:
            return tr("Libère d’abord cet axe dans Interrupteurs.", "Clear this axis under Switches first.");
        case Notice::Multiple:
            return tr("Actionne un seul interrupteur à la fois.", "Move only one switch at a time.");
        case Notice::None:
            break;
        }
        if (listening >= 0)
            return tr("Appuie sur un bouton ou bascule un interrupteur.", "Press a button or flip a switch.");
        if (step >= 0)
            return step ? tr("Maintiens la butée, puis valide.", "Hold at full travel, then confirm.")
                        : tr("Garde cette position, puis valide.", "Hold this position, then confirm.");
        if (index < 0 && std::any_of(list.begin(), list.end(), [](const auto &d) {
                return rcn3::ours(SDL_GetJoystickFromID(d.id));
            }))
            return tr("Sélectionne la RC-N dans Périphérique.", "Select RC-N under Device.");
        if (index < 0)
            return list.empty()
                       ? tr("Connecte une radio à quatre axes.", "Connect a four-axis controller.")
                       : tr("Clavier et manettes avec réglages d’origine.", "Keyboard and default gamepads.");
        if (invalidProfile)
            return tr("Profil illisible. Recommence l’étalonnage.", "Invalid profile. Calibrate again.");
        if (!mapped)
            return tr("Étalonne les deux manches avant de jouer.", "Calibrate both sticks before flying.");
        if (!live)
            return tr("Bouge les deux manches pour les activer.", "Move both sticks to activate them.");
        if (!active)
            return tr("Vérifie les mouvements, puis enregistre.", "Check stick movement, then save.");
        if (rcn3::ours(js.get()) && !lowThrottle && layout == 2 && !bound(0))
            return tr("Centre les manches, puis pousse le gauche vers le haut.",
                      "Center both sticks, then push the left stick up.");
        return lowThrottle ? tr("Au départ, baisse les gaz et centre les autres axes.",
                                "Start at low throttle, other axes centered.")
                           : tr("Au départ, centre les deux manches.", "Center both sticks before starting.");
    }
    double motion() const {
        if (step <= 0 || !available())
            return 0.;
        const int i = (step - 1) / 2;
        if (step % 2 == 0) {
            const int c = learning[i].channel;
            return std::abs(read(c) - first) / 65535.;
        }
        int delta = 0;
        for (int c = 0; c < int(neutral.size()); ++c)
            delta = std::max(delta, std::abs(read(c) - neutral[c]));
        return std::min(1., delta / (isThrottle(i) ? 65535. : 32767.));
    }
    bool tick() {
        auto ids = rc::ids();
        bool changed = false;
        const bool enabled = rcn3::Bridge::requested();
        if (!initialized || ids != known || serialEnabled != enabled) {
            serialEnabled = enabled;
            const auto previous = index >= 0 ? list[index].id : 0;
            const bool follow = !initialized || missing || (index < 0 && active);
            const auto choice = follow ? rc::flightChoice() : index < 0 ? "" : list[index].key;
            initialized = true;
            known = std::move(ids);
            list = rc::devices(known);
            int next = find(rc::resolve(choice, list));
            // A second controller must not reset an unrelated calibration in progress.
            if (next >= 0 && previous == list[next].id && available() && !list[next].ambiguous)
                index = next;
            else if (previous && next < 0)
                restore();
            else
                open(next, next < 0 && !choice.empty());
            changed = true;
        }
        if (!available())
            return changed;
        const auto link = rc::connection(js.get());
        changed |= link != list[index].link;
        list[index].link = link;
        if (listening >= 0)
            changed |= detectSwitch();
        for (size_t i = 0; i < levels.size(); ++i) {
            const bool now = profile.switches[i].pressed(js.get(), levels[i]);
            changed |= levels[i] != now;
            levels[i] = now;
        }
        const double activity = motion();
        changed |= std::abs(activity - lastMotion) > .005;
        lastMotion = activity;
        if (mapped && step < 0) {
            rc::Values canonical{};
            bool nowLive = rc::sample(js.get(), profile, canonical);
            const auto values = rc::physical(layout, canonical);
            changed |= nowLive != live;
            live = nowLive;
            for (int i = 0; i < 4; ++i)
                changed |= std::lround(100 * values[i]) != std::lround(100 * raw[i]);
            raw = values;
        }
        return changed;
    }
    void leave() { *this = RadioSetup{}; }
    void cycle(int d) {
        if (step >= 0 || listening >= 0)
            return;
        const int count = int(list.size()) + 1;
        open(missing ? -1 : (index + 1 + (d < 0 ? -1 : 1) + count) % count - 1);
    }
    void changeLayout(int d) {
        if (editable()) {
            const int next = (layout - 1 + (d < 0 ? 3 : 1)) % 4 + 1;
            // Moving a bottom-resting throttle to the other stick changes its neutral.
            if (lowThrottle && rc::slot(layout, 1) != rc::slot(next, 1))
                mapped = false;
            layout = profile.layout = next;
            dirty();
        }
    }
    void toggleThrottle() {
        if (editable()) {
            lowThrottle = profile.lowThrottle = !lowThrottle;
            mapped = false;
            dirty();
        }
    }
    void changeDead(int d) {
        if (editable()) {
            dead = std::clamp(dead + d, 1, 30);
            profile.dead = dead / 100.;
            dirty();
        }
    }
    void cancel() {
        if (listening >= 0) {
            listening = -1;
            notice = Notice::None;
        } else if (step < 0)
            restore();
        else {
            step = -1;
            notice = Notice::None;
            tick();
        }
    }
    void advance() {
        if (!available() || listening >= 0)
            return;
        notice = Notice::None;
        if (step == -1) {
            learning = {};
            step = 0;
            return;
        }
        if (step == 0) {
            neutral.resize(list[index].axes);
            for (int c = 0; c < int(neutral.size()); ++c)
                neutral[c] = read(c);
            ++step;
            return;
        }
        const int i = (step - 1) / 2;
        auto &a = learning[i];
        if (step % 2) {
            int best = 0, second = 0, channel = -1;
            for (int c = 0; c < int(neutral.size()); ++c) {
                int delta = std::abs(read(c) - neutral[c]);
                if (delta > best) {
                    second = best;
                    best = delta;
                    channel = c;
                } else
                    second = std::max(second, delta);
            }
            if (best < (isThrottle(i) ? 1024 : 512))
                notice = Notice::Small;
            else if (second * 5 >= best * 4)
                notice = Notice::Diagonal;
            else if (std::any_of(profile.switches.begin(), profile.switches.end(),
                                 [channel](auto s) { return s.axis() && s.channel == channel; }))
                notice = Notice::Reserved;
            else if (std::any_of(learning.begin(), learning.begin() + i,
                                 [channel](auto &v) { return v.channel == channel; }))
                notice = Notice::Duplicate;
            if (notice != Notice::None)
                return;
            a.channel = channel;
            first = read(channel);
        } else {
            const int last = read(a.channel), start = neutral[a.channel];
            a.plus = i % 2 ? last : first;
            a.minus = i % 2 ? first : last;
            a.center = isThrottle(i) ? (first + last) / 2 : start;
            if (!a.valid(int(neutral.size())) ||
                (isThrottle(i) && std::abs(last - start) > std::abs(first - last) / 8)) {
                notice = Notice::Opposite;
                return;
            }
        }
        if (++step == 9) {
            profile.axis = learning;
            mapped = true;
            step = -1;
            dirty();
            tick();
        }
    }
    void save() {
        if (step >= 0 || listening >= 0 || missing || active)
            return;
        if (index >= 0 && (!available() || !mapped))
            return;
        if ((index >= 0 && !rc::save(list[index], profile)) ||
            !rc::selectDevice(index < 0 ? "" : list[index].key)) {
            notice = Notice::Write;
            return;
        }
        active = true;
        automaticRCN = false;
        notice = Notice::None;
    }

  private:
    std::unique_ptr<SDL_Joystick, decltype(&SDL_CloseJoystick)> js{nullptr, SDL_CloseJoystick};
    bool serialEnabled = false;
    bool initialized = false, live = false, invalidProfile = false;
    rc::Profile profile{};
    std::array<rc::Axis, 4> learning{};
    std::vector<int> neutral;
    std::vector<SDL_JoystickID> known;
    int first{};
    double lastMotion{};
    std::vector<bool> buttons;
    std::array<bool, 3> levels{};
    enum class Notice { None, Small, Diagonal, Duplicate, Opposite, Write, Used, Multiple, Reserved };
    Notice notice = Notice::None;
    int read(int c) const { return SDL_GetJoystickAxis(js.get(), c); }
    bool editable() const { return available() && step < 0 && listening < 0; }
    bool assign(rc::Binding binding) {
        for (int i = 0; i < 3; ++i)
            if (i != listening && binding.conflicts(profile.switches[i])) {
                notice = Notice::Used;
                return true;
            }
        profile.switches[listening] = binding;
        levels[listening] = binding.pressed(js.get());
        listening = -1;
        dirty();
        return true;
    }
    bool detectSwitch() {
        rc::Binding found;
        int changes = 0;
        for (int c = 0; c < int(buttons.size()); ++c) {
            const bool down = SDL_GetJoystickButton(js.get(), c);
            if (down && !buttons[c]) {
                found = {rc::Source::Button, c};
                ++changes;
            }
            buttons[c] = down;
        }
        for (int c = 0; c < int(neutral.size()); ++c) {
            if (profile.stick(c))
                continue;
            const int v = read(c);
            // A trigger may start at -32768. Its first part of travel
            // towards zero must not teach the released end as "on".
            if (std::abs(v) < rc::Binding::release) {
                neutral[c] = 0;
            } else if (std::abs(v) >= rc::Binding::activation &&
                       (v > 0 ? neutral[c] < rc::Binding::release : neutral[c] > -rc::Binding::release)) {
                neutral[c] = v;
                found = {v > 0 ? rc::Source::AxisHigh : rc::Source::AxisLow, c};
                ++changes;
            }
        }
        if (changes > 1) {
            notice = Notice::Multiple;
            return true;
        }
        return changes == 1 && assign(found);
    }
    bool isThrottle(int i) const { return lowThrottle && rc::slot(layout, i) == 1; }
    void dirty() {
        notice = Notice::None;
        invalidProfile = false;
        active = false;
    }
    int find(const std::string &key) const {
        for (int i = 0; i < int(list.size()); ++i)
            if (list[i].key == key)
                return i;
        return -1;
    }
    void restore() {
        const auto key = rc::resolve(rc::flightChoice(), list);
        const int next = find(key);
        open(next, next < 0 && !key.empty());
    }
    void open(int next, bool absent = false) {
        js.reset();
        index = next;
        step = listening = -1;
        levels = {};
        missing = absent;
        raw = {};
        profile = {};
        live = mapped = invalidProfile = false;
        notice = Notice::None;
        const auto choice = rc::flightChoice();
        automaticRCN = choice == rc::pendingRCN;
        const auto saved = rc::resolve(choice, list);
        active = !missing && saved.empty() && next < 0;
        if (next >= 0 && !list[next].ambiguous) {
            const auto &device = list[next];
            js.reset(SDL_OpenJoystick(device.id));
            mapped = available() && rc::flightProfile(device, profile);
            active = saved == device.key && mapped;
            invalidProfile = saved == device.key && !mapped;
        }
        layout = profile.layout;
        lowThrottle = profile.lowThrottle;
        dead = int(std::lround(profile.dead * 100));
    }
};
} // namespace ik::menu
