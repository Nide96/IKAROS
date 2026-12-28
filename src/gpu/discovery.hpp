#pragma once
#include "gpu/pilot.hpp"
#include "iena_guide.hpp"
#include <fstream>
#include <string>

namespace ik::gpu::discovery {
inline void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

// The course exercises the normal input and save paths on a throwaway profile.
// Always bind the test device explicitly, never a player's plugged-in pad.
struct VirtualPad {
    Pilot &p;
    SDL_JoystickID id{};
    SDL_Joystick *js{};
    explicit VirtualPad(Pilot &pilot) : p(pilot) {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_DEVICE, "");
        check(SDL_InitSubSystem(SDL_INIT_GAMEPAD), "Initialisation du simulateur de manette");
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.name = "IKAROS 0.54 test";
        desc.naxes = 6;
        desc.nbuttons = 16;
        id = SDL_AttachVirtualJoystick(&desc);
        check(id && SDL_IsJoystickVirtual(id) && p.radio.open(id), "Manette virtuelle indisponible");
        js = SDL_GetGamepadJoystick(p.radio.dev);
        p.radio.cal.expo = 0.;
        p.radio.cal.dead = .01;
        for (int axis : {SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER})
            check(SDL_SetJoystickVirtualAxis(js, axis, -32768), "Gâchette virtuelle");
    }
    ~VirtualPad() {
        p.radio.close();
        SDL_DetachVirtualJoystick(id);
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    }
    void sample(Sticks input = {}, double dt = 1. / 60.) {
        const double raw[] = {input.yaw, -input.gas, input.roll, -input.pitch};
        for (int i = 0; i < 4; ++i) {
            double v = raw[i];
            if (v)
                v = .99 * v + std::copysign(.01, v);
            check(SDL_SetJoystickVirtualAxis(js, i, Sint16(std::lround(32767. * v))), "Axe virtuel");
        }
        SDL_UpdateJoysticks();
        p.advance(dt);
        check(!p.paused && p.radio.dev && SDL_GetGamepadID(p.radio.dev) == id, "Perte de la manette virtuelle");
    }
    void press(SDL_GamepadButton button) {
        SDL_Event e{};
        e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        e.gbutton.which = id;
        e.gbutton.button = button;
        p.event(e);
    }
};

inline void key(Pilot &p, SDL_Keycode code) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = code;
    p.event(e);
}

