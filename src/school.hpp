#pragma once
#include "i18n.hpp"
#include "sim.hpp"
namespace ik {
struct Subject {
    const char *name, *goal, *tip;
    Mode mode;
};
inline constexpr Subject lessons[] = {
    {"Décoller et se poser", "Atteins 6 m, puis repose-toi sur le ponton de départ.",
     "Utilise Espace pour monter et Maj + Ctrl pour la descente.", GPS},
    {"Vol stationnaire", "Reste 5 s à moins de 1,5 m de la cible à 7 m.",
     "Relâche les deux sticks pour stabiliser le drone en mode GPS.", GPS},
    {"Quatre axes", "Monte à 6 m et actionne successivement les quatre axes.",
     "Dose chaque axe. Une petite impulsion de 0,1 s suffit.", GPS},
    {"Suivre la ligne", "Passe par les cinq points à 8 m au-dessus du lac.",
     "Le viseur indique la cible. Ralentis avec Maj ou L1.", GPS},
    {"Figure en huit", "Suis les deux boucles à 12 m d’altitude.",
     "La vue de dessus montre où aller. Privilégie les petits gestes.", GPS},
    {"Slalom", "Franchis les trois anneaux et pose-toi sur le ponton.",
     "Aligne-toi avant de remettre les gaz. Vise le centre du cercle.", GPS},
    {"Compenser le vent", "Reste 4 s à moins de 2,5 m de la cible à 7 m.",
     "En Altitude, corrige la dérive horizontale avec le stick droit.", ALT},
    {"Immersion FPV", "Traverse les trois anneaux en vue embarquée et atterris.",
     "Garde l’horizon stable. Ralentis à l’approche du ponton.", GPS},
    {"Premiers pas en Acro", "Décolle et tiens 5 s à plat entre 5 et 12 m.",
     "Le stick commande la rotation. Contre-braque pour la stopper.", ACRO},
    {"Travelling", "Vole 6 s à 2-5 m/s au-dessus de 5 m, sans à-coups.",
     "Stabilise la hauteur, avance avec Maj + Z et garde le cap.", GPS}};
// The simulator and progress files use the same lesson indices and modes
// in both languages. Only the player-facing descriptions change.
inline const Subject &lesson(int i) {
    static constexpr Subject translated[] = {
        {"Take off and land", "Climb to 6 m, then land back on the starting pier.",
         "Press Space to climb and Shift + Ctrl to descend.", lessons[0].mode},
        {"Hover", "Stay within 1.5 m of the target at 7 m for 5 seconds.",
         "Release both sticks to hold position in GPS mode.", lessons[1].mode},
        {"Four axes", "Climb to 6 m and use each of the four axes in order.",
         "Use short, gentle inputs. A tenth of a second is enough.", lessons[2].mode},
        {"Follow the line", "Fly through five waypoints 8 m above the lake.",
         "Follow the target marker. Hold Shift or L1 to slow down.", lessons[3].mode},
        {"Figure eight", "Follow both loops at a height of 12 m.",
         "Use the overhead view to plan your turns. Make small corrections.", lessons[4].mode},
        {"Slalom", "Fly through all three rings and land on the pier.",
         "Line up before adding throttle. Aim for the centre of each ring.", lessons[5].mode},
        {"Wind compensation", "Stay within 2.5 m of the target at 7 m for 4 seconds.",
         "In Altitude mode, use the right stick to correct drift.", lessons[6].mode},
        {"FPV flight", "Fly through all three rings in first-person view and land.",
         "Keep the horizon level. Slow down as you approach the pier.", lessons[7].mode},
        {"Acro basics", "Take off and stay level between 5 and 12 m for 5 seconds.",
         "The stick controls rotation. Apply opposite input to level out.", lessons[8].mode},
        {"Tracking shot", "Fly smoothly at 2 to 5 m/s above 5 m for 6 seconds.",
         "Hold altitude, move forward with Shift + ↑ and keep your heading.", lessons[9].mode},
    };
    static_assert(std::size(translated) == std::size(lessons));
    return english ? translated[i] : lessons[i];
}
struct Training {
    bool soft = false;
    int focus = -1;
    double tolerance = 1.;
    int id = -1, index = 0;
    double held = 0;
    bool finished = false;
    std::vector<V> points;
    std::array<int, 10> best{};
    bool course() const { return id == 5 || id == 7; }
    void load() {
        std::ifstream in("local/progres.txt");
        for (auto &x : best)
            if (!(in >> x))
                break;
    }
    void complete(int score) {
        if (id < 0)
            return;
        best[id] = max(best[id], score);
        std::ofstream out("local/progres.txt");
        for (int x : best)
            out << x << ' ';
    }
    void setup(Flight &f, int exercise) {
        focus = -1;
        soft = false;
        id = exercise;
        index = 0;
        held = 0;
        finished = false;
        points.clear();
        if (id < 0)
            return;
        f.select(lessons[id].mode);
        f.freeFly = !course();
        f.env.breeze = id == 6 || course();
        f.env.windSpeed = id == 6 ? 4.8 : 1.25;
        if (id == 3)
            points = {{0, 8, -6}, {-6, 8, -10}, {-11, 8, -17}, {-9, 8, -24}, {-2, 8, -29}};
        if (id == 4)
            for (int j = 0; j <= 16; j++) {
                double a = j * pi / 8;
                points.emplace_back(12 * sin(a), 12., -34. + 6 * sin(2 * a));
            }
    }
    double duration() const { return id == 6 ? 4. : id == 9 ? 6. : 5.; }
    V target() const {
        if (!points.empty())
            return points[min(int(points.size() - 1), index)];
        if (id == 0)
            return index == 0 ? V(0, 6, 0) : start + foot * up;
        return {0, 7, 0};
    }
    std::string action() const {
        if (id == 0)
            return index ? tr("Reviens sur le H et descends doucement", "Return to the H and descend gently")
                         : tr("Monte à 6 m", "Climb to 6 m");
        if (id == 2) {
            const char *tasks[] = {tr("Monte à 6 m", "Climb to 6 m"),
                                   tr("Tourne légèrement sur place", "Turn slightly in place"),
                                   tr("Décale-toi à gauche ou à droite", "Move left or right"),
                                   tr("Avance ou recule", "Move forward or back"),
                                   tr("Quatre axes validés", "All four axes complete")};
            return tasks[min(index, 4)];
        }
        if (!points.empty())
            return tr("Point ", "Waypoint ") + std::to_string(min(index + 1, int(points.size()))) + " / " +
                   std::to_string(points.size());
        if (id == 8)
            return tr("Reste à plat entre 5 et 12 m", "Stay level between 5 and 12 m");
        if (id == 9)
            return tr("Avance entre 2 et 5 m/s au-dessus de 5 m", "Fly at 2 to 5 m/s above 5 m");
        return tr("Stabilise-toi à 7 m au-dessus du H", "Hover 7 m above the H");
    }
    double progress() const {
        if (finished)
            return 1;
        if (!points.empty())
            return double(index) / points.size();
        if (id == 0)
            return index * .5;
        if (id == 2)
            return index * .25;
        return sat(held / duration());
    }
    void update(Flight &f, Sticks u) {
        if (id < 0 || f.crashed || !f.started)
            return;
        if (course()) {
            if (focus >= 0 && f.passed == focus && f.a.p.z < gate[focus].z - .3) {
                f.drillMiss = true;
                return;
            }
            if (focus >= 0 && f.passed > focus) {
                finished = f.accuracy >= 1 - sq(tolerance / (hoop - tube - hull));
                if (finished)
                    f.done = true;
                else {
                    f.drillMiss = true;
                }
                return;
            }
            finished = f.done;
            return;
        }
        double altitude = f.a.p.y;
        bool ok = false;
        if (id == 0) {
            if (altitude >= 6)
                index = 1;
            finished = index == 1 && f.grounded && horiz(f.a.p - start) < pad;
            if (soft && finished && f.landing > 1.) {
                f.drillMiss = true;
                finished = false;
            }
        }
        if (id == 2) {
            if (!index && altitude >= 6)
                index = 1;
            else if (index > 0 && index < 4 && !f.grounded) {
                double moves[] = {0, u.yaw, u.roll, u.pitch};
                if (abs(moves[index]) > .18)
                    held += step;
                if (held > .1) {
                    held = 0;
                    index++;
                }
            }
            finished = index >= 4;
        }
        if (!points.empty()) {
            if (glm::length(f.a.p - target()) < 2.35)
                ++index;
            finished = index >= int(points.size());
        }
        if (id == 1 || id == 6)
            ok = glm::length(f.a.p - target()) < (id == 6 ? 2.5 : 1.5) && glm::length(f.a.v) < 1.2;
        if (id == 8)
            ok = altitude >= 5 && altitude <= 12 && (f.a.q * up).y > .965 && glm::length(f.w) < .5;
        if (id == 9)
            ok = horiz(f.a.v) > 2 && horiz(f.a.v) < 5 && abs(f.a.v.y) < .45 && altitude > 5 &&
                 glm::length(f.w) < .27;
        if (id == 1 || id == 6 || id == 8 || id == 9) {
            held = ok ? held + step : 0;
            finished = held >= duration();
        }
        if (finished)
            f.done = true;
    }
};
} // namespace ik
