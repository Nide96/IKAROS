#pragma once
#include "flight_foley.hpp"
#include "flight_music.hpp"
#include "soundscape.hpp"

namespace ik {
enum class Listening { Raw, Menu, Pilot, Demo, Replay, Crash };
enum class Music { Auto, Off, Constant };
inline const char *musicLabel(Music m) {
    return m == Music::Off ? "Coupée" : m == Music::Constant ? "Constante" : "Adaptative";
}

// Only the live players opt in. Legacy video exports have their own time
// base and music track and must continue to receive a clean effects bus.
struct Soundtrack {
    Listening scene = Listening::Raw;
    Music music = Music::Auto;
    FlightMusic player;
    Soundscape field;
    FlightFoley cues;
    double level = 0, target = 0, surroundings = 0, fieldTarget = 0;
    double musicGain = 1.;
    bool energetic = false;
    bool airborne = false, compare = false;
    int passed = 0, screen = 0, focus = 0;
    Mode lastMode = GPS;

    const char *trackName() const { return player.name(); }
    void firstTrack(int number) { player.firstTrack(number); }
    void nextTrack() {
        if (music != Music::Off)
            player.next(energetic);
    }
    void cycleMusic() {
        music = music == Music::Auto ? Music::Off : music == Music::Off ? Music::Constant : Music::Auto;
    }
    void interrupt() {
        // Freeze the musical timeline on pause. Never replay a queued
        // mechanical transient after a restart or an audio-device loss.
        cues.reset();
        compare = false;
        surroundings = 0;
        field.reset();
    }
    void prepare(const Flight &f, Listening next, F2 sky = F2(0), int page = 0, int selection = 0,
                 bool dynamic = false) {
        const bool menu = next == Listening::Menu;
        const bool crash = next == Listening::Crash;
        const bool inAir = !f.grounded && !f.crashed;
        const bool pilot = next == Listening::Pilot;
        if (scene == Listening::Raw)
            cues.trigger(FlightFoley::Boot);
        else if (crash || !compare) {
            if (scene != next)
                cues.reset();
        } else if ((menu || scene == Listening::Menu) && (scene != next || page != screen))
            cues.trigger(FlightFoley::Select);
        else if (menu && selection != focus)
            cues.trigger(FlightFoley::Move);
        else if (pilot && scene == next) {
            if (inAir != airborne)
                cues.trigger(inAir ? FlightFoley::Takeoff : FlightFoley::Land);
            if (lastMode != f.mode)
                cues.trigger(FlightFoley::ModeSwitch);
            if (f.passed > passed)
                cues.trigger(FlightFoley::Gate);
        } else if (next == Listening::Demo && scene == next && f.passed > passed)
            cues.trigger(FlightFoley::Gate);
        compare = true;
        airborne = inAir;
        passed = f.passed;
        lastMode = f.mode;
        screen = page;
        focus = selection;
        scene = next;
        // A held replay or a crash remains intelligible even with music
        // set to constant. Camera cuts don't re-articulate the first chord.
        const bool score = !crash && next != Listening::Replay && music != Music::Off;
        const bool calm = menu || !inAir;
        const bool sport = f.mode == SPORT || f.mode == ACRO;
        if (!crash && next != Listening::Replay)
            energetic = sport && !menu;
        target = !score                     ? 0.
                 : music == Music::Constant ? 1.06
                 : calm                     ? .91
                 : next == Listening::Demo  ? .83
                                            : (sport ? .53 : .68) - .13 * sm(4., 22., horiz(f.a.v));
        target *= musicGain;
        fieldTarget = crash ? 0. : menu ? .30 : .72;
        if (!crash) {
            field.prepare(f, sky.x, sky.y, airborne, dynamic);
            fieldTarget *= 1. - .82 * field.echo.tunnel;
        }
    }
    void mix(double &l, double &r) {
        const bool crash = scene == Listening::Crash;
        level += (target - level) * (target == 0 ? .00135 : target < level ? .00011 : .000044);
        surroundings += (fieldTarget - surroundings) * (crash ? .0013 : .00028);
        double pl = 0, pr = 0, al = 0, ar = 0;
        // Pause the part once inaudible, including when music is switched off.
        if (level > 1.e-6 || target != 0)
            player.mix(pl, pr, energetic, scene == Listening::Pilot && airborne && music == Music::Auto);
        else
            level = 0;
        if (surroundings > 1.e-6) {
            field.reflect(l, r);
            field.mix(al, ar);
        } else if (!fieldTarget)
            surroundings = 0;
        l += pl * level + al * surroundings;
        r += pr * level + ar * surroundings;
        cues.mix(l, r);
    }
};
} // namespace ik