template <class Frame>
void scenario(Pilot &p, Frame present) {
    auto &f = p.f;
    check(!p.demo && !p.paused && f.paris && !f.departure && f.mode == GPS && f.grounded &&
          p.hud && p.ienaGuide && p.viewId() == 1 && !p.weather && p.lighting == 1 && p.traffic,
          "Plan initial différent du profil de découverte");
    f.env.breeze = false;
    auto frame = [&](const std::string &name = "") {
        check(!f.crashed && !p.paused && !p.quit, "Vol de découverte interrompu");
        present(name);
        p.studyFrame();
    };
    frame("sol");
    using enum iena::Step;
    auto guide = [&] { return iena::cue(f, false, false).step; };
    check(guide() == Takeoff, "Guide de décollage absent");
    for (int i = 0; i < 180 && !f.iena.lifted; ++i) {
        p.advanceSticks({.37, 0., 0., 0.}, 8);
        frame();
    }
    check(guide() == Brake, "Freinage absent");
    frame("freinage");
    for (int i = 0; i < 300 && !f.iena.braked; ++i) {
        p.advanceSticks({}, 8);
        frame();
    }
    check(guide() == Approach, "Trajectoire sous le pont absente");
    frame("approche");
    int under = 0;
    for (int i = 0; i < 2700 && f.iena.clearedAt < 0.; ++i) {
        p.advanceSticks(f.quayTutor(), 8);
        if (f.iena.entrance && under < 6) {
            check(guide() == Clear, "Fin de traversée absente");
            frame("arche-" + std::to_string(++under));
        } else
            frame();
    }
    check(under == 6 && f.iena.clearedAt >= 0. && guide() == Invite && f.mode == GPS,
          "Arche GPS ou invitation au Sport absente");
    frame("invitation");
    std::cout << "GPS physics = " << f.flying << std::endl;
    VirtualPad pad(p);
    key(p, SDLK_F4);
    check(f.rush.active && f.rush.course == trialAt(0, 0) && f.mode == SPORT && !p.race.assisted,
          "Chrono Iéna inaccessible");
    frame("chrono");
    const auto finish = [&] {
        pad.sample({}, 0.);
        for (int i = 0; i < 3600 && !p.trialFinished(); ++i) {
            const auto &track = f.rush.route();
            const auto delta = track.gates[f.rush.next] - f.a.p;
            const double roll = .12 * glm::dot(delta, track.right()) - .035 * glm::dot(f.a.v, track.right());
            pad.sample({clamp(.38 * delta.y - .077 * f.a.v.y, -.75, .75), 0.,
                        clamp(roll, -.65, .65), .74});
            frame();
        }
        check(f.done && f.rush.complete() && !f.drillMiss, "Chrono Iéna non terminé");
    };
    finish();
    check(p.race.saved && p.race.record, "Record de contrôle absent");
    const auto best = f.rush.split;
    std::cout << "Sport physics = " << f.flying << std::endl;
    frame("bilan");
    pad.press(SDL_GAMEPAD_BUTTON_SOUTH);
    check(!p.trialFinished() && !f.rush.first && !p.race.assisted, "Relance du bilan impossible");
    frame("relance");
    pad.sample({}, 0.);
    for (int i = 0; i < 180 && !p.trialFinished(); ++i) {
        pad.sample({0., 0., 0., -.75});
        frame();
    }
    check(f.drillMiss && !p.race.assisted, "Porte manquée non détectée");
    frame("manque");
    pad.press(SDL_GAMEPAD_BUTTON_WEST);
    check(p.race.assisted && !f.rush.first, "Premier secteur hors classement absent");
    frame("secteur");
    finish();
    check(!p.race.record && p.race.personal.best.split == best, "Entraînement classé");
    frame("hors-classement");
    key(p, SDLK_RETURN);
    check(!p.race.assisted && !f.rush.first && !p.trialFinished(), "Reprise clavier incorrecte");
    frame("retour-chrono");
    key(p, SDLK_F4);
    check(!f.rush.active && f.mode == GPS && !f.departure && guide() == Takeoff, "Retour GPS impossible");
    frame("retour-gps");
}
} // namespace ik::gpu::discovery

namespace ik::gpu::discovery {
template <class Game, class Qualify>
void render(Game &game, const char *version, Qualify qualify) {
    auto &d = game.d;
    auto &draw = game.draw;
    const auto active = [&] {
        SDL_Event e{};
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Découverte interrompue");
        const auto flags = SDL_GetWindowFlags(d.window);
        return (flags & SDL_WINDOW_FULLSCREEN) && SDL_GetKeyboardFocus() == d.window &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED));
    };
    check(!d.offscreen && draw.medium && draw.taa && draw.samples == SDL_GPU_SAMPLECOUNT_4 &&
          draw.budget.profile == Budget::Balanced && !game.maxFps, "Profil de découverte incorrect");
    SDL_RaiseWindow(d.window);
    SDL_HideCursor();
    const auto deadline = SDL_GetTicks() + 30000;
    while (!active()) {
        check(SDL_GetTicks() < deadline, "Fenêtre de découverte absente");
        game.frame(true, {}, true);
        SDL_Delay(50);
    }
    for (int i = 0; i < 32; ++i)
        check(game.frame(true, {}, true), "Préparation du pont impossible");
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Iéna");
    d.verify(true);
    study::note("vulkan");
    int frames = 0;
    scenario(game.pilot, [&](const std::string &shot) {
        const auto file = shot.empty() ? "" : "captures/" + shot + ".png";
        check(active() && game.frame(true, file, true), "Fenêtre de découverte inactive");
        ++frames;
    });
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du vol à Iéna");
    study::note("stop");
    qualify(active);
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du test Équilibré");
    d.verify(true);
    std::cout << "IKAROS = " << version << "\nProtocol = decouverte-v1\nVideo = " << d.video
              << "\nRenderer = " << d.renderer << "\nDriver = " << d.driver << "\nFrames = " << frames
              << "\nResolution = 1920x1200\nProfile = Balanced\nController = virtual\n" << std::flush;
}
} // namespace ik::gpu::discovery
