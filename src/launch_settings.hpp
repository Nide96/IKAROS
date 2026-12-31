#pragma once
#include "city_trials.hpp"
#include "navigation.hpp"
#include "mystery_catalog.hpp"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

namespace ik {
// Only launcher sessions read this file. Keep normal CLI, benchmarks, replays,
// flight.cfg, the workshop and per-controller calibration independent.
struct LaunchSettings {
    // The launcher resolves Auto once per flight. Both child processes read the
    // resolved engine, never infer it from their own view of the installation.
    static constexpr int gl = 0, vulkan = 1, automatic = 2;
    static constexpr int blueHour = 10, trainFollow = 11, parisMystery = 12, lastTrain = 13;
    static constexpr bool railMission(int id) { return id == trainFollow || id == lastTrain; }
    static constexpr bool mission(int id) { return id == blueHour || railMission(id) || id == parisMystery; }
    bool mission() const { return mission(activity); }
    static constexpr int startupFailure = 75;
    int renderer = automatic;
    int language = 0, engine = 1, map = 0, site = 0, activity = 0, mode = 0, camera = 1;
    int parisSite = 0, perthSite = 0, lakeSite = 0, trial = 0;
    // Keep existing saved values. The menu presents scales in ascending order.
    enum VulkanQuality { Eco, Balanced, Standard, Extreme150, Extreme125, Extreme110 };
    int trialSector = 0;
    int destination = -1;
    int mysteryId = 0, mysteryLevel = 0, mysteryStreet = 0;
    // The chosen departure is independent of the navigation target and of the last fixed pad.
    // X and Z in decimetres, height in metres above the local surface, heading clockwise from north.
    int streetId = -1, streetX = 0, streetZ = 0, streetHeight = 5, streetHeading = 0;
    bool hasStreet() const {
        return !map && engine == vulkan && streetId >= 0 &&
               size_t(streetId) < nav::places().size() && !nav::places()[streetId].landmark;
    }
    bool streetLaunch() const {
        return (!activity || (activity == parisMystery && mysteryStreet)) && hasStreet();
    }
    // Both sides of the launch boundary must agree. The saved plan may
    // have changed since the launcher decided to retry a failed startup.
    bool canFallbackGL() const {
        return renderer == automatic && engine == vulkan && !mission() && !streetLaunch();
    }
    // The launcher stores signed ints. Reserve 30 bits per group of stable site IDs.
    int parisStars = 0, parisStars2 = 0, parisStars3 = 0, parisStars4 = 0, perthStars = 0;
    static constexpr int LaunchSettings::*parisGroups[] = {
        &LaunchSettings::parisStars, &LaunchSettings::parisStars2,
        &LaunchSettings::parisStars3, &LaunchSettings::parisStars4};
    int &starGroup(int city, int index) {
        return city ? perthStars : this->*parisGroups[index / 30];
    }
    bool starred(int city, int index) const {
        if (index < 0 || (city ? index >= 30 : index >= 30 * int(std::size(parisGroups))))
            return false;
        int bits = city ? perthStars : this->*parisGroups[index / 30];
        return (bits & (1 << (index % 30))) != 0;
    }
    int trialGhost = ik::trial::Own;
    int vkQuality = Balanced, glQuality = 3, scale = 100, dynamicScale = 1, taa = 1, light = 1, weather = 0;
    int christmas = 1, fullscreen = 0, vsync = 1, hud = 1, fps = 0, wind = 1;
    // Independent of the on-screen counter. Older plans have no software cap.
    int maxFps = 0;
    static constexpr bool validMaxFps(int value) { return value == 0 || value == 60 || value == 120; }
    int volume = 72, musicVolume = 75, music = 0, track = 0, muted = 0, rumble = 1, adaptive = 0;
    // Existing plans inherit flight.cfg and the workshop until a profile is selected.
    enum FpvProfile { Original, Training, Freestyle, Racing, Expert };
    enum FpvPage { Motors, Gains, Air };
    int fpvProfile = Original, fpvPage = Motors, fpvAxis = 0, fpvCurve = 0;
    int fpvMotor = 100, fpvThrust = 100;
    int fpvRollP = 100, fpvRollI = 100, fpvRollD = 100;
    int fpvPitchP = 100, fpvPitchI = 100, fpvPitchD = 100;
    int fpvYawP = 100, fpvYawI = 100, fpvYawD = 100;
    int fpvAero = 1, fpvPid = 1, fpvDrive = 1, fpvLift = 1, fpvWash = 1, fpvRoll = 1;
    // Roll, pitch and yaw on screen correspond to Z, X and Y in body space.
    static constexpr int fpvComponent[]{2, 0, 1};
    static constexpr int LaunchSettings::*gains[3][3]{
        {&LaunchSettings::fpvRollP, &LaunchSettings::fpvRollI, &LaunchSettings::fpvRollD},
        {&LaunchSettings::fpvPitchP, &LaunchSettings::fpvPitchI, &LaunchSettings::fpvPitchD},
        {&LaunchSettings::fpvYawP, &LaunchSettings::fpvYawI, &LaunchSettings::fpvYawD}};
    static constexpr const char *file = "local/launcher.cfg";
    static constexpr int siteCounts[]{int(parisSites.size()), 6, 2};
    static constexpr int topDown = 3; // Launcher index, not the OpenGL photo camera.
    struct Field {
        const char *key;
        int LaunchSettings::*member;
        int lo, hi;
    };
    static constexpr Field fields[]{{"language", &LaunchSettings::language, 0, 1},
                                    {"renderer", &LaunchSettings::renderer, 0, automatic},
                                    {"engine", &LaunchSettings::engine, 0, 1},
                                    {"map", &LaunchSettings::map, 0, 2},
                                    {"site", &LaunchSettings::site, 0, siteCounts[0] - 1},
                                    {"parisSite", &LaunchSettings::parisSite, 0, siteCounts[0] - 1},
                                    {"perthSite", &LaunchSettings::perthSite, 0, siteCounts[1] - 1},
                                    {"lakeSite", &LaunchSettings::lakeSite, 0, siteCounts[2] - 1},
                                    {"activity", &LaunchSettings::activity, 0, lastTrain},
                                    {"mysteryId", &LaunchSettings::mysteryId, 0, int(mystery::places.size()) - 1},
                                    {"mysteryLevel", &LaunchSettings::mysteryLevel, 0, 2},
                                    {"mysteryStreet", &LaunchSettings::mysteryStreet, 0, 1},
                                    {"trial", &LaunchSettings::trial, 0, int(cityTrials.size()) - 1},
                                    {"streetId", &LaunchSettings::streetId, -1, 100000},
                                    {"streetX", &LaunchSettings::streetX, -200000, 200000},
                                    {"streetZ", &LaunchSettings::streetZ, -200000, 200000},
                                    {"streetHeight", &LaunchSettings::streetHeight, 2, 30},
                                    {"streetHeading", &LaunchSettings::streetHeading, 0, 359},
                                    {"destination", &LaunchSettings::destination, -1, 100000},
                                    {"parisStars", &LaunchSettings::parisStars, 0, (1 << 30) - 1},
                                    {"parisStars4", &LaunchSettings::parisStars4, 0, (1 << 30) - 1},
                                    {"parisStars3", &LaunchSettings::parisStars3, 0, (1 << 30) - 1},
                                    {"parisStars2", &LaunchSettings::parisStars2, 0, (1 << 30) - 1},
                                    {"perthStars", &LaunchSettings::perthStars, 0, (1 << 30) - 1},
                                    {"trialSector", &LaunchSettings::trialSector, 0, 2},
                                    {"trialGhost", &LaunchSettings::trialGhost, ik::trial::Off, ik::trial::Imported},
                                    {"mode", &LaunchSettings::mode, 0, 4},
                                    {"camera", &LaunchSettings::camera, 0, topDown},
                                    {"vkQuality", &LaunchSettings::vkQuality, Eco, Extreme110},
                                    {"glQuality", &LaunchSettings::glQuality, 0, 3},
                                    {"scale", &LaunchSettings::scale, 50, 125},
                                    {"dynamicScale", &LaunchSettings::dynamicScale, 0, 1},
                                    {"taa", &LaunchSettings::taa, 0, 1},
                                    {"light", &LaunchSettings::light, 0, 2},
                                    {"weather", &LaunchSettings::weather, 0, 3},
                                    {"christmas", &LaunchSettings::christmas, 0, 1},
                                    {"fullscreen", &LaunchSettings::fullscreen, 0, 1},
                                    {"vsync", &LaunchSettings::vsync, 0, 1},
                                    {"maxFps", &LaunchSettings::maxFps, 0, 120},
                                    {"hud", &LaunchSettings::hud, 0, 1},
                                    {"fps", &LaunchSettings::fps, 0, 1},
                                    {"wind", &LaunchSettings::wind, 0, 1},
                                    {"volume", &LaunchSettings::volume, 0, 100},
                                    {"musicVolume", &LaunchSettings::musicVolume, 0, 100},
                                    {"music", &LaunchSettings::music, 0, 2},
                                    {"track", &LaunchSettings::track, 0, 8},
                                    {"muted", &LaunchSettings::muted, 0, 1},
                                    {"rumble", &LaunchSettings::rumble, 0, 1},
                                    {"adaptive", &LaunchSettings::adaptive, 0, 1},
                                    {"fpvProfile", &LaunchSettings::fpvProfile, Original, Expert},
                                    {"fpvPage", &LaunchSettings::fpvPage, Motors, Air},
                                    {"fpvAxis", &LaunchSettings::fpvAxis, 0, 2},
                                    {"fpvCurve", &LaunchSettings::fpvCurve, 0, 2},
                                    {"fpvMotor", &LaunchSettings::fpvMotor, 70, 130},
                                    {"fpvThrust", &LaunchSettings::fpvThrust, 80, 120},
                                    {"fpvRollP", &LaunchSettings::fpvRollP, 70, 130},
                                    {"fpvRollI", &LaunchSettings::fpvRollI, 70, 130},
                                    {"fpvRollD", &LaunchSettings::fpvRollD, 70, 130},
                                    {"fpvPitchP", &LaunchSettings::fpvPitchP, 70, 130},
                                    {"fpvPitchI", &LaunchSettings::fpvPitchI, 70, 130},
                                    {"fpvPitchD", &LaunchSettings::fpvPitchD, 70, 130},
                                    {"fpvYawP", &LaunchSettings::fpvYawP, 70, 130},
                                    {"fpvYawI", &LaunchSettings::fpvYawI, 70, 130},
                                    {"fpvYawD", &LaunchSettings::fpvYawD, 70, 130},
                                    {"fpvAero", &LaunchSettings::fpvAero, 0, 1},
                                    {"fpvPid", &LaunchSettings::fpvPid, 0, 1},
                                    {"fpvDrive", &LaunchSettings::fpvDrive, 0, 1},
                                    {"fpvLift", &LaunchSettings::fpvLift, 0, 1},
                                    {"fpvWash", &LaunchSettings::fpvWash, 0, 1},
                                    {"fpvRoll", &LaunchSettings::fpvRoll, 0, 1}};
    void resetExpert() {
        const LaunchSettings defaults;
        // Keep the open page, axis, flight plan and unrelated preferences.
        fpvCurve = defaults.fpvCurve;
        fpvMotor = fpvThrust = 100;
        for (auto &axis : gains)
            for (auto gain : axis)
                this->*gain = defaults.*gain;
        fpvAero = fpvPid = fpvDrive = fpvLift = fpvWash = fpvRoll = 1;
    }
    bool dynamicWorld() const { return engine && vkQuality != 0; }
    int cinemaScale() const {
        if (engine != vulkan)
            return 0;
        switch (vkQuality) {
        case Extreme110:
            return 110;
        case Extreme125:
            return 125;
        case Extreme150:
            return 150;
        default:
            return 0;
        }
    }
    bool cinematic() const { return cinemaScale() != 0; }
    bool balanced() const { return engine == vulkan && vkQuality == Balanced; }
    int &lastSite() { return map == 0 ? parisSite : map == 1 ? perthSite : lakeSite; }
    // Transient launch intent. Never serialized as part of the personal plan.
    enum Intro { None, Iena, Tunnel, Sprint };
    Intro intro = None;
    static constexpr const char *introArgs[] = {"", "iena", "tunnel", "sprint"};
    static Intro parseIntro(std::string_view word) {
        for (auto i : {Iena, Tunnel, Sprint})
            if (word == introArgs[i])
                return i;
        throw std::invalid_argument("Invalid first flight");
    }
    LaunchSettings firstFlight(Intro choice) const {
        auto copy = *this;
        if (choice == None)
            return copy;
        copy.intro = choice;
        copy.map = copy.trialSector = copy.mysteryStreet = 0;
        copy.streetId = copy.destination = -1;
        copy.trial = trialAt(0, choice == Iena ? 0 : louvrePad);
        copy.activity = choice == Sprint ? 3 : 0;
        copy.site = choice == Iena ? 0 : choice == Tunnel ? tunnelPad : louvrePad;
        copy.mode = choice == Sprint ? 4 : 0;
        copy.weather = copy.wind = copy.christmas = 0;
        copy.light = copy.hud = copy.camera = 1;
        if (copy.engine && choice == Tunnel && copy.vkQuality == Eco)
            copy.vkQuality = Balanced;
        if (copy.track && ((copy.track > 4) != copy.sportMusic()))
            copy.track = 0;
        copy.normalize();
        return copy;
    }
    // Mission constraints belong to the flight, not the saved free-flight plan.
    LaunchSettings forFlight() const {
        auto copy = *this;
        if (streetLaunch()) {
            copy.mode = 0;
            if (copy.track > 4)
                copy.track = 0;
        }
        if (mission()) {
            copy.site = departure();
            copy.mode = railMission(activity) ? 4 : 0;
            copy.weather = copy.wind = 0;
            copy.camera = copy.hud = 1;
            copy.light = activity == blueHour || activity == lastTrain ? 2 : 1;
            if (activity == parisMystery || activity == lastTrain) {
                copy.christmas = 0;
                copy.destination = -1;
            }
            // The moving train needs the animated city, which Eco disables.
            if (railMission(activity) && copy.vkQuality == Eco)
                copy.vkQuality = Balanced;
            if (copy.track && ((copy.track > 4) != copy.sportMusic()))
                copy.track = 0;
        }
        return copy;
    }
    int departure() const {
        if (activity == parisMystery)
            return mystery::places.at(mysteryId).site;
        if (activity == blueHour)
            return 1;
        return activity == 3 ? cityTrials[trial].site : activity == 2 ? 16 : activity ? 0 : site;
    }
    int openGLCamera() const { return camera == topDown ? 1 : camera; }
    bool supports(int a) const { return supports(a, engine); }
    bool supports(int a, int backend) const {
        if (a == 0 || a == 1 || (a == 3 && map < 2))
            return true;
        if (backend == vulkan)
            return (a == 2 || mission(a)) && map == 0;
        return (a == 4 && map == 2) || (a >= 5 && a <= 9);
    }
    bool sportMusic() const {
        return ((activity == 0 || activity == 4) && mode >= 3) || activity == 3 || railMission(activity);
    }
    void normalize() {
        if (!validMaxFps(maxFps))
            maxFps = 0;
        if (activity > lastTrain)
            activity = 0;
        for (auto &f : fields)
            this->*f.member = std::clamp(this->*f.member, f.lo, f.hi);
        // A confirmed personal point is also available for a Mystery. Only
        // an explicit choice replaces the default launch for the challenge.
        if (!hasStreet() || (activity && activity != parisMystery))
            streetId = -1;
        if (activity != parisMystery || streetId < 0)
            mysteryStreet = 0;
        if (destination >= 0 && size_t(destination) >= nav::places().size())
            destination = -1;
        if (site >= siteCounts[map])
            site = 0;
        if (map < 2 && cityTrials[trial].map != map) {
            trial = defaultTrial(map);
            trialSector = 0;
        }
        if (activity != 3)
            trialSector = 0;
        if (!supports(activity))
            activity = 0;
        if (!engine && renderer == gl)
            camera = openGLCamera();
        if ((engine && light == 0) || (!engine && map == 2 && light == 2))
            light = 1;
        if (map == 1 && weather == 2)
            weather = 1;
    }
    static LaunchSettings load(const std::filesystem::path &path = file) {
        LaunchSettings s;
        std::ifstream in(path);
        std::string line;
        bool hasRenderer = false, hasEngine = false;
        while (std::getline(in, line)) {
            auto at = line.find('=');
            if (at == std::string::npos)
                continue;
            for (const auto &f : fields) {
                if (std::string_view(line).substr(0, at) != f.key)
                    continue;
                int value = 0;
                const char *end = line.data() + line.size();
                auto r = std::from_chars(line.data() + at + 1, end, value);
                if (r.ec == std::errc{} && r.ptr == end && value >= f.lo && value <= f.hi &&
                    (f.member != &LaunchSettings::maxFps || validMaxFps(value))) {
                    s.*f.member = value;
                    hasRenderer |= f.member == &LaunchSettings::renderer;
                    hasEngine |= f.member == &LaunchSettings::engine;
                }
                break;
            }
        }
        // A pre-0.19 profile contains an explicit engine but no Auto setting.
        if (hasEngine && !hasRenderer)
            s.renderer = s.engine;
        s.normalize();
        return s;
    }
    bool rememberCamera(int choice, const std::filesystem::path &path = file) const {
        if (intro != None || !engine || mission() || choice == camera)
            return true;
        if (choice < 0 || choice > topDown || !std::ifstream(path))
            return false;
        // A second launcher might have changed other settings during this flight.
        auto latest = load(path);
        if (!latest.engine || latest.camera != camera)
            return true;
        latest.camera = choice;
        return latest.save(path);
    }
    bool save(const std::filesystem::path &path = file) const {
        auto s = *this;
        s.normalize();
        std::error_code ec;
        if (!path.parent_path().empty())
            std::filesystem::create_directories(path.parent_path(), ec);
        if (ec)
            return false;
        auto temp = path;
        temp += "." + std::to_string(getpid()) + ".tmp";
        std::ofstream out(temp);
        for (auto &f : fields)
            out << f.key << '=' << s.*f.member << '\n';
        out.close();
        if (out) {
            std::filesystem::rename(temp, path, ec);
            if (!ec)
                return true;
        }
        std::filesystem::remove(temp, ec);
        return false;
    }
};
} // namespace ik
