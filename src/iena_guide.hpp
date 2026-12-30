#pragma once
#include "sim.hpp"
#include "i18n.hpp"
#include <cstdio>

namespace ik::iena {
// Read the flight state only. The guide never supplies inputs or advances a gate.
enum class Step { None, Takeoff, Brake, Approach, Clear, Retry, Invite };
enum class RadioTakeoff { Locked, Ready, Armed };
enum class Motion { None, Climb, Hover, Descend, TurnLeft, TurnRight, SlideLeft, SlideRight, Forward };
struct Cue {
    Step step = Step::None;
    Motion motion = Motion::None;
    const char *title = "";
    const char *action = "";
    const char *hide = "";
    V target{};
    float progress = 0; // 0..4, including progress within the current step.
    char feedback[32]{};
    explicit operator bool() const { return step != Step::None; }

    void reading(double value, const char *unit) {
        std::snprintf(feedback, sizeof feedback, "%.1f %s", value, unit);
        if (!english)
            for (char &c : feedback)
                if (c == '.')
                    c = ',';
    }
};

inline Cue cue(const Flight &f, bool pad, bool xbox, bool mapped = false, bool azerty = !english,
               RadioTakeoff radio = RadioTakeoff::Locked) {
    if (!f.paris || f.departure != 0 || !f.freeFly || f.mode != GPS || f.rush.active || f.crashed || f.done ||
        (f.grounded && (f.started || (mapped && radio == RadioTakeoff::Locked))))
        return {};
    // A mapped radio may have any stick layout. Never assume a Mode 2 gamepad.
    // A connected pad and the keyboard can take over from one another at any time.
    pad = pad && !mapped;
    Cue c;
    c.hide = !pad   ? tr("G  Masquer", "G  Hide")
             : xbox ? tr("G ou LB + B   Masquer", "G or LB + B   Hide")
                    : tr("G ou L1 + Rond   Masquer", "G or L1 + Circle   Hide");
    if (f.iena.clearedAt >= 0.) {
        if (f.flying - f.iena.clearedAt > 12.)
            return {};
        c.step = Step::Invite;
        c.progress = 4;
        c.title = tr("Arche franchie   ·   Vol libre", "Arch cleared   ·   Free flight");
        c.action = !pad   ? tr("F4   Lancer le chrono Sport", "F4   Start the Sport trial")
                   : xbox ? tr("F4 ou LB + X   Chrono Sport", "F4 or LB + X   Sport trial")
                          : tr("F4 ou L1 + Carré   Chrono Sport", "F4 or L1 + Square   Sport trial");
        std::snprintf(c.feedback, sizeof c.feedback, tr("%d portes", "%d gates"),
                      cityTrials[trialAt(0, 0)].markCount());
        return c;
    }
    const auto p = f.a.p - ienaPier;
    const double along = glm::dot(p, upstream), side = glm::dot(p, acrossIena);
    if (along < -84. || along > 36. || std::abs(side) > 42. || p.y > 14. || f.flying > 180.)
        return {};
    const auto brake = mapped ? tr("Stabilise le drone", "Hold a steady hover")
                       : pad  ? tr("Relâche les touches ou les sticks", "Release the keys or both sticks")
                              : tr("Relâche les touches", "Release the keys");
    const bool nearPad = along < -30.;
    if (!f.started || (nearPad && !f.iena.lifted)) {
        c.step = Step::Takeoff;
        c.motion = Motion::Climb;
        c.title = tr("1/4   Décollage", "1/4   Takeoff");
        c.action = mapped && f.grounded
                       ? (radio == RadioTakeoff::Armed
                              ? tr("Drone armé · Gaz pour monter à 2 m", "Armed · Throttle up to 2 m")
                              : tr("Gaz pour monter à 2 m", "Throttle up to 2 m"))
                   : mapped ? tr("Monte à 2 m", "Climb to 2 m")
                   : pad    ? tr("Espace ou stick gauche en haut", "Space or left stick up")
                            : tr("Espace   Monte à 2 m", "Space   Climb to 2 m");
        const double startHeight = seinePad.y + foot;
        c.progress = float(sat((p.y - startHeight) / (1.95 - startHeight)));
        c.reading(p.y, "/ 2 m");
        return c;
    }
    if (nearPad && !f.iena.braked) {
        c.step = Step::Brake;
        c.motion = Motion::Hover;
        c.title = tr("2/4   Vol stationnaire", "2/4   Hover");
        c.action = brake;
        c.progress = 1.f + float(sat(f.iena.steady / .55));
        c.reading(glm::length(f.a.v), "m/s");
        return c;
    }
    const bool inside = f.iena.entrance != 0;
    if (!inside && along >= -16.) {
        // Past the entrance without a valid crossing. Never point back into the deck.
        c.step = Step::Retry;
        c.progress = 2;
        c.title = tr("Arche manquée", "Missed the arch");
        c.action = !pad   ? tr("R   Repartir du ponton", "R   Restart from the pontoon")
                   : xbox ? tr("R ou X   Repartir du ponton", "R or X   Restart from the pontoon")
                          : tr("R ou Carré   Repartir du ponton", "R or Square   Restart from the pontoon");
        c.reading(p.y, "m");
        return c;
    }

    // Follow either arch. Latch the side detected by the crossing under the bridge.
    const int arch = inside ? f.iena.entrance : (side > 4. ? 1 : -1);
    const double centre = arch * IenaCrossing::halfSpan;
    const double lead = std::clamp(along + 25., -16., 21.);
    c.target = ienaPier + centre * acrossIena + 2.4 * up + lead * upstream;
    c.step = inside ? Step::Clear : Step::Approach;
    c.title = inside     ? tr("4/4   Sortie du pont", "4/4   Bridge exit")
              : arch < 0 ? tr("3/4   Arche de gauche", "3/4   Left arch")
                         : tr("3/4   Arche de droite", "3/4   Right arch");
    const double distance = (inside ? 16. : -16.) - along;
    c.progress =
        inside ? 3.f + float(sat(1. - distance / 32.))
               : 2.f + float(sat(1. - (distance + std::abs(side - centre)) / (36. + IenaCrossing::halfSpan)));

    // Give just one correction. Stop short of the pier, then align in the
    // drone's own frame. Anticipate the GPS braking distance on stick release.
    const V nose = Flight::flatForward(f.a.q);
    const V right = glm::cross(nose, up);
    const double bearing = std::atan2(glm::dot(upstream, right), glm::dot(upstream, nose));
    const double lateral = glm::dot(c.target - f.a.p - .33 * f.a.v, right);
    const double speed = glm::dot(f.a.v, upstream);
    const bool unsafe = std::abs(side - centre) > 10. || p.y < 1.45 || p.y > 3.6;
    if (!inside && unsafe && speed > 1.5 && distance < speed * 1.6) {
        c.motion = Motion::Hover;
        c.title = tr("3/4   Freine avant le pont", "3/4   Brake before the bridge");
        c.action = brake;
        c.reading(speed, "m/s");
    } else if (p.y > 3.6 || p.y < 1.45) {
        const bool high = p.y > 3.6;
        c.motion = high ? Motion::Descend : Motion::Climb;
        if (high)
            c.action = mapped ? tr("Descends vers 2,5 m", "Descend to 2.5 m")
                       : pad  ? tr("Ctrl ou stick gauche en bas", "Ctrl or left stick down")
                              : tr("Ctrl   Descends vers 2,5 m", "Ctrl   Descend to 2.5 m");
        else
            c.action = mapped ? tr("Monte vers 2,5 m", "Climb to 2.5 m")
                       : pad  ? tr("Espace ou stick gauche en haut", "Space or left stick up")
                              : tr("Espace   Monte vers 2,5 m", "Space   Climb to 2.5 m");
        c.reading(p.y, tr("/ 2,5 m", "/ 2.5 m"));
    } else if (std::abs(bearing) > .35) {
        c.motion = bearing < 0. ? Motion::TurnLeft : Motion::TurnRight;
        if (bearing < 0.)
            c.action = mapped   ? tr("Pivote à gauche", "Turn left")
                       : pad    ? (azerty ? tr("A ou stick gauche à gauche", "A or left stick left")
                                          : tr("Q ou stick gauche à gauche", "Q or left stick left"))
                       : azerty ? tr("A   Pivote à gauche", "A   Turn left")
                                : tr("Q   Pivote à gauche", "Q   Turn left");
        else
            c.action = mapped ? tr("Pivote à droite", "Turn right")
                       : pad  ? tr("E ou stick gauche à droite", "E or left stick right")
                              : tr("E   Pivote à droite", "E   Turn right");
        std::snprintf(c.feedback, sizeof c.feedback, "%.0f°", glm::degrees(std::abs(bearing)));
    } else if (std::abs(lateral) > 2.5) {
        c.motion = lateral < 0. ? Motion::SlideLeft : Motion::SlideRight;
        if (lateral < 0.)
            c.action = mapped ? tr("Décale-toi à gauche", "Move left")
                       : pad  ? tr("Flèche gauche ou stick droit à gauche", "Left arrow or right stick left")
                              : tr("Flèche gauche   Décale-toi", "Left arrow   Move left");
        else
            c.action = mapped ? tr("Décale-toi à droite", "Move right")
                       : pad ? tr("Flèche droite ou stick droit à droite", "Right arrow or right stick right")
                             : tr("Flèche droite   Décale-toi", "Right arrow   Move right");
        c.reading(std::abs(lateral), "m");
    } else {
        c.motion = Motion::Forward;
        c.action = mapped ? tr("Avance sous le pont", "Fly under the bridge")
                   : pad  ? tr("Flèche haut ou stick droit en haut", "Up arrow or right stick forward")
                          : tr("Flèche haut   Avance", "Up arrow   Fly forward");
        std::snprintf(c.feedback, sizeof c.feedback,
                      inside ? tr("Sortie %.0f m", "Exit %.0f m") : tr("Entrée %.0f m", "Entry %.0f m"),
                      std::ceil(distance));
    }
    return c;
}

// Keep the card and its four progress segments identical in both renderers.
template <class Painter> void drawCard(Painter &d, const Cue &c, float x, float h) {
    using Color = glm::vec4;
    constexpr Color ink{.018f, .063f, .095f, .9f}, white{1, .991f, .95f, 1}, pale{.74f, .813f, .86f, 1},
        mint{.41f, .951f, .848f, 1}, amber{1, .68f, .32f, 1};
    const auto tone =
        c.step == Step::Retry || (c.step == Step::Approach && c.motion == Motion::Hover) ? amber : mint;
    auto text = [&](const char *s, float left, float y, float pt, Color tint, float align = 0) {
        if constexpr (requires { d.v; })
            d.label(s, left, y, pt, tint, 1, 0, align);
        else
            d.label(s, left, y, pt, tint, 1, align);
    };
    d.box(x - 240, h - 116, 480, 92, ink);
    d.box(x - 240, h - 116, 3, 92, tone);
    text(c.title, x - 220, h - 91, 14, tone);
    text(c.hide, x + 220, h - 91, 12, pale, 1);
    text(c.action, x - 220, h - 63, 16, white);
    text(c.feedback, x + 220, h - 63, 14, tone, 1);
    for (int i = 0; i < 4; ++i) {
        const float left = x - 220 + 112 * i;
        d.box(left, h - 44, 104, 4, {.18f, .26f, .31f, 1});
        if (c.progress > i)
            d.box(left, h - 44, 104 * std::min(c.progress - i, 1.f), 4, tone);
    }
}
} // namespace ik::iena
