#pragma once
#include "sim.hpp"
#include "i18n.hpp"

namespace ik::iena {
// One prompt at a time. This is navigation feedback only, independent of
// the pilot's inputs, the 37-beacon lap and the timed Sport challenge.
enum class Step { None, Takeoff, Brake, Approach, Clear, Invite };
struct Cue {
    Step step = Step::None;
    const char *title = "";
    const char *action = "";
    const char *hide = "";
    V target{};
    explicit operator bool() const { return step != Step::None; }
};

inline Cue cue(const Flight &f, bool pad, bool xbox) {
    if (!f.paris || f.departure != 0 || !f.freeFly || f.mode != GPS || f.rush.active || f.crashed || f.done ||
        (f.started && f.grounded))
        return {};
    const auto hide = !pad   ? tr("G  Masquer", "G  Hide")
                      : xbox ? tr("LB + B  Masquer", "LB + B  Hide")
                             : tr("L1 + Rond  Masquer", "L1 + Circle  Hide");
    if (f.iena.clearedAt >= 0.) {
        if (f.flying - f.iena.clearedAt > 12.)
            return {};
        return {Step::Invite, tr("Arche franchie", "Arch cleared"),
                !pad ? tr("Vol libre    ou    F4  Défi Sport", "Keep flying    or    F4  Sport trial")
                : xbox
                    ? tr("Vol libre    ou    LB + X  Défi Sport", "Keep flying    or    LB + X  Sport trial")
                    : tr("Vol libre    ou    L1 + Carré  Défi Sport",
                         "Keep flying    or    L1 + Square  Sport trial"),
                hide};
    }
    const auto p = f.a.p - ienaPier;
    const double along = glm::dot(p, upstream), side = glm::dot(p, acrossIena);
    if (along < -84. || along > 17. || std::abs(side) > 42. || p.y > 14. || f.flying > 180.)
        return {};
    const bool nearPad = along < -30. && f.flying < 12.;
    if (!f.started || (nearPad && p.y < 1.95 && !f.iena.lifted))
        return {Step::Takeoff, tr("1/3   Décollage", "1/3   Takeoff"),
                pad ? tr("Stick gauche en haut jusqu’à 2 m", "Left stick up to 2 m")
                    : tr("Espace   Monter à 2 m", "Space   Climb to 2 m"),
                hide};
    if (nearPad && !f.iena.braked)
        return {Step::Brake, tr("2/3   Vol stationnaire", "2/3   Hover"),
                pad ? tr("Relâche les sticks pour freiner", "Release both sticks to brake")
                    : tr("Relâche les touches pour freiner", "Release the controls to brake"),
                hide};
    // Default to the left arch, in the same direction as the beacon lap.
    // Once the pilot steers right, follow that choice through the other arch.
    const bool inside = f.iena.entrance != 0;
    const int arch = inside ? f.iena.entrance : (side > 4. ? 1 : -1);
    const double centre = arch * IenaCrossing::halfSpan;
    // Look ahead through the opening instead of jumping to a new marker at the threshold.
    const double lead = std::clamp(along + 25., -16., 21.);
    const V target = ienaPier + centre * acrossIena + 2.4 * up + lead * upstream;
    const auto title = inside ? tr("3/3   Sortie du pont", "3/3   Bridge exit")
                              : tr("3/3   Sous le pont", "3/3   Under the bridge");
    const auto action =
        p.y > 3.6    ? (pad ? tr("Stick gauche en bas vers 2,5 m", "Left stick down to 2.5 m")
                            : tr("Ctrl   Redescendre vers 2,5 m", "Ctrl   Descend to 2.5 m"))
        : p.y < 1.45 ? (pad ? tr("Stick gauche en haut vers 2,5 m", "Left stick up to 2.5 m")
                            : tr("Espace   Remonter vers 2,5 m", "Space   Climb to 2.5 m"))
        : std::abs(side - centre) > 5.
            ? (pad ? tr("Stick droit   Vise le centre de l’arche", "Right stick   Aim for the arch centre")
                   : tr("Flèches   Vise le centre de l’arche", "Arrow keys   Aim for the arch centre"))
        : pad ? tr("Stick droit   Traverse entre 2 et 3 m", "Right stick   Fly through at 2 to 3 m")
              : tr("Flèches   Traverse entre 2 et 3 m", "Arrow keys   Fly through at 2 to 3 m");
    return {inside ? Step::Clear : Step::Approach, title, action, hide, target};
}
} // namespace ik::iena
