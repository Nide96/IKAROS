#pragma once
#include "launch_fpv.hpp"
#include "session.hpp"

namespace ik {
static_assert(LaunchSettings::siteCounts[0] == parisSites.size() &&
              LaunchSettings::siteCounts[1] == perthSites.size() &&
              LaunchSettings::siteCounts[2] == alpineSites.size());

// A configured launch starts after the hardware profile and saved workshop
// have loaded. Only override settings that belong to the launcher.
inline void launchOpenGL(Session &g, LaunchSettings s) {
    // The launcher retries with the original Vulkan settings. Translate a
    // private copy so a driver failure never changes the next launch.
    const bool fallback = s.engine == LaunchSettings::vulkan && s.renderer == LaunchSettings::automatic;
    const bool vertical = fallback && s.map != 2 && s.activity != 3 && s.camera == LaunchSettings::topDown;
    const bool rivoliDemo = fallback && s.map == 0 && s.activity == 2;
    if (fallback) {
        s.renderer = s.engine = LaunchSettings::gl;
        if (rivoliDemo) {
            // The OpenGL Rivoli activity is a race. Start at the demo's pad
            // in free flight instead of entering a timed event unprompted.
            s.site = s.departure();
            s.activity = 0;
        }
        s.normalize();
    }
    if (s.engine != LaunchSettings::gl || !s.supports(s.activity))
        throw std::runtime_error(tr("Activité OpenGL indisponible", "Unavailable OpenGL activity"));

    g.fromLauncher = s.activity != 9;
    g.trialGhost = s.trialGhost;
    g.f.launchAcro = s.activity <= 1 || s.activity == 8 ? launchFpv(s, g.initial) : std::nullopt;
    g.fullscreen = s.fullscreen;
    g.showFps = s.fps;
    g.hud = s.hud;
    g.navigation.configure(s.map == 0 && s.activity == 0, s.destination);
    g.camera = s.openGLCamera();
    g.f.env.breeze = s.wind;
    g.r.weather = s.weather;
    g.r.cityLight = s.light;
    g.r.alpineLight = s.light != 0;
    g.pacing.automatic = g.pacing.riverAuto = s.dynamicScale;
    g.sound.track.music = Music(s.music);
    g.sound.track.musicGain = .01 * s.musicVolume;
    if (s.track)
        g.sound.track.firstTrack(s.track);
    else
        g.sound.track.player.shuffle(uint32_t(SDL_GetPerformanceCounter()), s.sportMusic());
    g.volume = .01 * s.volume;
    g.muted = s.muted;
    g.radio.enableRumble = s.rumble;
    g.adaptiveRequested = s.adaptive;
    g.radio.adaptive = g.adaptiveRequested && g.radio.sony;

    switch (s.activity) {
    case 0:
        g.reset(true, false, -1, s.map != 2, s.map == 0);
        g.chooseDeparture(s.site, Mode(s.mode));
        break;
    case 1:
        // The three autopilots all start from their own default pad in GPS.
        g.reset(s.map != 2, true, -1, s.map != 2, s.map == 0);
        break;
    case 3:
        g.startTrial(cityTrials.at(s.trial).map == s.map ? s.trial : defaultTrial(s.map), s.trialSector);
        break;
    case 4:
        g.reset();
        g.f.select(Mode(s.mode));
        break;
    case 5:
        g.open(Page::School);
        break;
    case 6:
        g.open(Page::Workshop);
        break;
    case 7:
        g.box();
        break;
    case 8:
        g.open(Page::Config);
        break;
    case 9:
        break; // Classic title menu with all its original navigation.
    }
    if (vertical) {
        // OpenGL supports the vertical camera only in cities, via V after
        // reset. Its camera index 3 would enter photo mode.
        g.beforeVertical = g.camera;
        g.camera = 4;
    }
    if (fallback)
        g.flash(rivoliDemo ? tr("OpenGL / Rivoli en vol libre", "OpenGL / Rivoli free flight")
                           : tr("Vulkan indisponible / OpenGL", "Vulkan unavailable / OpenGL"));
    else if (s.track && g.sound.stream && !s.muted && s.volume && s.musicVolume &&
             g.sound.track.music != Music::Off && g.page == Page::Fly && g.hud)
        g.announceTrack();
}
} // namespace ik
