#pragma once
#include "i18n.hpp"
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
    static constexpr int startupFailure = 75;
    int renderer = automatic;
    int language = 0, engine = 1, map = 0, site = 0, activity = 0, mode = 0, camera = 1;
    int parisSite = 0, perthSite = 0, lakeSite = 0;
    int vkQuality = 1, glQuality = 3, scale = 100, dynamicScale = 1, taa = 1, light = 1, weather = 3;
    int christmas = 1, fullscreen = 0, vsync = 1, hud = 1, fps = 0, wind = 1;
    int volume = 72, musicVolume = 75, music = 0, track = 0, muted = 0, rumble = 1, adaptive = 0;
    static constexpr const char *file = "local/launcher.cfg";
    static constexpr int siteCounts[]{19, 6, 2};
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
                                    {"site", &LaunchSettings::site, 0, 18},
                                    {"parisSite", &LaunchSettings::parisSite, 0, siteCounts[0] - 1},
                                    {"perthSite", &LaunchSettings::perthSite, 0, siteCounts[1] - 1},
                                    {"lakeSite", &LaunchSettings::lakeSite, 0, siteCounts[2] - 1},
                                    {"activity", &LaunchSettings::activity, 0, 9},
                                    {"mode", &LaunchSettings::mode, 0, 4},
                                    {"camera", &LaunchSettings::camera, 0, topDown},
                                    {"vkQuality", &LaunchSettings::vkQuality, 0, 2},
                                    {"glQuality", &LaunchSettings::glQuality, 0, 3},
                                    {"scale", &LaunchSettings::scale, 50, 125},
                                    {"dynamicScale", &LaunchSettings::dynamicScale, 0, 1},
                                    {"taa", &LaunchSettings::taa, 0, 1},
                                    {"light", &LaunchSettings::light, 0, 2},
                                    {"weather", &LaunchSettings::weather, 0, 3},
                                    {"christmas", &LaunchSettings::christmas, 0, 1},
                                    {"fullscreen", &LaunchSettings::fullscreen, 0, 1},
                                    {"vsync", &LaunchSettings::vsync, 0, 1},
                                    {"hud", &LaunchSettings::hud, 0, 1},
                                    {"fps", &LaunchSettings::fps, 0, 1},
                                    {"wind", &LaunchSettings::wind, 0, 1},
                                    {"volume", &LaunchSettings::volume, 0, 100},
                                    {"musicVolume", &LaunchSettings::musicVolume, 0, 100},
                                    {"music", &LaunchSettings::music, 0, 2},
                                    {"track", &LaunchSettings::track, 0, 8},
                                    {"muted", &LaunchSettings::muted, 0, 1},
                                    {"rumble", &LaunchSettings::rumble, 0, 1},
                                    {"adaptive", &LaunchSettings::adaptive, 0, 1}};
    bool dynamicWorld() const { return engine && vkQuality != 0; }
    int &lastSite() { return map == 0 ? parisSite : map == 1 ? perthSite : lakeSite; }
    int departure() const { return activity == 2 || activity == 3 ? 16 : activity ? 0 : site; }
    int openGLCamera() const { return camera == topDown ? 1 : camera; }
    bool supports(int a) const { return supports(a, engine); }
    bool supports(int a, int backend) const {
        if (a == 0 || a == 1)
            return true;
        if (backend == vulkan)
            return a == 2 && map == 0;
        return (a == 3 && map == 0) || (a == 4 && map == 2) || (a >= 5 && a <= 9);
    }
    bool sportMusic() const { return ((activity == 0 || activity == 4) && mode >= 3) || activity == 3; }
    void normalize() {
        for (auto &f : fields)
            this->*f.member = std::clamp(this->*f.member, f.lo, f.hi);
        if (site >= siteCounts[map])
            site = 0;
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
                if (r.ec == std::errc{} && r.ptr == end && value >= f.lo && value <= f.hi) {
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
        if (!engine || choice == camera)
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
