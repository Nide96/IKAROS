#pragma once
#include "i18n.hpp"
#include "perth.hpp"
#include "verrieres.hpp"
#include "ventre.hpp"
#include "sentier.hpp"
#include "tuileries_trial.hpp"
#include "cathedrale.hpp"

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
        if (!(bronze > 0. && t > 0. && t <= 1200.))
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
    double startLateral = 0.; // Centre the corridor on the nave even when gate 1 is off-axis.
    // When present the turn lies between gates 2 and 3. Each half-line
    // has its own timing normal. The corridor follows the two legs.
    V corner{}, exitAxis{};
    enum class Route { Sprint, Verrieres, Halles, Sentier, Tuileries, Cathedrale };
    Route layout = Route::Sprint;
    bool circuit() const { return layout != Route::Sprint; }
    bool ventre() const { return layout == Route::Halles; }
    bool sentier() const { return layout == Route::Sentier; }
    bool tunnel() const { return layout == Route::Tuileries; }
    bool cathedral() const { return layout == Route::Cathedrale; }

    // One dispatch table keeps HUD, physics, restarts and map on the same line.
    struct Line {
        double (*station)(int);
        V (*point)(double);
        V (*mark)(int);
        V (*normal)(int);
        const char *(*name)(int);
        V (*guidance)(V, int);
        const std::array<int, 4> &timing;
        int count;
    };
    const Line &line() const {
        static constexpr Line lines[]{
            {verrieres::station, verrieres::point, verrieres::mark, verrieres::normal, verrieres::name,
             verrieres::guidance, verrieres::timing, int(verrieres::marks.size())},
            {ventre::station, ventre::point, ventre::mark, ventre::normal, ventre::name,
             ventre::guidance, ventre::timing, int(ventre::marks.size())},
            {sentier::station, sentier::point, sentier::mark, sentier::normal, sentier::name,
             sentier::guidance, sentier::timing, int(sentier::marks.size())},
            {tuileries_trial::station, tuileries_trial::point, tuileries_trial::mark, tuileries_trial::normal,
             tuileries_trial::name, tuileries_trial::guidance, tuileries_trial::timing, int(tuileries_trial::marks.size())},
            {cathedrale::station, cathedrale::point, cathedrale::mark, cathedrale::normal,
             cathedrale::name, cathedrale::guidance, cathedrale::timing, int(cathedrale::marks.size())},
        };
        return lines[cathedral() ? 4 : tunnel() ? 3 : sentier() ? 2 : ventre() ? 1 : 0];
    }
    double markStation(int i) const { return line().station(i); }
    V circuitPoint(double s) const { return line().point(s); }
    struct Projection { double station; bool outside; };
    Projection projection(V p) const {
        auto check = [&](auto v) -> Projection { return {v.station, v.outside(halfWidth)}; };
        if (cathedral()) {
            const auto v = cathedrale::project(p);
            if (v.station <= cathedrale::station(4)) return {v.station, v.outside(3.9)};
            return {v.station, v.lateral2 > sq(halfWidth) || std::abs(v.height) > 4.};
        }
        if (tunnel()) return check(tuileries_trial::project(p));
        if (sentier()) return check(sentier::project(p));
        if (ventre()) return check(ventre::project(p));
        return check(verrieres::project(p));
    }
    int markCount() const { return circuit() ? line().count : int(gates.size()); }
    V mark(int i) const { return circuit() ? line().mark(i) : gates.at(i); }
    V markNormal(int i) const { return circuit() ? line().normal(i) : normal(i); }
    double markRadius(int i) const {
        if (cathedral() && i > 4) return i == 11 ? 2.8 : 1.8;
        if (layout != Route::Verrieres) return radius;
        // Leave the central handrail and the Verdeau lintel outside the hoop.
        return i == 3 ? .88 : i == 5 ? .76 : radius;
    }
    int markForGate(int gate) const { return circuit() ? line().timing.at(gate) : gate; }
    int timedGate(int i) const {
        if (!circuit())
            return i;
        for (int gate = 0; gate < int(gates.size()); ++gate)
            if (markForGate(gate) == i)
                return gate;
        return -1;
    }
    const char *markName(int i) const { return circuit() ? line().name(i) : name(); }
    V circuitGuidance(V p, int i) const { return circuit() ? line().guidance(p, i) : mark(i); }
    bool bent() const { return exitAxis != V(0.); }
    V normal(int gate) const {
        if (circuit())
            return markNormal(markForGate(gate));
        return gate >= 2 && bent() ? exitAxis : forward;
    }
    double station(V p) const {
        if (circuit())
            return projection(p).station;
        if (!bent())
            return glm::dot(p - gates.front(), forward);
        const double a = glm::dot(p - corner, forward), b = glm::dot(p - corner, exitAxis);
        return glm::dot(corner - gates.front(), forward) + (-a > b ? std::min(a, 0.) : std::max(b, 0.));
    }
    bool outside(V p) const {
        if (circuit()) {
            return projection(p).outside;
        }
        if (bent()) {
            V d = p - corner;
            d.y = 0.;
            auto lateral = [&](V axis) {
                const V v = d - std::max(0., glm::dot(d, axis)) * axis;
                return glm::dot(v, v);
            };
            return std::min(lateral(-forward), lateral(exitAxis)) > halfWidth * halfWidth;
        }
        return std::abs(glm::dot(p - gates.front(), right()) + startLateral) > halfWidth;
    }
    const char *name() const { return tr(fr, en); }
    const char *hint(int sector = 0) const {
        if (cathedral()) {
            if (sector == 1)
                return tr("Freine au Louvre, vire à droite et contourne le square du Vert-Galant.",
                          "Brake at the Louvre, turn right and round the tip of Vert-Galant.");
            if (sector == 2)
                return tr("Rase la Seine sous les trois ponts et remonte après le Petit-Pont.",
                          "Skim the Seine under three bridges and climb after Petit-Pont.");
            return tr(hintFr, hintEn);
        }
        if (tunnel()) {
            if (sector == 1)
                return tr("Suis les fresques dans la courbe et garde le centre du tunnel.",
                          "Follow the murals around the bend and stay in the middle of the tunnel.");
            if (sector == 2)
                return tr("Passe le porche avant de remonter vers la dernière porte.",
                          "Clear the portal before climbing to the final gate.");
            return tr(hintFr, hintEn);
        }
        if (sentier()) {
            if (sector == 1)
                return tr("Traverse Bourg-l’Abbé et prépare la remontée vers le Caire.",
                          "Fly through Bourg-l’Abbé and line up for the ride to Passage du Caire.");
            if (sector == 2)
                return tr("Aligne-toi sous la verrière et vise la place du Caire.",
                          "Line up under the glass roof and head for Place du Caire.");
            return tr(hintFr, hintEn);
        }
        if (ventre()) {
            if (sector == 1)
                return tr("Passe sous la passerelle, puis remonte vers Pierre-Lescot.",
                          "Fly under the footbridge, then climb towards Pierre-Lescot.");
            if (sector == 2)
                return tr("Suis Sainte-Opportune, traverse Rivoli et rejoins le Châtelet.",
                          "Follow Sainte-Opportune, cross Rivoli and reach Châtelet.");
            return tr(hintFr, hintEn);
        }
        if (circuit() && sector == 1)
            return tr("Freine à l’hôtel, tourne à gauche puis descends l’escalier de Jouffroy.",
                      "Brake at the hotel, turn left and descend the Jouffroy stairs.");
        if (circuit() && sector == 2)
            return tr("Suis la verrière de Verdeau et tourne à droite au dernier coude.",
                      "Follow the glass roof of Verdeau and turn right at the final bend.");
        return tr(hintFr, hintEn);
    }
    V right(int gate = 0) const { return glm::cross(normal(gate), up); }
    V startPosition(int first = 0) const {
        if (circuit())
            return circuitPoint(markStation(markForGate(first)) - 3.);
        return gates.at(first) - 3. * normal(first);
    }
    double length(int first = 0) const { return station(gates.back()) - station(gates[first]); }
};
inline const auto cityTrials = [] {
    // Third span, away from the pier and the starting pontoon of the guided lap.
    const V span = ienaBank + 77.90 * acrossIena, river = glm::normalize(upstream);
    const V arch(392.22036, 0., -1881.3108), west = glm::normalize(V(-.89985, 0., -.43620));
    // Signed lateral offsets in each straight nave, heights above the Paris datum.
    // Keep the 3 m flying start and each sector restart inside the same aisle.
    const auto passage = [](int site, const char *key, const char *fr, const char *en, const char *badge,
                            const char *hintFr, const char *hintEn, V start, V end, double radius,
                            MedalTimes medals, std::array<V, 4> marks) {
        const V axis = glm::normalize(end - start), side = glm::cross(axis, up);
        const double entry = marks.front().z;
        for (auto &point : marks)
            point = start + point.x * axis + point.y * up + point.z * side;
        return CityTrial{key,    0,    site,   fr,   en,     badge, hintFr,
                         hintEn, axis, radius, 1.48, medals, marks, entry};
    };
    const V dome(4702.793, 0., -1434.185), boulevard(4684.56, 0., -1381.65), faubourg(4643.02, 0., -1454.93);
    const V inbound = glm::normalize(dome - boulevard), outbound = glm::normalize(faubourg - dome);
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
        passage(passage_site::grandCerf, "grandcerf-v1", "Grand-Cerf · Passerelles", "Grand-Cerf · Catwalks",
                "PARIS / GRAND-CERF", "Plonge sous les passerelles, puis remonte avant la rue Saint-Denis.",
                "Dive under the catwalks, then climb before Rue Saint-Denis.", {4325.11, 0., -860.84},
                {4424., 0., -833.51}, .88, {9.4, 6.6, 5.4},
                {V(1., 10.48, 0.), V(34., 8.82, -.22), V(67., 10.32, .20), V(99., 9.06, 0.)}),
        passage(passage_site::bourg, "bourg-v1", "Bourg-l’Abbé · Sprint", "Bourg-l’Abbé · Sprint",
                "PARIS / BOURG-L’ABBÉ",
                "Depuis le coude de Palestro, vise la porte basse puis redresse sous la voûte.",
                "From the Palestro bend, dip through the low gate and climb under the vault.",
                {4472.75, 0., -820.04}, {4435.60, 0., -825.73}, .74, {3.3, 2.4, 2.1},
                {V(2.5, 10.05, 0.), V(14.5, 9.08, 0.), V(25.5, 9.68, -.1), V(36.5, 9.45, 0.)}),
        passage(passage_site::panoramas, "panoramas-v1", "Panoramas · Slalom", "Panoramas · Slalom",
                "PARIS / PANORAMAS", "Serre à gauche chez Stern, puis décale-toi à droite vers le boulevard.",
                "Keep left by Stern, then weave right towards the boulevard.", {3801.14, 0., -1498.36},
                {3821.50, 0., -1601.77}, .53, {9.7, 6.7, 5.5},
                {V(1., 12.72, .56), V(30., 11.71, -.59), V(66., 12.84, .57), V(102., 12.16, 0.)}),
        passage(passage_site::jouffroy, "jouffroy-v1", "Jouffroy · Horloge", "Jouffroy · Clock",
                "PARIS / JOUFFROY",
                "Monte vers l’horloge, redescends au ras des losanges et freine avant l’hôtel.",
                "Climb towards the clock, skim the diamond tiles and brake before the hotel.",
                {3828.79, 0., -1635.93}, {3851.94, 0., -1721.68}, .93, {7.4, 5.2, 4.4},
                {V(3., 12., 0.), V(30., 13.82, .13), V(56., 11.55, 0.), V(80., 12.68, -.26)}),
        passage(passage_site::verdeau, "verdeau-v1", "Verdeau · Bouquinistes", "Verdeau · Booksellers",
                "PARIS / VERDEAU",
                "Descends côté Farfouille, passe entre les libraires et file vers Jouffroy.",
                "Drop by Farfouille, weave past the bookshops and head for Jouffroy.",
                {3863.83, 0., -1846.86}, {3854.15, 0., -1777.05}, .80, {6.2, 4.4, 3.7},
                {V(4., 9.30, -.15), V(23., 8., .32), V(44., 9.49, -.21), V(68., 8.87, 0.)}),
        passage(passage_site::vivienne, "vivienne-v1", "Vivienne · Mosaïques", "Vivienne · Mosaics",
                "PARIS / VIVIENNE", "Descends côté Banque et remonte sous la verrière avant la librairie.",
                "Dip towards Rue de la Banque and climb under the glass roof before the bookshop.",
                {3644.31, 0., -1011.20}, {3676.31, 0., -1102.77}, .68, {8.5, 6., 4.9},
                {V(2., 12.38, -.41), V(30., 10.99, .42), V(61., 12.61, -.49), V(91., 11.32, .03)}),
        passage(passage_site::colbert, "colbert-v1", "Colbert · Rotonde", "Colbert · Rotunda",
                "PARIS / COLBERT", "Vise la porte basse sous le porche, puis monte à gauche de la statue.",
                "Dip under the archway, then climb to the left of the statue.",
                {3616.07, 0., -1019.29}, {3642.11, 0., -1089.88}, .72, {6.8, 4.8, 4.},
                {V(2., 11.38, .08), V(25., 12.64, -.25), V(48., 10.98, .36), V(73., 12.58, -.61)}),
        passage(passage_site::brady, "brady-v1", "Brady · Route des épices", "Brady · Spice Route",
                "PARIS / BRADY", "Entre sous le porche, descends devant Velan et remonte entre les lanternes.",
                "Fly under the arch, dip by Velan and climb between the lanterns.",
                {4697.74, 0., -1602.17}, {4796.76, 0., -1562.88}, .74, {9.7, 6.7, 5.5},
                {V(2., 9.98, .12), V(43., 8.97, -.42), V(72., 10.48, .42), V(103., 9.75, -.15)}),
        passage(passage_site::caire, "caire-v1", "Caire · Fil de soie", "Cairo · Silk Thread",
                "PARIS / CAIRE", "Rase les étoffes, remonte sous le verre puis plonge vers la rue Saint-Denis.",
                "Skim the fabrics, climb under the glass and dive towards Rue Saint-Denis.",
                {4353.38, 0., -1223.14}, {4523.64, 0., -1160.18}, .69, {17.3, 12., 9.7},
                {V(5., 13.46, 0.), V(65., 11.10, -.37), V(123., 12.38, .21), V(186., 10.1, -.06)}),
        passage(passage_site::vero, "vero-v1", "Véro-Dodat · Damier", "Véro-Dodat · Checkerboard",
                "PARIS / VÉRO-DODAT", "Frôle le damier puis remonte sous la verrière centrale.",
                "Skim the tiles, then climb under the central skylight.",
                {3658.67, 0., -653.74}, {3729.65, 0., -614.96}, .71, {7.4, 5.2, 4.3},
                {V(2., 10.36, 0.), V(26., 9.25, -.32), V(51., 10.71, .35), V(79., 9.8, 0.)}),
        CityTrial{"prado-v1", 0, passage_site::prado, "Prado · L’Équerre", "Prado · Right Angle",
                  "PARIS / PRADO", "Freine avant la rotonde, vire à gauche sous la coupole et relance.",
                  "Brake before the rotunda, turn left under the dome and accelerate.",
                  inbound, .78, 2.45, {14., 10.3, 8.7},
                  {boulevard + 3. * inbound + 11.53 * up, dome - 4.5 * inbound + 10.38 * up,
                   dome + 4.5 * outbound + 11.19 * up, faubourg - 3. * outbound + 9.93 * up},
                  0., dome, outbound},
        // Append only: previous saved profiles and Blackbox keys keep their meaning.
        CityTrial{"verrieres-sport-v1", 0, passage_site::panoramas, "Les Trois Verrières", "Three Glass Roofs",
                  "PARIS / PANORAMAS", "Traverse le boulevard, descends l’escalier de Jouffroy puis vise Verdeau.",
                  "Cross the boulevard, descend the Jouffroy stairs, then aim for Verdeau.",
                  verrieres::normal(0), 1.05, 1.95, {48.2, 42.3, 39.2},
                  {verrieres::mark(0), verrieres::mark(2), verrieres::mark(5), verrieres::mark(7)},
                  0., {}, {}, CityTrial::Route::Verrieres},
        CityTrial{"ventre-sport-v1", 0, 57, "Le Ventre de Paris", "The Belly of Paris",
                  "PARIS / SAINT-EUSTACHE", "Descends vers le jardin Nelson-Mandela et vise la Canopée.",
                  "Descend towards the Nelson Mandela garden and aim for the Canopy.",
                  ventre::normal(0), 1.60, 5., {139.5, 129.1, 123.8},
                  {ventre::mark(0), ventre::mark(2), ventre::mark(5), ventre::mark(7)},
                  0., {}, {}, CityTrial::Route::Halles},
        CityTrial{"sentier-sport-v1", 0, passage_site::grandCerf, "Les Secrets du Sentier", "Secrets of the Sentier",
                  "PARIS / GRAND-CERF", "Passe sous les passerelles du Grand-Cerf et anticipe la chicane.",
                  "Fly under the Grand-Cerf walkways and prepare for the chicane.",
                  sentier::normal(0), .74, 3.6, {106., 94.6, 88.5},
                  {sentier::mark(0), sentier::mark(2), sentier::mark(5), sentier::mark(7)},
                  0., {}, {}, CityTrial::Route::Sentier},
        CityTrial{"tuileries-sport-v1", 0, louvrePad, "Tunnel des Tuileries", "Tuileries Tunnel",
                  "PARIS / TUILERIES", "Descends entre les fresques et enchaîne les huit portes jusqu’à la lumière.",
                  "Dive between the murals and fly through all eight gates into daylight.",
                  tuileries_trial::normal(0), 1.4, 3.9, {87.1, 59., 46.7},
                  {tuileries_trial::mark(0), tuileries_trial::mark(2), tuileries_trial::mark(5), tuileries_trial::mark(7)},
                  0., {}, {}, CityTrial::Route::Tuileries},
        CityTrial{"cathedrale-sport-v1", 0, louvrePad, "Tuileries · Notre-Dame", "Tuileries to Notre-Dame",
                  "PARIS / NOTRE-DAME", "Traverse le tunnel, contourne la Cité et file sous les ponts vers Notre-Dame.",
                  "Fly through the tunnel, round the island and skim under the bridges towards Notre-Dame.",
                  cathedrale::normal(0), 1.4, 7., {197., 142.8, 119.8},
                  {cathedrale::mark(0), cathedrale::mark(3), cathedrale::mark(7), cathedrale::mark(11)},
                  0., {}, {}, CityTrial::Route::Cathedrale},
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

    // first/next/split remain timing indices for old logs, ghosts and sector
    // restarts. An untimed marker cannot award a split or advance a sector.
    int first = 0, next = 0, checkpoint = 0;
    int nextMark() const { return route().circuit() ? checkpoint : next; }
    double lastMark = -1.;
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
        checkpoint = route().markForGate(first);
    }
    // Called after physical contact resolution, at 480 Hz. Interpolate the
    // intersection, not the HUD clock or the 30 Hz Blackbox samples.
    const char *advance(V before, V now, double time, double dt) {
        if (complete())
            return nullptr;
        const auto &track = route();
        const int i = nextMark();
        if (track.circuit()) {
            // A plane extended through the wall can intersect a different
            // nave. Only judge it locally. Neither jumping over it nor
            // retreating into an already validated nave is a legal route.
            const auto pose = track.projection(now);
            const int origin = track.markForGate(first);
            const double floor =
                i == origin ? track.markStation(origin) - 3.8 : track.markStation(i - 1) - 1.5;
            if (pose.outside || pose.station < floor || glm::distance(before, now) > 3.)
                return "Sortie du parcours";
            const double ahead = track.markStation(i) - pose.station;
            if (ahead < -2.)
                return "Porte manquée";
            if (ahead > 3.)
                return nullptr;
        } else if (track.station(now) - track.station(track.gates[first]) < -3.8 || track.outside(now))
            return inGallery() ? "Sortie de la galerie" : "Sortie du parcours";
        const V target = track.mark(i), axis = track.markNormal(i);
        double from = glm::dot(before - target, axis), to = glm::dot(now - target, axis);
        if (from >= 0. || to < 0.)
            return nullptr;
        double part = -from / (to - from);
        V miss = glm::mix(before, now, part) - target;
        if (glm::dot(miss, miss) > sq(track.markRadius(i)))
            return "Porte manquée";
        double crossing = time - (1. - part) * dt;
        lastMark = crossing;
        ++checkpoint;
        if (track.timedGate(i) < 0)
            return nullptr;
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
