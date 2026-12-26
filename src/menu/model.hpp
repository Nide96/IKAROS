#pragma once
#include "launch_fpv.hpp"
#include "trial_ghost.hpp"
#include "city_routes.hpp"
#include "flight_music.hpp"
#include "site_clip.hpp"
#include "radio_setup.hpp"

namespace ik::menu {
using Settings = LaunchSettings;
using Member = int Settings::*;
enum Tab { FlightPlan, Image, World, Audio, Input, Physics, RadioTab, Tools, TabCount };
enum Action {
    Edit,
    Listen,
    PrepareAcro,
    ResetExpert,
    School,
    Workshop,
    Logs,
    Calibration,
    Classic,
    RadioDevice,
    RadioLayout,
    RadioThrottle,
    RadioDead,
    RadioLearn,
    RadioSwitches,
    RadioArm,
    RadioMode,
    RadioReset,
    RadioBack,
    RadioSave,
    RadioCancel
};
inline int switchIndex(Action action) {
    return action >= RadioArm && action <= RadioReset ? action - RadioArm : -1;
}
inline const char *switchName(int i) {
    const char *names[]{tr("Armer / désarmer", "Arm / disarm"), tr("Mode suivant", "Next flight mode"),
                        tr("Réinitialiser le vol", "Reset flight")};
    return names[i];
}
struct Choice {
    int value;
    std::string label;
};
struct Row {
    const char *title;
    Member field;
    std::vector<Choice> choices;
    bool enabled;
    Action action;
    bool isToggle = false, isSlider = false;
    bool slider() const { return isSlider; }
    int selected(const Settings &s) const {
        if (field)
            for (size_t i = 0; i < choices.size(); ++i)
                if (choices[i].value ==
                    (field == &Settings::camera && !s.engine ? s.openGLCamera() : s.*field))
                    return int(i);
        return 0;
    }
};
inline const char *city(int idx) {
    constexpr const char *names[] = {"Paris", "Perth", "Val d’Or"};
    return names[idx];
}
inline const char *tabName(int tab) {
    const char *tabs[] = {tr("Vol", "Flight"),
                          tr("Image", "Graphics"),
                          tr("Environnement", "Environment"),
                          "Audio",
                          tr("Commandes", "Controls"),
                          tr("Physique FPV", "FPV physics"),
                          "Radio",
                          tr("Outils", "Tools")};
    return tabs[tab];
}
inline const char *heading(int tab) {
    const char *names[] = {tr("Plan de vol", "Flight plan"),
                           tr("Affichage", "Display"),
                           tr("Conditions de vol", "Flight conditions"),
                           tr("Son et musique", "Sound & music"),
                           tr("Commandes", "Controls"),
                           tabName(Physics),
                           tr("Radiocommande", "Radio controller"),
                           tr("Espace pilote", "Pilot tools")};
    return names[tab];
}
inline const char *activity(int a) {
    const char *names[] = {tr("Vol libre", "Free flight"),
                           tr("Démonstration", "Demo flight"),
                           tr("Démo Rivoli", "Rivoli demo"),
                           tr("Défis chrono", "Time trials"),
                           tr("Parcours du lac", "Lake course"),
                           tr("École de pilotage", "Flight school"),
                           tr("Atelier du drone", "Drone workshop"),
                           "Blackbox",
                           tr("Calibration et profil Acro", "Calibration & Acro profile"),
                           tr("Menu classique", "Classic menu")};
    return names[a];
}
inline std::span<const LaunchSite> sites(int map) {
    static_assert(parisSites.size() == Settings::siteCounts[0] &&
                  perthSites.size() == Settings::siteCounts[1] &&
                  alpineSites.size() == Settings::siteCounts[2]);
    if (map == 0)
        return parisSites;
    if (map == 1)
        return perthSites;
    return alpineSites;
}
inline bool canUseGLHigh(const Settings &s) {
    // Auto only promotes cities to High. The valley stays on Balanced or Eco.
    return s.glQuality == 2 || (s.glQuality == 3 && s.map != 2);
}
inline bool hasMusic(const Settings &s) {
    return !s.muted && s.volume && s.music != 1 && s.musicVolume;
}
struct Preset {
    int mode, camera, activity;
};
inline constexpr Preset presets[]{{0, 1, 0}, {4, 0, 0}, {3, 1, 0}, {0, 2, 1}};
inline const char *cameraName(int camera) {
    const char *names[]{tr("Poursuite", "Chase"), "FPV", tr("Cinéma", "Cinema"), tr("Verticale", "Top-down")};
    return names[camera];
}
inline const char *vulkanQuality(int id) {
    const char *vk[]{tr("Éco", "Eco"), tr("Équilibré", "Balanced"), "Standard",
                     tr("Extrême 150 %", "Extreme 150%"), tr("Extrême 125 %", "Extreme 125%"),
                     tr("Extrême 110 %", "Extreme 110%")};
    return vk[id];
}
inline const char *qualityName(const Settings &s) {
    const char *gl[]{tr("Éco", "Eco"), tr("Équilibré", "Balanced"), tr("Élevé", "High"), "Auto"};
    return s.engine ? vulkanQuality(s.vkQuality) : gl[s.glQuality];
}
inline const char *fpvName(int profile) {
    const char *names[]{tr("Origine", "Original"), tr("École", "Training"), "Freestyle", "Racing", "Expert"};
    return names[profile];
}
inline const char *fpvCurveName(int curve) {
    const char *names[]{tr("Personnelle", "Personal"), tr("TII · Ellipse et huit", "TII · Oval & eight"),
                        tr("TII · Circuit", "TII · Circuit")};
    return names[curve];
}
// Normalize the Latin letters used by the Paris and Perth catalogues.
inline std::string searchKey(std::string_view text) {
    std::string result;
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char c = text[i];
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            result += char(c);
        else if (c == 0xc3 && i + 1 < text.size()) {
            unsigned char code = static_cast<unsigned char>(text[++i]) | 32;
            if (code <= 0xa5)
                result += 'a';
            else if (code == 0xa7)
                result += 'c';
            else if (code <= 0xab)
                result += 'e';
            else if (code <= 0xaf)
                result += 'i';
            else if (code >= 0xb2 && code <= 0xb6)
                result += 'o';
            else if (code >= 0xb9 && code <= 0xbc)
                result += 'u';
        } else if (c == 0xc5 && i + 1 < text.size() && (text[i + 1] & 0xfe) == 0x92) {
            result += "oe";
            ++i;
        }
    }
    return result;
}

