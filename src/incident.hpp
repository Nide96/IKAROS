#pragma once
#include "sim.hpp"
#include "i18n.hpp"
#include <string>

namespace ik {
// Build once, from the final simulation state. Neither renderer needs to
// decide anew whether an attempt was valid or a gate was crossed.
struct Incident {
    std::string reason, advice;
    int gate = 0;
    double speed = 0., offset = 0.; // km/h and metres outside the aperture

    // Where the centre crossed the gate plane, in radii, viewed along the course.
    // These are gate coordinates, never a suggested stick amplitude.
    double gateX = 0., gateY = 0.;

    struct Cue {
        const char *where;
        const char *action;
    };
    Cue gateCue() const {
        if (std::abs(gateY) > std::abs(gateX))
            return gateY > 0. ? Cue{tr("Trop haut.", "Too high."),
                                    tr("Descends avant la porte.", "Descend before the gate.")}
                              : Cue{tr("Trop bas.", "Too low."),
                                    tr("Monte avant la porte.", "Climb before the gate.")};
        return gateX > 0. ? Cue{tr("Trop à droite.", "Too far right."),
                                tr("Vise plus à gauche.", "Aim further left.")}
                          : Cue{tr("Trop à gauche.", "Too far left."),
                                tr("Vise plus à droite.", "Aim further right.")};
    }

    Incident() = default;
    explicit Incident(const Flight &f, const V *previous = nullptr)
        : reason(causeText(f.cause)), speed(3.6 * glm::length(f.a.v)) {
        if (f.rush.active && !f.rush.complete())
            gate = f.rush.nextMark() + 1;
        if (f.cause == "Porte manquée") {
            advice = tr("Aligne-toi plus tôt sur le centre de la porte.",
                        "Line up with the centre of the gate earlier.");
            if (!gate || !previous)
                return;
            // Use the very same crossing plane as TrialClock::advance, even
            // for intermediate, untimed gates on a winding course.
            const auto &track = f.rush.route();
            const V centre = track.mark(gate - 1), axis = track.markNormal(gate - 1);
            const double from = glm::dot(*previous - centre, axis), to = glm::dot(f.a.p - centre, axis);
            if (from >= 0. || to < 0.)
                return;
            const V miss = glm::mix(*previous, f.a.p, -from / (to - from)) - centre;
            offset = std::max(0., glm::length(miss) - track.markRadius(gate - 1));
            if (offset <= 0. || horiz(axis) < .001)
                return;
            const V right = glm::normalize(glm::cross(axis, up));
            const double x = glm::dot(miss, right), y = glm::dot(miss, glm::cross(right, axis));
            if (const auto radius = track.markRadius(gate - 1); radius > 0.) {
                gateX = x / radius;
                gateY = y / radius;
            }
            const auto cue = gateCue();
            advice = std::string(cue.where) + " " + cue.action;
        } else if (f.inWater() || f.cause == "Chute dans un bassin")
            advice = tr("Reprends de la hauteur avant de survoler l’eau.",
                        "Gain altitude before flying over water.");
        else if (f.cause == "Atterrissage avant l’arrivée" || f.cause == "Posé dans la galerie")
            advice = tr("Reste en vol jusqu’à la dernière porte.", "Stay airborne through the final gate.");
        else if (f.cause == "Sortie du parcours" && f.rush.active && f.rush.route().tunnel()) {
            // Leaving the tunnel's vertical corridor can end a perfectly
            // straight run. Use the judge's local centreline, including ramps.
            const auto pose = tuileries_trial::project(f.a.p);
            const double width = f.rush.route().halfWidth;
            if (pose.outside(width) && pose.lateral2 <= sq(width))
                advice = pose.height > 0. ? tr("Trop haut. Redescends dans l’axe du tunnel.",
                                               "Too high. Descend to the tunnel centreline.")
                                          : tr("Trop bas. Remonte dans l’axe du tunnel.",
                                               "Too low. Climb to the tunnel centreline.");
            else
                advice = tr("Suis l’axe du tunnel vers la prochaine porte.",
                            "Follow the tunnel centreline towards the next gate.");
        } else if (f.drillMiss)
            advice = tr("Suis les portes dans l’ordre sans faire demi-tour.",
                        "Follow the gates in order without turning back.");
        else if (f.cause == "Atterrissage brutal" || f.cause == "Attitude instable" ||
                 f.cause == "Appui insuffisant")
            advice =
                tr("Stabilise le drone et ralentis la descente.", "Level the drone and slow your descent.");
        else if (f.cause.starts_with("Limite"))
            advice = tr("Fais demi-tour avant la limite de la zone.", "Turn back before the area boundary.");
        else
            advice = tr("Freine plus tôt et laisse de la marge à l’obstacle.",
                        "Brake earlier and leave more room around the obstacle.");
    }
};
} // namespace ik
