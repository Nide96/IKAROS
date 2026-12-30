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
            if (std::abs(y) > std::abs(x))
                advice = y > 0. ? tr("Trop haut. Descends avant la porte.", "Too high. Descend before the gate.")
                                : tr("Trop bas. Monte avant la porte.", "Too low. Climb before the gate.");
            else
                advice = x > 0. ? tr("Trop à droite. Vise plus à gauche.", "Too far right. Aim further left.")
                                : tr("Trop à gauche. Vise plus à droite.", "Too far left. Aim further right.");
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
            advice = tr("Stabilise le drone et ralentis la descente.",
                        "Level the drone and slow your descent.");
        else if (f.cause.starts_with("Limite"))
            advice = tr("Fais demi-tour avant la limite de la zone.", "Turn back before the area boundary.");
        else
            advice = tr("Freine plus tôt et laisse de la marge à l’obstacle.",
                        "Brake earlier and leave more room around the obstacle.");
    }
};
} // namespace ik
