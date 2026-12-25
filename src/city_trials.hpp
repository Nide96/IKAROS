#pragma once
#include "i18n.hpp"
#include "perth.hpp"

namespace ik {
namespace trial {
enum GhostChoice { Off, Own, Imported };
} // namespace trial
// Bronze, silver and gold cut-offs, rounded up to tenths from complete
// Sport flights. Compare in the same milliseconds the pilot sees on screen.
enum class Medal { None, Bronze, Silver, Gold };
inline const char *medalName(Medal medal) {
    switch (medal) {
    case Medal::Gold:
        return tr("Or", "Gold");
    case Medal::Silver:
        return tr("Argent", "Silver");
    case Medal::Bronze:
        return "Bronze";
    default:
        return tr("Terminé", "Finished");
    }
}
struct MedalTimes {
    double bronze, silver, gold;
    Medal award(double t) const {
        if (!(t > 0. && t <= 1200.))
            return Medal::None;
        const double seconds = std::round(t * 1000.) / 1000.;
        return seconds <= gold     ? Medal::Gold
               : seconds <= silver ? Medal::Silver
               : seconds <= bronze ? Medal::Bronze
                                   : Medal::None;
    }
};

// Stable order for launcher profiles. The Blackbox uses the versioned key.
struct CityTrial {
    const char *key;
    int map, site;
    const char *fr, *en, *badge;
    const char *hintFr, *hintEn;
    V forward;
    double radius, halfWidth;
    MedalTimes medals;
    std::array<V, 4> gates;
    const char *name() const { return tr(fr, en); }
    const char *hint() const { return tr(hintFr, hintEn); }
    V right() const { return glm::cross(forward, up); }
    double length(int first = 0) const { return glm::dot(gates.back() - gates[first], forward); }
};
inline const auto cityTrials = [] {
    // Third span, away from the pier and the starting pontoon of the guided lap.
    const V span = ienaBank + 77.90 * acrossIena, river = glm::normalize(upstream);
    const V arch(392.22036, 0., -1881.3108), west = glm::normalize(V(-.89985, 0., -.43620));
    return std::array{
        CityTrial{"rivoli-v1",
                  0,
                  16,
                  "Arcades de Rivoli",
                  "Rivoli arcades",
                  "PARIS / RIVOLI",
                  "Descends à la deuxième porte dorée puis remonte sous les arcades.",
                  "Drop for the second gold gate, then climb under the arcades.",
                  Rivoli::axis,
                  Rivoli::radius,
                  1.53,
                  {12.9, 8.9, 7.2},
                  {Rivoli::ring(0), Rivoli::ring(1), Rivoli::ring(2), Rivoli::ring(3)}},
        CityTrial{"iena-v1",
                  0,
                  0,
                  "Rase-mottes à Iéna",
                  "Iéna river dash",
                  "PARIS / IÉNA",
                  "Descends au ras de la Seine, passe sous le pont puis remonte.",
                  "Skim the Seine, pass under the bridge and climb out.",
                  river,
                  1.35,
                  13.,
                  {14.5, 10.1, 8.2},
                  {span - 100. * river + 8. * up, span - 50. * river + 4. * up, span + 2.4 * up,
                   span + 50. * river + 7. * up}},
        CityTrial{"etoile-v1",
                  0,
                  19,
                  "Percée de l’Étoile",
                  "Triumphal dive",
                  "PARIS / ÉTOILE",
                  "Plonge dans la grande arche et redresse en sortie de voûte.",
                  "Dive through the main arch and pull up on the way out.",
                  west,
                  2.,
                  18.,
                  {17.4, 12.1, 9.9},
                  {arch - 120. * west + 58. * up, arch - 60. * west + 51. * up, arch + 42. * up,
                   arch + 60. * west + 53. * up}},
        CityTrial{"quay-v1",
                  1,
                  0,
                  "Passe du Quay",
                  "Quay passage",
                  "PERTH / QUAY",
                  "Décale-toi à droite, puis reviens à gauche sous la passerelle.",
                  "Slip right, then cut left under the footbridge.",
                  {0., 0., -1.},
                  1.15,
                  13.,
                  {13., 9., 7.4},
                  {V(61., 5., 6.), V(65., 3.8, -39.), V(61., 2.2, -84.), V(64., 4.8, -129.)}},
        CityTrial{"swan-v1",
                  1,
                  3,
                  "Slalom de la Swan",
                  "Swan slalom",
                  "PERTH / SWAN",
                  "Depuis la rive sud, alterne droite et gauche vers le centre-ville.",
                  "Weave right and left from the south shore towards the skyline.",
                  {0., 0., -1.},
                  2.5,
                  28.,
                  {25.8, 18., 15.},
                  {V(120., 9., 1320.), V(130., 6., 1230.), V(110., 4., 1140.), V(120., 10., 1050.)}},
    };
}();
inline int trialAt(int map, int site) {
    for (int i = 0; i < int(cityTrials.size()); ++i)
        if (cityTrials[i].map == map && cityTrials[i].site == site)
            return i;
    return -1;
}
inline int defaultTrial(int map) {
    return map == 1 ? trialAt(1, 0) : 0;
}

struct TrialClock {
    bool active = false;
    int course = 0;
    const CityTrial &route() const { return cityTrials[course]; }
    bool inGallery() const { return active && course == 0; }

    int first = 0, next = 0;
    double start = -1., last = -1.;
    std::array<double, 3> split{};
    bool complete() const { return next == 4; }
    int cleared() const { return std::max(next - 1, first); }
    double elapsed(double now) const { return start < 0 ? 0. : (complete() ? last : now) - start; }
    void begin(int index, int sector = 0) {
        *this = {};
        course = index;
        active = true;
        first = next = std::clamp(sector, 0, 2);
    }
    // Called after physical contact resolution, at 480 Hz. Interpolate the
    // intersection, not the HUD clock or the 30 Hz Blackbox samples.
    const char *advance(V before, V now, double time, double dt) {
        if (complete())
            return nullptr;
        const auto &track = route();
        if (glm::dot(now - track.gates[first], track.forward) < -3.8 ||
            std::abs(glm::dot(now - track.gates.front(), track.right())) > track.halfWidth)
            return inGallery() ? "Sortie de la galerie" : "Sortie du parcours";
        V target = track.gates[next];
        double from = glm::dot(before - target, track.forward), to = glm::dot(now - target, track.forward);
        if (from >= 0. || to < 0.)
            return nullptr;
        double part = -from / (to - from);
        V miss = glm::mix(before, now, part) - target;
        if (glm::dot(miss, miss) > track.radius * track.radius)
            return "Porte manquée";
        double crossing = time - (1. - part) * dt;
        if (next == first)
            start = crossing;
        else
            split[next - 1] = crossing - last;
        last = crossing;
        ++next;
        return nullptr;
    }
};
} // namespace ik