struct Model {
    Settings s;
    bool available;
    int tab = FlightPlan, row = -1, popup = -1;
    std::vector<Row> rows;
    RadioSetup radio;
    bool switchPage = false;
    int displayedCourse = -1;
    double recordTime = 0., importedTime = 0.;
    void readTimes() {
        if (displayedCourse == s.trial)
            return;
        displayedCourse = s.trial;
        trial::Personal personal;
        personal.load(s.trial);
        recordTime = personal.best.seconds();
        trial::Ghost other;
        importedTime = trial::read(trial::name(s.trial, false), other, s.trial) ? other.seconds() : 0.;
    }
    // Explore either city without changing the saved plan until a pin is chosen.
    enum MapFilter { AllSites, Timed, Stars };
    int zoom = 0, chartAnchor = 0, chartMap = 0, filter = AllSites, sector = 0;
    float panX = 0, panY = 0;
    std::string query;
    bool typing = false, pinned = false, chartList = true;
    std::vector<int> matches;
    int chartSite() const { return chartMap == s.map ? s.departure() : chartMap ? s.perthSite : s.parisSite; }
    bool chartOpen() const {
        return popup >= 0 && tab == FlightPlan && s.map < 2 && row >= 0 && row < int(rows.size()) &&
               ((!s.activity && rows[row].field == &Settings::site) ||
                (s.activity == 3 && rows[row].field == &Settings::trial));
    }
    bool hasMatch() const { return chartOpen() && !matches.empty(); }
    int chartTrial() const { return hasMatch() ? trialAt(chartMap, popup) : -1; }
    clip::Key previewSite() const {
        if (hasMatch() && chartList)
            return {chartMap, popup};
        if (s.map == 2 && popup >= 0 && tab == FlightPlan && !s.activity && row >= 0 &&
            row < int(rows.size()) && rows[row].field == &Settings::site && popup < int(sites(2).size()))
            return {2, popup};
        return {};
    }
    void focusSite(int i, bool center = true) {
        if (i != popup)
            sector = 0;
        popup = i;
        if (center) {
            chartAnchor = i;
            panX = panY = 0;
        }
    }
    void refreshSites() {
        pinned = false;
        matches.clear();
        const auto key = searchKey(query);
        const auto list = sites(chartMap);
        for (int i = 0; i < int(list.size()); ++i) {
            int id = trialAt(chartMap, i);
            if ((filter == Timed && id < 0) || (filter == Stars && !s.starred(chartMap, i)))
                continue;
            std::string label = list[i].name;
            if (label == "MONTORGUEIL")
                label = "Rue Montorgueil";
            label += siteText(list[i].name);
            if (id >= 0)
                label += std::string(cityTrials[id].fr) + cityTrials[id].en;
            if (key.empty() || searchKey(label).find(key) != std::string::npos ||
                std::to_string(i + 1) == key)
                matches.push_back(i);
        }
        if (!matches.empty())
            focusSite(std::find(matches.begin(), matches.end(), popup) == matches.end() ? matches.front()
                                                                                        : popup);
    }
    void setFilter(int value) {
        filter = value;
        typing = false;
        sector = 0;
        refreshSites();
    }
    void selectSector(int first) {
        if (chartTrial() < 0)
            return;
        if (filter != Timed)
            setFilter(Timed);
        sector = first;
        pinned = true;
        focusSite(popup);
    }
    void toggleStar() {
        if (hasMatch()) {
            s.starGroup(chartMap, popup) ^= 1 << (popup % 30);
            if (filter == Stars)
                refreshSites();
        }
    }
    int chartIndex() const { return int(std::find(matches.begin(), matches.end(), popup) - matches.begin()); }
    int chartPages() const { return std::max(1, (int(matches.size()) + 6) / 7); }
    int chartRows() const { return std::max(1, (int(matches.size()) + chartPages() - 1) / chartPages()); }
    void pageBy(int direction) {
        if (!hasMatch() || chartPages() < 2)
            return;
        const int rowsPerPage = chartRows(), at = chartIndex();
        const int page = (at / rowsPerPage + direction + chartPages()) % chartPages();
        focusSite(matches[std::min(int(matches.size()) - 1, page * rowsPerPage + at % rowsPerPage)]);
    }
    void browseCity(int map) {
        chartMap = map;
        zoom = 0;
        query.clear();
        focusSite(chartSite());
        setFilter(s.activity == 3 ? Timed : AllSites);
        if (s.activity == 3 && map == s.map)
            sector = s.trialSector;
    }
    // A first click holds the selection while the pointer crosses other
    // sites on its way to the action bar. A second click confirms it.
    void pickSite(int id) {
        if (pinned && popup == id)
            return choose(id);
        focusSite(id);
        pinned = true;
    }
    void selectSite(int id, bool race) {
        if (!hasMatch() || std::find(matches.begin(), matches.end(), id) == matches.end())
            return;
        const int course = trialAt(chartMap, id);
        if (race && course < 0)
            return;
        // Only commit the previewed city on confirmation. Timed runs leave
        // the player's previous free-flight site and camera intact.
        const int first = id == popup ? sector : 0;
        typing = false;
        chooseMap(chartMap);
        s.activity = race ? 3 : 0;
        if (race) {
            s.trial = course;
            s.trialSector = first;
        } else {
            s.site = id;
        }
        rebuild();
        for (int i = 0; i < int(rows.size()); ++i)
            if (rows[i].field == (race ? &Settings::trial : &Settings::site))
                row = i;
    }
    void selectChartTrial() { selectSite(popup, true); }
    void zoomBy(int d) {
        focusSite(popup);
        zoom = std::clamp(zoom + d, 0, 3);
    }
    bool playing = false;
    bool confirmReset = false;
    Params flightDefaults;
    // Disabled rows explain constraints, but cannot take keyboard focus.
    void options(const char *label, Member member, std::initializer_list<const char *> names,
                 bool enabled = true) {
        Row r{label, member, {}, enabled, Edit};
        int i = 0;
        for (auto name : names) {
            if (name)
                r.choices.push_back({i, name});
            ++i;
        }
        rows.push_back(std::move(r));
    }
    void toggle(const char *label, Member member, const char *unavailable = nullptr) {
        // Explain an unavailable effect in place of its saved switch. Keep the
        // preference for when the player restores a compatible configuration.
        if (unavailable)
            return options(label, member, {unavailable}, false);
        options(label, member, {tr("Non", "Off"), tr("Oui", "On")});
        rows.back().isToggle = true;
    }
    void range(const char *label, Member member, int low, int high, bool enabled = true) {
        Row r{label, member, {}, enabled, Edit};
        r.isSlider = true;
        for (int i = low; i <= high; i += 5)
            r.choices.push_back({i, std::to_string(i) + " %"});
        if ((s.*member) % 5) {
            auto pos = r.choices.begin() + ((s.*member - low) / 5) + 1;
            r.choices.insert(pos, {s.*member, std::to_string(s.*member) + " %"});
        }
        rows.push_back(std::move(r));
    }
    void command(const char *label, Action action, bool enabled = true) {
        rows.push_back({label, nullptr, {}, enabled, action});
    }
    bool editingRadio() const {
        // A missing, invalid or ambiguous saved device cannot be restored by Escape.
        // Keep the keyboard usable and let the pilot select Auto explicitly.
        return tab == RadioTab && radio.editing();
    }
    bool hasSwitches() const {
        return radio.available() && radio.mapped &&
               (radio.list[radio.index].axes > 4 || radio.list[radio.index].buttons > 0);
    }
    void clearBinding() {
        if (!switchPage || radio.listening >= 0 || row < 0)
            return;
        const int i = switchIndex(rows[row].action);
        if (i >= 0 && radio.bound(i)) {
            radio.clearSwitch(i);
            rebuild();
        }
    }
    void radioOptions() {
        const bool learning = radio.step >= 0;
        const bool selected = radio.index >= 0 && radio.available();
        if (switchPage) {
            if (hasSwitches()) {
                const bool capture = radio.listening >= 0;
                for (int i = 0; i < 3; ++i)
                    command(switchName(i), Action(RadioArm + i), !capture || i == radio.listening);
                command(tr("Enregistrer", "Save"), RadioSave, !capture && !radio.active);
                command(capture ? tr("Annuler l’affectation", "Cancel assignment")
                                : tr("Annuler les changements", "Discard changes"),
                        RadioCancel, editingRadio());
                command(tr("Retour aux manches", "Back to sticks"), RadioBack, !capture);
                return;
            }
            // If the device disappears, show the normal device selector.
            switchPage = false;
            row = 0;
        }
        auto setting = [&](const char *name, Action action, std::string value) {
            const bool enabled = !learning && (action == RadioDevice || selected);
            if (action != RadioDevice && !selected)
                value = "—";
            rows.push_back({name, nullptr, {{0, std::move(value)}}, enabled, action});
        };
        setting(tr("Périphérique", "Device"), RadioDevice,
                radio.missing ? tr("Déconnecté", "Disconnected")
                : radio.index < 0
                    ? tr("Auto · Manettes", "Auto · Gamepads")
                    : std::to_string(radio.index + 1) + " / " + std::to_string(radio.list.size()));
        setting(tr("Disposition", "Stick layout"), RadioLayout, "Mode " + std::to_string(radio.layout));
        setting(tr("Manche des gaz", "Throttle stick"), RadioThrottle,
                radio.lowThrottle ? tr("Repos en bas", "Rest at bottom")
                                  : tr("Retour au centre", "Self-centering"));
        setting(tr("Zone morte", "Dead zone"), RadioDead, std::to_string(radio.dead) + " %");
        command(learning ? tr("Valider la position", "Confirm position")
                         : tr("Étalonner les manches", "Calibrate sticks"),
                RadioLearn, selected);
        command(tr("Interrupteurs", "Switches"), RadioSwitches, !learning && hasSwitches());
        command(tr("Enregistrer", "Save"), RadioSave,
                !learning && !radio.active && !radio.missing &&
                    (radio.index < 0 || (selected && radio.mapped)));
        command(learning ? tr("Annuler l’étalonnage", "Cancel calibration")
                         : tr("Annuler les changements", "Discard changes"),
                RadioCancel, editingRadio());
    }
    void radioAction(Action action, int direction = 0) {
        const int d = direction ? direction : 1;
        switch (action) {
        case RadioDevice:
            radio.cycle(d);
            break;
        case RadioLayout:
            radio.changeLayout(d);
            break;
        case RadioThrottle:
            radio.toggleThrottle();
            break;
        case RadioDead:
            radio.changeDead(d);
            break;
        case RadioLearn:
            radio.advance();
            break;
        case RadioSwitches:
            switchPage = true;
            row = 0;
            break;
        case RadioArm:
        case RadioMode:
        case RadioReset:
            if (radio.listening < 0)
                radio.listen(switchIndex(action));
            else
                radio.cancel();
            break;
        case RadioBack:
            switchPage = false;
            break;
        case RadioSave:
            radio.save();
            break;
        case RadioCancel:
            radio.cancel();
            break;
        default:
            return;
        }
        rebuild();
        if ((action == RadioLearn && radio.step < 0 && radio.mapped) || action == RadioBack)
            for (int i = 0; i < int(rows.size()); ++i)
                if (rows[i].action == (action == RadioBack ? RadioSwitches : RadioSave) && rows[i].enabled)
                    row = i;
    }
    Model(Settings config, bool vk) : s(config), available(vk) {
        if (std::ifstream cfg("flight.cfg"); cfg)
            flightDefaults.load(cfg);
        if (s.activity > 4)
            s.activity = 0;
        rebuild();
    }
    bool canLaunch() const { return available || s.renderer != Settings::vulkan; }
    int presetIndex() const {
        for (size_t i = 0; i < std::size(presets); ++i) {
            const auto &p = presets[i];
            if (s.activity == p.activity && s.mode == p.mode && s.camera == p.camera)
                return int(i);
        }
        return -1;
    }
    void preset(int index) {
        if ((tab != FlightPlan && !(tab == Physics && index == 2)) || popup >= 0 || index < 0 ||
            index >= int(std::size(presets)))
            return;
        const auto &p = presets[index];
        s.activity = p.activity;
        s.mode = p.mode;
        s.camera = p.camera;
        row = -1;
        rebuild();
    }
    void qualityOptions() {
        if (s.engine) {
            Row quality{tr("Qualité", "Quality"), &Settings::vkQuality, {}, true, Edit};
            for (int id : {Settings::Eco, Settings::Balanced, Settings::Standard, Settings::Extreme110,
                           Settings::Extreme125, Settings::Extreme150})
                quality.choices.push_back({id, vulkanQuality(id)});
            rows.push_back(std::move(quality));
        } else
            options(tr("Qualité", "Quality"), &Settings::glQuality,
                    {tr("Éco", "Eco"), tr("Équilibré", "Balanced"), tr("Élevé", "High"), "Auto"});
    }
    void physicsOptions() {
        options(tr("Profil", "Profile"), &Settings::fpvProfile,
                {fpvName(0), fpvName(1), fpvName(2), fpvName(3), fpvName(4)});
        const auto setup = launchFpv(s, flightDefaults);
        if (s.fpvProfile == Settings::Expert) {
            options(
                tr("Réglages", "Settings"), &Settings::fpvPage,
                {tr("Manches et moteurs", "Sticks & motors"), "PID", tr("Aérodynamique", "Aerodynamics")});
            const char *needAir = tr("Activer les rotors", "Enable rotor model");
            if (s.fpvPage == Settings::Motors) {
                if (setup->acroAero)
                    options(tr("Courbe de manche", "Stick curve"), &Settings::fpvCurve,
                            {fpvCurveName(0), fpvCurveName(1), fpvCurveName(2)});
                else
                    options(tr("Courbe de manche", "Stick curve"), &Settings::fpvCurve, {needAir}, false);
                range(tr("Temps de réponse", "Response time"), &Settings::fpvMotor, 70, 130);
                range(tr("Poussée maximale", "Peak thrust"), &Settings::fpvThrust, 80, 120);
                toggle(tr("Poussée dynamique", "Inflow model"), &Settings::fpvDrive,
                       setup->acroPid ? nullptr : tr("Activer le PID 0.20", "Enable 0.20 PID"));
            } else if (s.fpvPage == Settings::Gains) {
                toggle(tr("PID 0.20", "0.20 PID"), &Settings::fpvPid, setup->acroAero ? nullptr : needAir);
                options(tr("Axe", "Axis"), &Settings::fpvAxis,
                        {tr("Roulis", "Roll"), tr("Tangage", "Pitch"), tr("Lacet", "Yaw")});
                const auto &gain = Settings::gains[s.fpvAxis];
                range(tr("P · Proportionnel", "P · Proportional"), gain[0], 70, 130);
                range(tr("I · Intégral", "I · Integral"), gain[1], 70, 130);
                range(tr("D · Dérivé", "D · Derivative"), gain[2], 70, 130);
            } else {
                toggle(tr("Modèle des rotors", "Rotor model"), &Settings::fpvAero);
                toggle(tr("Portance limitée", "Bounded lift"), &Settings::fpvLift,
                       setup->acroDrive ? nullptr
                                        : tr("Activer la poussée dynamique", "Enable inflow model"));
                const auto *needLift =
                    setup->acroLift ? nullptr : tr("Activer la portance", "Enable bounded lift");
                toggle(tr("Sillage progressif", "Progressive propwash"), &Settings::fpvWash, needLift);
                toggle(tr("Correction du lacet", "Roll yaw correction"), &Settings::fpvRoll, needLift);
            }
            command(confirmReset ? tr("Confirmer la remise à zéro du profil Expert",
                                      "Confirm reset of all Expert settings")
                                 : tr("Réinitialiser le profil Expert", "Reset Expert settings"),
                    ResetExpert);
        } else {
            if (setup) {
                options(tr("Courbe de manche", "Stick curve"), nullptr, {fpvCurveName(setup->acroTii)},
                        false);
                const auto sticks = setup->controls({});
                std::string rates;
                for (int axis = 0; axis < 3; ++axis) {
                    if (axis)
                        rates += " / ";
                    rates += std::to_string(std::lround(sticks.limit(axis, setup->rates)));
                }
                rates += " °/s";
                options(tr("Roulis / tangage / lacet", "Roll / pitch / yaw"), nullptr, {rates.c_str()},
                        false);
            } else {
                options(tr("Source", "Source"), nullptr,
                        {s.engine ? "flight.cfg" : tr("flight.cfg et atelier", "flight.cfg & workshop")},
                        false);
            }
            command(activity(8), Calibration);
        }
        if (presetIndex() != 2)
            command(tr("Préparer un vol libre Acro / FPV", "Set up Acro / FPV free flight"), PrepareAcro);
    }
    int engineFor(int activity) const {
        if (s.renderer != Settings::automatic)
            return s.renderer;
        // A course may require OpenGL just for this activity. When a map
        // change cancels a course, use the normal free-flight preference.
        if (!available || (s.supports(activity, Settings::gl) && !s.supports(activity, Settings::vulkan)))
            return Settings::gl;
        return Settings::vulkan;
    }
    const char *taaConstraint() const {
        if (s.engine)
            return nullptr;
        if (s.map == 2)
            return tr("En ville uniquement", "Cities only");
        if (!canUseGLHigh(s))
            return tr("Qualité élevée requise", "Requires High");
        if (s.glQuality != 3 && s.scale < 85)
            return tr("Résolution ≥ 85 %", "Render scale ≥ 85%");
        if (s.activity != 3 && s.camera == 2)
            return tr("FPV ou poursuite", "FPV or Chase");
        return nullptr;
    }
    void rebuild(bool resetPending = false) {
        confirmReset = resetPending;
        // Also runs when a saved, explicitly locked Vulkan demo is changed to Auto.
        if (!available && s.renderer == Settings::automatic && s.map == 0 && s.activity == 2) {
            s.site = s.departure();
            s.activity = 0;
        }
        s.engine = engineFor(s.activity);
        s.normalize();
        english = s.language;
        if (s.track && ((s.track > 4) != s.sportMusic()))
            s.track = 0;
        const bool vk = s.engine, fixed = s.activity != 0, race = s.activity == 3;
        const bool quality = canUseGLHigh(s);
        if (tab != Audio || !hasMusic(s))
            playing = false;
        rows.clear();
        switch (tab) {
        case FlightPlan: {
            Row engines{
                tr("Moteur", "Renderer"), &Settings::renderer, {{Settings::automatic, "Auto"}}, true, Edit};
            if (available || s.renderer == Settings::vulkan)
                engines.choices.push_back({Settings::vulkan, "Vulkan"});
            engines.choices.push_back({Settings::gl, "OpenGL"});
            rows.push_back(std::move(engines));
            qualityOptions();
            options(tr("Décor", "Scenery"), &Settings::map, {city(0), city(1), city(2)});
            Row types{tr("Activité", "Activity"), &Settings::activity, {}, true, Edit};
            for (int i = 0; i <= 4; i++) {
                const int target = engineFor(i);
                if (s.supports(i, target)) {
                    std::string name = activity(i);
                    if (s.renderer == Settings::automatic && i >= 2)
                        name += target == Settings::vulkan ? " · Vulkan" : " · OpenGL";
                    types.choices.push_back({i, name});
                }
            }
            rows.push_back(std::move(types));
            if (race) {
                readTimes();
                Row courses{tr("Carte de vol", "Flight map"), &Settings::trial, {}, true, Edit};
                for (int i = 0; i < int(cityTrials.size()); ++i)
                    if (cityTrials[i].map == s.map)
                        courses.choices.push_back({i, cityTrials[i].name()});
                rows.push_back(std::move(courses));
                options(tr("Fantôme", "Ghost"), &Settings::trialGhost,
                        {tr("Désactivé", "Off"), tr("Record personnel", "Personal best"),
                         tr("Importé", "Imported")});
            } else {
                Row pads{!fixed && s.map < 2 ? tr("Carte de vol", "Flight map") : tr("Départ", "Launch site"), &Settings::site, {}, !fixed, Edit};
                auto list = sites(s.map);
                for (unsigned i = 0; i < list.size(); ++i) {
                    if (fixed && i != unsigned(s.departure()))
                        continue;
                    pads.choices.push_back({int(i), std::to_string(i + 1) + "   " + siteText(list[i].name)});
                }
                rows.push_back(std::move(pads));
            }
            if (race || (!vk && fixed && s.activity != 4))
                options(tr("Pilotage", "Flight mode"), nullptr,
                        {race ? "Sport" : tr("Automatique", "Automatic")}, false);
            else
                options(fixed && vk ? tr("Après la démo", "Manual mode") : tr("Pilotage", "Flight mode"),
                        &Settings::mode, {"GPS", "Altitude", "Angle", "Acro", "Sport"});
            if (race)
                options(tr("Caméra", "Camera"), nullptr, {"FPV"}, false);
            else
                options(tr("Caméra", "Camera"), &Settings::camera,
                        {cameraName(0), cameraName(1), cameraName(2), vk ? cameraName(3) : nullptr});
            break;
        }
        case Image:
            qualityOptions();
            rows.push_back({tr("FPS max", "Max FPS"), &Settings::maxFps,
                            {{0, tr("Sans limite", "Unlimited")}, {60, tr("60 i/s", "60 FPS")},
                             {120, tr("120 i/s", "120 FPS")}},
                            true, Edit});
            if (!vk) {
                if (s.glQuality != 3)
                    range(tr("Résolution 3D", "Render scale"), &Settings::scale, 50, 125);
                else
                    options(tr("Résolution 3D", "Render scale"), nullptr, {"Auto"}, false);
                toggle(tr("Résolution variable", "Dynamic resolution"), &Settings::dynamicScale);
                toggle(tr("Synchro verticale", "Vertical sync"), &Settings::vsync);
            }
            toggle(tr("Anticrénelage TAA", "Temporal AA"), &Settings::taa, taaConstraint());
            toggle(tr("Plein écran", "Fullscreen"), &Settings::fullscreen);
            if (race)
                options(tr("Instruments", "Flight HUD"), nullptr, {tr("Oui", "On")}, false);
            else
                toggle(tr("Instruments", "Flight HUD"), &Settings::hud);
            toggle(tr("Compteur FPS", "FPS counter"), &Settings::fps,
                   vk && !s.hud ? tr("Activer les instruments", "Enable flight HUD") : nullptr);
            break;
        case World:
            if (!vk && !quality)
                options(tr("Lumière", "Lighting"), nullptr, {tr("Classique", "Classic")}, false);
            else
                options(tr("Lumière", "Lighting"), &Settings::light,
                        {vk ? nullptr : tr("Classique", "Classic"), tr("Soleil", "Sunlight"),
                         vk || s.map != 2 ? tr("Heure bleue", "Blue hour") : nullptr});
            if (vk || !s.map)
                options(tr("Météo", "Weather"), &Settings::weather,
                        {tr("Ciel dégagé", "Clear"), tr("Pluie", "Rain"),
                         s.map == 1 ? nullptr : tr("Neige", "Snow"), tr("Variable", "Changing")});
            else
                options(tr("Météo", "Weather"), nullptr, {tr("Ciel dégagé", "Clear")}, false);
            if (race)
                options(tr("Vent et rafales", "Wind & gusts"), nullptr, {tr("Non", "Off")}, false);
            else
                toggle(tr("Vent et rafales", "Wind & gusts"), &Settings::wind);
            if (s.dynamicWorld())
                toggle(tr("Décorations de Noël", "Christmas lights"), &Settings::christmas);
            else
                options(tr("Décorations de Noël", "Christmas lights"), nullptr,
                        {vk ? tr("Désactiver Éco", "Disable Eco")
                            : tr("Vulkan requis", "Requires Vulkan")},
                        false);
            break;
        case Audio: {
            toggle(tr("Couper le son", "Mute all"), &Settings::muted);
            range(tr("Volume général", "Master volume"), &Settings::volume, 0, 100, !s.muted);
            options(tr("Musique", "Music"), &Settings::music,
                    {tr("Adaptative", "Adaptive"), tr("Coupée", "Off"), tr("Constante", "Constant")},
                    !s.muted);
            range(tr("Volume musical", "Music volume"), &Settings::musicVolume, 0, 100,
                  !s.muted && s.music != 1);
            Row song{tr("Première piste", "Opening track"),
                     &Settings::track,
                     {{0, tr("Aléatoire", "Shuffle")}},
                     hasMusic(s),
                     Edit};
            for (int i = s.sportMusic() ? 4 : 0, end = i + 4; i < end; i++)
                song.choices.push_back({i + 1, FlightMusic::catalog[i].name});
            rows.push_back(std::move(song));
            command(playing ? tr("Arrêter l’extrait", "Stop preview")
                            : tr("Écouter un extrait", "Play preview"),
                    Listen, hasMusic(s));
            break;
        }
        case Input:
            options("Langue / Language", &Settings::language, {"Français", "English"});
            toggle(tr("Vibrations", "Rumble"), &Settings::rumble);
            toggle(tr("Gâchettes DualSense", "DualSense triggers"), &Settings::adaptive);
            command(activity(8), Calibration);
            break;
        case Physics:
            physicsOptions();
            break;
        case RadioTab:
            radioOptions();
            break;
        case Tools:
            command(activity(5), School);
            command(activity(6), Workshop);
            command(activity(7), Logs);
            command(activity(8), Calibration);
            command(activity(9), Classic);
            break;
        }
        if (row >= int(rows.size()) || (row >= 0 && !rows[row].enabled))
            row = tab == RadioTab ? 0 : -1;
    }
    void switchTab(int n) {
        const int next = (n + TabCount) % TabCount;
        if (tab == RadioTab) {
            if (next == tab)
                return;
            radio.leave();
            switchPage = false;
        }
        tab = next;
        if (tab == RadioTab)
            radio.tick();
        popup = -1;
        row = -1;
        rebuild();
    }
    void move(int direction) {
        if (confirmReset)
            rebuild();
        if (popup >= 0) {
            if (chartOpen()) {
                const int n = int(matches.size());
                if (n)
                    focusSite(matches[(chartIndex() + direction + n) % n]);
                return;
            }
            int count = int(rows[row].choices.size());
            popup = (popup + direction + count) % count;
            return;
        }
        do {
            row += direction;
            if (row >= int(rows.size()))
                row = -1;
            if (row < -1)
                row = int(rows.size()) - 1;
        } while (row < 0 ? editingRadio() : !rows[row].enabled);
    }
    void chooseMap(int n) {
        // Changing scenery may also cancel a Sport time trial and switch playlists.
        const Member focus = tab == Image && row >= 0 ? rows[row].field : nullptr;
        if (n != s.map) {
            playing = false;
            s.lastSite() = s.site;
            s.map = n;
            s.site = s.lastSite();
        }
        popup = -1;
        rebuild();
        // A map thumbnail can switch Auto from a GL course back to Vulkan.
        // Follow the setting across layouts. Fall back to Quality if absent.
        if (focus) {
            row = 0;
            for (int i = 0; i < int(rows.size()); ++i)
                if (rows[i].enabled && rows[i].field == focus) {
                    row = i;
                    break;
                }
        }
    }
    void choose(int i) {
        if (chartOpen())
            return selectSite(i, filter == Timed);
        if (row < 0 || row >= int(rows.size()))
            return;
        const auto &r = rows[row];
        if (!r.enabled || !r.field || i < 0 || i >= int(r.choices.size()))
            return;
        int n = r.choices[i].value;
        popup = -1;
        if (r.field == &Settings::map)
            return chooseMap(n);
        if (r.field == &Settings::track)
            playing = false;
        if (r.field == &Settings::trial)
            s.trialSector = 0;
        s.*r.field = n;
        rebuild();
    }
    void change(int d) {
        if (popup >= 0)
            return move(d);
        if (row < 0) {
            if (tab == FlightPlan)
                chooseMap((s.map + 3 + d) % 3);
            return;
        }
        auto &r = rows[row];
        // Arrows and the wheel adjust settings, never validate a step or write a profile.
        if (tab == RadioTab && r.enabled && !r.choices.empty())
            return radioAction(r.action, d);
        if (!r.field || !r.enabled)
            return;
        int count = int(r.choices.size()), i = r.selected(s) + d;
        choose(r.slider() ? std::clamp(i, 0, count - 1) : (i + count) % count);
    }
};
} // namespace ik::menu
