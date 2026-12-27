#pragma once
#include "passport.hpp"
#include "blue_hour.hpp"
#include <string>

namespace ik::gpu {
struct PhotoSession {
    passport::Reward reward;
    blue::Mission mission;
    bool request = false, result = false, error = false, referenceLens = false;
    bool active() const { return mission.active; }
    void start(bool enabled) {
        *this = {};
        mission.active = enabled;
    }
    const char *medal() const {
        const int n = mission.score.total();
        return n >= 90   ? tr("OR", "GOLD")
               : n >= 75 ? tr("ARGENT", "SILVER")
               : n >= 60 ? "BRONZE"
                         : tr("À REFAIRE", "TRY AGAIN");
    }
    const char *feedback() const {
        const auto &s = mission.score;
        if (s.visibility < 10)
            return tr("Décale-toi pour dégager la tour.", "Move sideways to clear the view.");
        if (s.composition < 35 && std::abs(mission.turn) > .025)
            return mission.turn > 0 ? tr("Pivote légèrement à droite.", "Turn slightly right.")
                                    : tr("Pivote légèrement à gauche.", "Turn slightly left.");
        if (s.composition < 35 && std::abs(mission.offset.y) > .04)
            return mission.offset.y > 0 ? tr("Monte un peu pour centrer la tour.", "Climb a little to centre the tower.")
                                        : tr("Descends pour centrer la tour.", "Descend to centre the tower.");
        if (s.composition < 35)
            return mission.bounds.w - mission.bounds.y > 1.6f
                       ? tr("Recule pour aérer le cadre.", "Move back to leave more room.")
                       : tr("Avance un peu vers la tour.", "Move a little closer to the tower.");
        if (s.distance < 14)
            return tr("Vise le centre de la zone à 150 m.", "Aim for the zone centre at 150 m.");
        if (s.horizon < 14)
            return tr("Laisse le drone revenir à plat.", "Let the drone level out.");
        if (s.stability < 24)
            return tr("Attends la fin du freinage avant la photo.", "Wait for the drone to stop moving.");
        return tr("La tour tient dans le cadre. Le vol est stable.", "Tower framed. Stable flight.");
    }
};
} // namespace ik::gpu
