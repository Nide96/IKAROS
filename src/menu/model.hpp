#pragma once
#include "launch_fpv.hpp"
#include "trial_ghost.hpp"
#include "city_routes.hpp"
#include "flight_music.hpp"
#include "site_clip.hpp"

namespace ik::menu {
using Settings = LaunchSettings;
using Member = int Settings::*;
enum Tab { FlightPlan, Image, World, Audio, Input, Physics, Tools, TabCount };
enum Action { Edit, Listen, PrepareAcro, ResetExpert, School, Workshop, Logs, Calibration, Classic };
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
struct Model {
    Settings s;
    bool available;
    int tab = FlightPlan, row = -1, popup = -1;
    std::vector<Row> rows;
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
    int zoom = 0, chartAnchor = 0, chartMap = 0;
    int chartSite() const { return chartMap == s.map ? s.site : chartMap ? s.perthSite : s.parisSite; }
    // Balance the pages so the final one never collapses to a single item.
    int chartPages() const {
        // Keep 40 logical pixels per click target above the 16:10 preview.
        constexpr int perPage = 9;
        return (int(sites(chartMap).size()) + perPage - 1) / perPage;
    }
    int chartRows() const {
        return (int(sites(chartMap).size()) + chartPages() - 1) / chartPages();
    }
    void pageBy(int direction) {
        if (!chartOpen() || chartPages() < 2)
            return;
        const int rowsPerPage = chartRows();
        const int page = (popup / rowsPerPage + direction + chartPages()) % chartPages();
        chartAnchor = popup = std::min(int(sites(chartMap).size()) - 1,
                                       page * rowsPerPage + popup % rowsPerPage);
    }
    void browseCity(int map) {
        chartMap = map;
        chartAnchor = popup = chartSite();
        zoom = 0;
    }
    bool chartOpen() const {
        return popup >= 0 && tab == FlightPlan && s.map < 2 && !s.activity && row >= 0 &&
               rows[row].field == &Settings::site;
    }
    clip::Key previewSite() const {
        if (popup < 0 || tab != FlightPlan || s.activity || row < 0 || row >= int(rows.size()) ||
            rows[row].field != &Settings::site)
            return {};
        int map = s.map == 2 ? 2 : chartMap;
        return popup < int(sites(map).size()) ? clip::Key{map, popup} : clip::Key{};
    }
    int chartTrial() const { return chartOpen() ? trialAt(chartMap, popup) : -1; }
    void selectChartTrial() {
        int course = chartTrial();
        if (course < 0)
            return;
        // Switching activities must not replace the saved free-flight launch site.
        chooseMap(chartMap);
        s.activity = 3;
        s.trial = course;
        rebuild();
        for (int i = 0; i < int(rows.size()); ++i)
            if (rows[i].field == &Settings::trial)
                row = i;
    }
    void zoomBy(int d) {
        chartAnchor = popup;
        zoom = std::clamp(zoom + d, 0, 2);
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
            options(tr("Carte", "Map"), &Settings::map, {city(0), city(1), city(2)});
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
                Row courses{tr("Parcours", "Course"), &Settings::trial, {}, true, Edit};
                for (int i = 0; i < int(cityTrials.size()); ++i)
                    if (cityTrials[i].map == s.map)
                        courses.choices.push_back({i, cityTrials[i].name()});
                rows.push_back(std::move(courses));
                options(tr("Fantôme", "Ghost"), &Settings::trialGhost,
                        {tr("Désactivé", "Off"), tr("Record personnel", "Personal best"),
                         tr("Importé", "Imported")});
            } else {
                Row pads{tr("Départ", "Launch site"), &Settings::site, {}, !fixed, Edit};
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
        case Tools:
            command(activity(5), School);
            command(activity(6), Workshop);
            command(activity(7), Logs);
            command(activity(8), Calibration);
            command(activity(9), Classic);
            break;
        }
        if (row >= int(rows.size()) || (row >= 0 && !rows[row].enabled))
            row = -1;
    }
    void switchTab(int n) {
        tab = (n + TabCount) % TabCount;
        popup = -1;
        row = -1;
        rebuild();
    }
    void move(int direction) {
        if (confirmReset)
            rebuild();
        if (popup >= 0) {
            int count = chartOpen() ? int(sites(chartMap).size()) : int(rows[row].choices.size());
            popup = (popup + direction + count) % count;
            if (chartOpen())
                chartAnchor = popup;
            return;
        }
        do {
            row += direction;
            if (row >= int(rows.size()))
                row = -1;
            if (row < -1)
                row = int(rows.size()) - 1;
        } while (row >= 0 && !rows[row].enabled);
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
        if (chartOpen() && chartMap != s.map) {
            if (i < 0 || i >= int(sites(chartMap).size()))
                return;
            chooseMap(chartMap);
        }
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
        if (!r.field || !r.enabled)
            return;
        int count = int(r.choices.size()), i = r.selected(s) + d;
        choose(r.slider() ? std::clamp(i, 0, count - 1) : (i + count) % count);
    }
};
} // namespace ik::menu
